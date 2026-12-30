// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: Python's string handling, as the engine needs it (see text.h).
#include "engine/text.h"

namespace nc {

u32 from_utf8(std::string_view s)
{
	u32 out;
	out.reserve(s.size());
	size_t i = 0, n = s.size();
	while (i < n) {
		unsigned char c = (unsigned char)s[i];
		char32_t cp;
		size_t len;
		if (c < 0x80) {
			cp = c;
			len = 1;
		} else if ((c & 0xE0) == 0xC0) {
			cp = c & 0x1F;
			len = 2;
		} else if ((c & 0xF0) == 0xE0) {
			cp = c & 0x0F;
			len = 3;
		} else if ((c & 0xF8) == 0xF0) {
			cp = c & 0x07;
			len = 4;
		} else {
			out.push_back(0xFFFD);
			i++;
			continue;
		}
		if (i + len > n) {
			out.push_back(0xFFFD);
			i++;
			continue;
		}
		bool ok = true;
		for (size_t k = 1; k < len; k++) {
			unsigned char d = (unsigned char)s[i + k];
			if ((d & 0xC0) != 0x80) {
				ok = false;
				break;
			}
			cp = (cp << 6) | (d & 0x3F);
		}
		static const char32_t min_for_len[5] = {0, 0, 0x80, 0x800, 0x10000};
		if (!ok || cp < min_for_len[len] || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
			out.push_back(0xFFFD);
			i++;
			continue;
		}
		out.push_back(cp);
		i += len;
	}
	return out;
}

std::string to_utf8(std::u32string_view s)
{
	std::string out;
	out.reserve(s.size());
	for (char32_t c : s) {
		if (c < 0x80) {
			out.push_back((char)c);
		} else if (c < 0x800) {
			out.push_back((char)(0xC0 | (c >> 6)));
			out.push_back((char)(0x80 | (c & 0x3F)));
		} else if (c < 0x10000) {
			if (c >= 0xD800 && c <= 0xDFFF)
				c = 0xFFFD;
			out.push_back((char)(0xE0 | (c >> 12)));
			out.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
			out.push_back((char)(0x80 | (c & 0x3F)));
		} else if (c <= 0x10FFFF) {
			out.push_back((char)(0xF0 | (c >> 18)));
			out.push_back((char)(0x80 | ((c >> 12) & 0x3F)));
			out.push_back((char)(0x80 | ((c >> 6) & 0x3F)));
			out.push_back((char)(0x80 | (c & 0x3F)));
		}
	}
	return out;
}

bool is_space(char32_t c)
{
	return (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x20) || c == 0x85 || c == 0xA0 || c == 0x1680 ||
	       (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

bool is_cjk(char32_t c)
{
	return (c >= 0x3040 && c <= 0x30FF) || (c >= 0x3400 && c <= 0x4DBF) || (c >= 0x4E00 && c <= 0x9FFF) ||
	       (c >= 0xF900 && c <= 0xFAFF) || (c >= 0x20000 && c <= 0x3134F);
}

bool is_devanagari(char32_t c)
{
	return (c >= 0x0900 && c <= 0x097F) || (c >= 0x1CD0 && c <= 0x1CFF) || (c >= 0xA8E0 && c <= 0xA8FF);
}

// Letters and numbers (Unicode categories L* and N*, as Python's isalnum() counts them) in the scripts
// NowCaption's languages are written in, and the common blocks around them. Not exhaustive: a
// character outside these ranges counts as a mark. Devanagari's are Python's exactly: its vowel signs, virama and
// other combining signs are marks there too, not letters.
bool is_alnum(char32_t c)
{
	if (c < 0x80)
		return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
	struct Range {
		char32_t lo, hi;
	};
	static const Range ranges[] = {
		{0xAA, 0xAA},     {0xB2, 0xB3},     {0xB5, 0xB5},     {0xB9, 0xBA},       {0xBC, 0xBE},
		{0xC0, 0xD6},     {0xD8, 0xF6},     {0xF8, 0x2C1},    {0x2C6, 0x2D1},     {0x2E0, 0x2E4},
		{0x2EC, 0x2EC},   {0x2EE, 0x2EE},   {0x370, 0x374},   {0x376, 0x377},     {0x37A, 0x37D},
		{0x37F, 0x37F},   {0x386, 0x386},   {0x388, 0x38A},   {0x38C, 0x38C},     {0x38E, 0x3A1},
		{0x3A3, 0x3F5},   {0x3F7, 0x481},   {0x48A, 0x52F},   {0x531, 0x556},     {0x560, 0x588},
		{0x5D0, 0x5EA},   {0x620, 0x64A},   {0x660, 0x669},   {0x671, 0x6D3},     {0x6F0, 0x6FC},
		{0x904, 0x939},   {0x93D, 0x93D},   {0x950, 0x950},   {0x958, 0x961},     {0x966, 0x96F},
		{0x971, 0x97F},   {0xE01, 0xE30},   {0xE40, 0xE46},   {0xE50, 0xE59},     {0x10A0, 0x10FF},
		{0x1100, 0x11FF}, {0x1CE9, 0x1CEC}, {0x1CEE, 0x1CF3}, {0x1CF5, 0x1CF6},   {0x1CFA, 0x1CFA},
		{0x1E00, 0x1F15}, {0x1F18, 0x1F1D}, {0x1F20, 0x1F45}, {0x1F48, 0x1F4D},   {0x1F50, 0x1F57},
		{0x1F59, 0x1F7D}, {0x1F80, 0x1FB4}, {0x1FB6, 0x1FBC}, {0x1FC2, 0x1FC4},   {0x1FC6, 0x1FCC},
		{0x1FD0, 0x1FD3}, {0x1FD6, 0x1FDB}, {0x1FE0, 0x1FEC}, {0x1FF2, 0x1FF4},   {0x1FF6, 0x1FFC},
		{0x2070, 0x2071}, {0x2074, 0x2079}, {0x207F, 0x2089}, {0x2090, 0x209C},   {0x2150, 0x2189},
		{0x2460, 0x249B}, {0x24EA, 0x24FF}, {0x2C00, 0x2CE4}, {0x3005, 0x3007},   {0x3021, 0x3029},
		{0x3031, 0x3035}, {0x3038, 0x303C}, {0x3041, 0x3096}, {0x309D, 0x309F},   {0x30A1, 0x30FA},
		{0x30FC, 0x30FF}, {0x3105, 0x312F}, {0x3131, 0x318E}, {0x3400, 0x4DBF},   {0x4E00, 0x9FFF},
		{0xA640, 0xA66E}, {0xA680, 0xA69D}, {0xA722, 0xA788}, {0xA78B, 0xA7CA},   {0xA8F2, 0xA8F7},
		{0xA8FB, 0xA8FB}, {0xA8FD, 0xA8FE}, {0xAC00, 0xD7A3}, {0xF900, 0xFAFF},   {0xFF10, 0xFF19},
		{0xFF21, 0xFF3A}, {0xFF41, 0xFF5A}, {0xFF66, 0xFFDC}, {0x20000, 0x3134F},
	};
	size_t lo = 0, hi = sizeof(ranges) / sizeof(ranges[0]);
	while (lo < hi) {
		size_t mid = (lo + hi) / 2;
		if (c < ranges[mid].lo)
			hi = mid;
		else if (c > ranges[mid].hi)
			lo = mid + 1;
		else
			return true;
	}
	return false;
}

bool is_word(char32_t c)
{
	return c == '_' || is_alnum(c);
}

// Simple case mapping for Latin, Greek and Cyrillic: enough for the English model's text, which is the only
// text the engine changes the case of (tidy, punctuation), and for every pack's text in capitals (a Text source's
// "capitals" option), word fixes and the profanity filter: Vietnamese's letters among them (ơ, ư, ạ to ỹ).
char32_t to_lower(char32_t c)
{
	if (c < 0x80)
		return (c >= 'A' && c <= 'Z') ? c + 32 : c;
	if ((c >= 0xC0 && c <= 0xDE && c != 0xD7))
		return c + 32;
	if (c == 0x178)
		return 0xFF;
	if (c == 0x1AF) // Ư (Vietnamese)
		return 0x1B0;
	if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x182 && c <= 0x185) ||
	    (c >= 0x1A0 && c <= 0x1A5) || (c >= 0x1DE && c <= 0x1EF) || (c >= 0x1F8 && c <= 0x21F) ||
	    (c >= 0x222 && c <= 0x233) || (c >= 0x460 && c <= 0x481) || (c >= 0x48A && c <= 0x4BF) ||
	    (c >= 0x4D0 && c <= 0x52F) || (c >= 0x1E00 && c <= 0x1E95) || (c >= 0x1EA0 && c <= 0x1EFF))
		return (c % 2 == 0) ? c + 1 : c;
	if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E) || (c >= 0x1CD && c <= 0x1DC) ||
	    (c >= 0x4C1 && c <= 0x4CE))
		return (c % 2 == 1) ? c + 1 : c;
	if (c >= 0x391 && c <= 0x3AB && c != 0x3A2)
		return c + 32;
	if (c == 0x386)
		return 0x3AC;
	if (c >= 0x388 && c <= 0x38A)
		return c + 37;
	if (c == 0x38C)
		return 0x3CC;
	if (c == 0x38E || c == 0x38F)
		return c + 63;
	if (c >= 0x410 && c <= 0x42F)
		return c + 32;
	if (c >= 0x400 && c <= 0x40F)
		return c + 80;
	return c;
}

char32_t to_upper(char32_t c)
{
	if (c < 0x80)
		return (c >= 'a' && c <= 'z') ? c - 32 : c;
	if (c >= 0xE0 && c <= 0xFE && c != 0xF7)
		return c - 32;
	if (c == 0xFF)
		return 0x178;
	if (c == 0x1B0) // ư (Vietnamese)
		return 0x1AF;
	if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x182 && c <= 0x185) ||
	    (c >= 0x1A0 && c <= 0x1A5) || (c >= 0x1DE && c <= 0x1EF) || (c >= 0x1F8 && c <= 0x21F) ||
	    (c >= 0x222 && c <= 0x233) || (c >= 0x460 && c <= 0x481) || (c >= 0x48A && c <= 0x4BF) ||
	    (c >= 0x4D0 && c <= 0x52F) || (c >= 0x1E00 && c <= 0x1E95) || (c >= 0x1EA0 && c <= 0x1EFF))
		return (c % 2 == 1) ? c - 1 : c;
	if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E) || (c >= 0x1CD && c <= 0x1DC) ||
	    (c >= 0x4C1 && c <= 0x4CE))
		return (c % 2 == 0) ? c - 1 : c;
	if (c >= 0x3B1 && c <= 0x3CB && c != 0x3C2)
		return c - 32;
	if (c == 0x3C2)
		return 0x3A3;
	if (c == 0x3AC)
		return 0x386;
	if (c >= 0x3AD && c <= 0x3AF)
		return c - 37;
	if (c == 0x3CC)
		return 0x38C;
	if (c == 0x3CD || c == 0x3CE)
		return c - 63;
	if (c >= 0x430 && c <= 0x44F)
		return c - 32;
	if (c >= 0x450 && c <= 0x45F)
		return c - 80;
	return c;
}

static bool cased_lower(char32_t c)
{
	return to_upper(c) != c || c == 0xDF || c == 0x138 || c == 0x149 || c == 0x17F;
}

static bool cased_upper(char32_t c)
{
	return to_lower(c) != c;
}

u32 strip(const u32 &s)
{
	size_t a = 0, b = s.size();
	while (a < b && is_space(s[a]))
		a++;
	while (b > a && is_space(s[b - 1]))
		b--;
	return s.substr(a, b - a);
}

u32 rstrip_chars(const u32 &s, std::u32string_view chars)
{
	size_t b = s.size();
	while (b > 0 && in_set(chars, s[b - 1]))
		b--;
	return s.substr(0, b);
}

u32 strip_chars(const u32 &s, std::u32string_view chars)
{
	size_t a = 0, b = s.size();
	while (a < b && in_set(chars, s[a]))
		a++;
	while (b > a && in_set(chars, s[b - 1]))
		b--;
	return s.substr(a, b - a);
}

std::vector<u32> split(const u32 &s)
{
	std::vector<u32> out;
	size_t i = 0, n = s.size();
	while (i < n) {
		while (i < n && is_space(s[i]))
			i++;
		size_t j = i;
		while (j < n && !is_space(s[j]))
			j++;
		if (j > i)
			out.push_back(s.substr(i, j - i));
		i = j;
	}
	return out;
}

size_t word_count(const u32 &s)
{
	size_t count = 0, i = 0, n = s.size();
	while (i < n) {
		while (i < n && is_space(s[i]))
			i++;
		if (i < n)
			count++;
		while (i < n && !is_space(s[i]))
			i++;
	}
	return count;
}

bool has_words(const u32 &s)
{
	for (char32_t c : s)
		if (!is_space(c))
			return true;
	return false;
}

u32 join(const std::vector<u32> &words, size_t from, size_t to)
{
	if (to > words.size())
		to = words.size();
	u32 out;
	for (size_t i = from; i < to; i++) {
		if (i > from)
			out.push_back(U' ');
		out += words[i];
	}
	return out;
}

u32 lower(const u32 &s)
{
	u32 out(s);
	for (auto &c : out)
		c = to_lower(c);
	return out;
}

u32 upper(const u32 &s)
{
	u32 out(s);
	for (auto &c : out)
		c = to_upper(c);
	return out;
}

bool is_lower(const u32 &s)
{
	bool cased = false;
	for (char32_t c : s) {
		if (cased_upper(c))
			return false;
		if (cased_lower(c))
			cased = true;
	}
	return cased;
}

bool is_upper(const u32 &s)
{
	bool cased = false;
	for (char32_t c : s) {
		if (cased_lower(c))
			return false;
		if (cased_upper(c))
			cased = true;
	}
	return cased;
}

} // namespace nc
