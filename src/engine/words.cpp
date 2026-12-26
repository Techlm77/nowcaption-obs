// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: Chinese text as words, as the desktop app's words.py handles it (see words.h).
#include "engine/words.h"

namespace nc {

static constexpr std::u32string_view ASCII_OPEN = U"([{";
static constexpr std::u32string_view ASCII_CLOSE = U".,!?;:)]}%";

// words.py: where a word ends inside text with no space: before a character or opening mark (not straight
// after an opening mark), and after a character or closing mark (not before a closing mark).
static bool boundary(char32_t a, char32_t b)
{
	if (!is_space(a) && !in_set(CJK_OPEN, a) && !in_set(ASCII_OPEN, a) && (is_cjk(b) || in_set(CJK_OPEN, b)))
		return true;
	if ((is_cjk(a) || in_set(CJK_CLOSE, a)) && !is_space(b) && !in_set(CJK_CLOSE, b) && !in_set(ASCII_CLOSE, b))
		return true;
	return false;
}

u32 spaced(const u32 &text)
{
	if (text.empty())
		return text;
	u32 out;
	out.reserve(text.size() + text.size() / 2);
	out.push_back(text[0]);
	for (size_t i = 1; i < text.size(); i++) {
		if (boundary(text[i - 1], text[i]))
			out.push_back(U' ');
		out.push_back(text[i]);
	}
	return out;
}

bool has_cjk(const u32 &text)
{
	for (char32_t c : text)
		if (is_cjk(c))
			return true;
	return false;
}

bool has_devanagari(const u32 &text)
{
	for (char32_t c : text)
		if (is_devanagari(c))
			return true;
	return false;
}

static bool latin(char32_t c)
{
	return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool tight(const std::string &language)
{
	return language == "ja";
}

u32 gap(const u32 &a, const u32 &b, bool tight)
{
	if (a.empty() || b.empty())
		return U" ";
	char32_t x = a.back(), y = b.front();
	if (!boundary(x, y))
		return U" ";
	if ((is_cjk(x) && latin(y)) || (latin(x) && is_cjk(y)))
		return tight ? U"" : U" ";
	return U"";
}

u32 joined(const std::vector<u32> &words, bool tight)
{
	if (words.empty())
		return U"";
	u32 out = words[0];
	for (size_t i = 1; i < words.size(); i++) {
		out += gap(words[i - 1], words[i], tight);
		out += words[i];
	}
	return out;
}

bool non_starter(char32_t c)
{
	return in_set(U"ぁぃぅぇぉっゃゅょゎゕゖァィゥェォッャュョヮヵヶー", c) || (c >= 0x31F0 && c <= 0x31FF);
}

u32 unspaced(const u32 &text, bool tight)
{
	if (!has_cjk(text))
		return text;
	u32 out;
	size_t start = 0;
	while (true) {
		size_t nl = text.find(U'\n', start);
		u32 line = text.substr(start, nl == u32::npos ? u32::npos : nl - start);
		out += joined(split(line), tight);
		if (nl == u32::npos)
			break;
		out.push_back(U'\n');
		start = nl + 1;
	}
	return out;
}

std::vector<u32> units(const u32 &text)
{
	return split(spaced(text));
}

} // namespace nc
