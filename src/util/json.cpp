// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a small strict JSON reader (see json.h).
#include "util/json.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <locale>
#include <sstream>

namespace nc {

namespace {

struct Reader {
	const std::string &s;
	size_t i = 0;
	std::string err;

	explicit Reader(const std::string &text) : s(text) {}

	void ws()
	{
		while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r'))
			i++;
	}
	bool fail(const char *what)
	{
		if (err.empty())
			err = std::string(what) + " at byte " + std::to_string(i);
		return false;
	}
	static void put_utf8(std::string &out, unsigned cp)
	{
		if (cp < 0x80) {
			out.push_back((char)cp);
		} else if (cp < 0x800) {
			out.push_back((char)(0xC0 | (cp >> 6)));
			out.push_back((char)(0x80 | (cp & 0x3F)));
		} else if (cp < 0x10000) {
			out.push_back((char)(0xE0 | (cp >> 12)));
			out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
			out.push_back((char)(0x80 | (cp & 0x3F)));
		} else {
			out.push_back((char)(0xF0 | (cp >> 18)));
			out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
			out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
			out.push_back((char)(0x80 | (cp & 0x3F)));
		}
	}
	bool hex4(unsigned &v)
	{
		if (i + 4 > s.size())
			return fail("cut-off escape");
		v = 0;
		for (int k = 0; k < 4; k++) {
			char c = s[i++];
			v <<= 4;
			if (c >= '0' && c <= '9')
				v |= (unsigned)(c - '0');
			else if (c >= 'a' && c <= 'f')
				v |= (unsigned)(c - 'a' + 10);
			else if (c >= 'A' && c <= 'F')
				v |= (unsigned)(c - 'A' + 10);
			else
				return fail("bad escape");
		}
		return true;
	}
	bool string(std::string &out)
	{
		if (i >= s.size() || s[i] != '"')
			return fail("expected a string");
		i++;
		while (true) {
			if (i >= s.size())
				return fail("unterminated string");
			unsigned char c = (unsigned char)s[i++];
			if (c == '"')
				return true;
			if (c < 0x20)
				return fail("control character in string");
			if (c != '\\') {
				out.push_back((char)c);
				continue;
			}
			if (i >= s.size())
				return fail("cut-off escape");
			char e = s[i++];
			switch (e) {
			case '"':
				out.push_back('"');
				break;
			case '\\':
				out.push_back('\\');
				break;
			case '/':
				out.push_back('/');
				break;
			case 'b':
				out.push_back('\b');
				break;
			case 'f':
				out.push_back('\f');
				break;
			case 'n':
				out.push_back('\n');
				break;
			case 'r':
				out.push_back('\r');
				break;
			case 't':
				out.push_back('\t');
				break;
			case 'u': {
				unsigned v;
				if (!hex4(v))
					return false;
				if (v >= 0xD800 && v <= 0xDBFF && i + 6 <= s.size() && s[i] == '\\' &&
				    s[i + 1] == 'u') {
					size_t save = i;
					i += 2;
					unsigned lo;
					if (!hex4(lo))
						return false;
					if (lo >= 0xDC00 && lo <= 0xDFFF)
						v = 0x10000 + ((v - 0xD800) << 10) + (lo - 0xDC00);
					else
						i = save;
				}
				if (v >= 0xD800 && v <= 0xDFFF)
					v = 0xFFFD;
				put_utf8(out, v);
				break;
			}
			default:
				return fail("bad escape");
			}
		}
	}
	bool number(Json &out)
	{
		size_t start = i;
		bool integer = true;
		if (i < s.size() && s[i] == '-')
			i++;
		if (i >= s.size() || !(s[i] >= '0' && s[i] <= '9'))
			return fail("bad number");
		if (s[i] == '0')
			i++;
		else
			while (i < s.size() && s[i] >= '0' && s[i] <= '9')
				i++;
		if (i < s.size() && s[i] == '.') {
			integer = false;
			i++;
			if (i >= s.size() || !(s[i] >= '0' && s[i] <= '9'))
				return fail("bad number");
			while (i < s.size() && s[i] >= '0' && s[i] <= '9')
				i++;
		}
		if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
			integer = false;
			i++;
			if (i < s.size() && (s[i] == '+' || s[i] == '-'))
				i++;
			if (i >= s.size() || !(s[i] >= '0' && s[i] <= '9'))
				return fail("bad number");
			while (i < s.size() && s[i] >= '0' && s[i] <= '9')
				i++;
		}
		out.type = Json::Number;
		out.integer = integer;
		// not strtod: it reads "0.5" as 0 under a locale that writes 0,5 (OBS runs in the user's locale)
		std::istringstream in(s.substr(start, i - start));
		in.imbue(std::locale::classic());
		in >> out.num;
		return std::isfinite(out.num) || fail("number out of range");
	}
	bool literal(const char *word)
	{
		size_t n = std::char_traits<char>::length(word);
		if (s.compare(i, n, word) != 0)
			return fail("unexpected character");
		i += n;
		return true;
	}
	bool value(Json &out, int depth)
	{
		if (depth <= 0)
			return fail("too deep");
		ws();
		if (i >= s.size())
			return fail("unexpected end");
		char c = s[i];
		if (c == '{') {
			out.type = Json::Object;
			i++;
			ws();
			if (i < s.size() && s[i] == '}') {
				i++;
				return true;
			}
			while (true) {
				ws();
				std::string key;
				if (!string(key))
					return false;
				ws();
				if (i >= s.size() || s[i] != ':')
					return fail("expected ':'");
				i++;
				Json v;
				if (!value(v, depth - 1))
					return false;
				out.obj[key] = std::move(v);
				ws();
				if (i < s.size() && s[i] == ',') {
					i++;
					continue;
				}
				if (i < s.size() && s[i] == '}') {
					i++;
					return true;
				}
				return fail("expected ',' or '}'");
			}
		}
		if (c == '[') {
			out.type = Json::Array;
			i++;
			ws();
			if (i < s.size() && s[i] == ']') {
				i++;
				return true;
			}
			while (true) {
				Json v;
				if (!value(v, depth - 1))
					return false;
				out.arr.push_back(std::move(v));
				ws();
				if (i < s.size() && s[i] == ',') {
					i++;
					continue;
				}
				if (i < s.size() && s[i] == ']') {
					i++;
					return true;
				}
				return fail("expected ',' or ']'");
			}
		}
		if (c == '"') {
			out.type = Json::String;
			return string(out.str);
		}
		if (c == 't') {
			out.type = Json::Bool;
			out.b = true;
			return literal("true");
		}
		if (c == 'f') {
			out.type = Json::Bool;
			out.b = false;
			return literal("false");
		}
		if (c == 'n') {
			out.type = Json::Null;
			return literal("null");
		}
		return number(out);
	}
};

} // namespace

const Json *Json::get(const std::string &key) const
{
	if (type != Object)
		return nullptr;
	auto it = obj.find(key);
	return it == obj.end() ? nullptr : &it->second;
}

std::string Json::string_or(const std::string &key, const std::string &fallback) const
{
	const Json *v = get(key);
	return v && v->type == String ? v->str : fallback;
}

bool parse_json(const std::string &text, Json &out, std::string *error, int max_depth)
{
	Reader r(text);
	out = Json();
	if (!r.value(out, max_depth)) {
		if (error)
			*error = r.err;
		return false;
	}
	r.ws();
	if (r.i != text.size()) {
		if (error)
			*error = "extra text after the JSON value";
		return false;
	}
	return true;
}

std::string json_quote(const std::string &s)
{
	std::string out = "\"";
	for (unsigned char c : s) {
		switch (c) {
		case '"':
			out += "\\\"";
			break;
		case '\\':
			out += "\\\\";
			break;
		case '\n':
			out += "\\n";
			break;
		case '\r':
			out += "\\r";
			break;
		case '\t':
			out += "\\t";
			break;
		default:
			if (c < 0x20) {
				char buf[8];
				snprintf(buf, sizeof(buf), "\\u%04x", c);
				out += buf;
			} else {
				out.push_back((char)c);
			}
		}
	}
	out += "\"";
	return out;
}

} // namespace nc
