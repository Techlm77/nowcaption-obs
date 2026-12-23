// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the checks that names, digests and numbers from a catalogue or a manifest are what
// they should be (the desktop app's catalogue.py and packs.py patterns), shared by the packs module.
#include "packs/names.h"

#include "engine/text.h"

namespace nc {

static bool is_lower_ascii(const std::string &s, size_t a, size_t b)
{
	for (size_t i = a; i < b; i++)
		if (s[i] < 'a' || s[i] > 'z')
			return false;
	return true;
}

static bool is_digits(const std::string &s, size_t a, size_t b)
{
	for (size_t i = a; i < b; i++)
		if (s[i] < '0' || s[i] > '9')
			return false;
	return b > a;
}

bool valid_language(const std::string &s)
{
	return (s.size() == 2 || s.size() == 3) && is_lower_ascii(s, 0, s.size());
}

bool valid_sha256(const std::string &s)
{
	if (s.size() != 64)
		return false;
	for (char c : s)
		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
			return false;
	return true;
}

bool valid_pack_id(const std::string &id, std::string *language, int *version)
{
	const std::string prefix = "nowcaption-";
	if (id.compare(0, prefix.size(), prefix) != 0)
		return false;
	size_t dash = id.find("-v", prefix.size());
	if (dash == std::string::npos)
		return false;
	std::string lang = id.substr(prefix.size(), dash - prefix.size());
	size_t num = dash + 2;
	if (!valid_language(lang) || !is_digits(id, num, id.size()) || id.size() - num > 6)
		return false;
	if (language)
		*language = lang;
	if (version)
		*version = std::stoi(id.substr(num));
	return true;
}

bool valid_file_name(const std::string &name)
{
	if (name.empty() || name.size() > 100)
		return false;
	auto ok = [](char c, bool first) {
		return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
		       (!first && (c == '.' || c == '_' || c == '-'));
	};
	for (size_t i = 0; i < name.size(); i++)
		if (!ok(name[i], i == 0))
			return false;
	return true;
}

// A short single-line string from a manifest or catalogue, or "" for anything else.
std::string text_of(const Json *v, size_t limit)
{
	if (!v || v->type != Json::String)
		return "";
	u32 s = join(split(from_utf8(v->str)));
	if (s.size() > limit)
		s.resize(limit);
	return to_utf8(s);
}

bool json_uint(const Json *v, uint64_t &out)
{
	if (!v || !v->is_int() || v->num < 0 || v->num > 9.0e15)
		return false;
	out = (uint64_t)v->num;
	return true;
}

double json_number(const Json *v)
{
	return v && v->type == Json::Number ? v->num : -1;
}

} // namespace nc
