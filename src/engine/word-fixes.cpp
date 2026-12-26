// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: word fixes (see word-fixes.h).
#include "engine/word-fixes.h"

#include "engine/words.h"

#include <algorithm>

namespace nc {

// What punctuation may put around a word (words.py EDGE_MARKS).
static constexpr std::u32string_view EDGE_MARKS =
	U".,?!;:\"'()[]¿¡…“”‘’«»-" NC_CJK_OPEN NC_CJK_CLOSE NC_ARABIC_MARKS NC_DEVANAGARI_MARKS;

static bool word_or_apostrophe(char32_t c)
{
	return is_word(c) || c == U'\'';
}

// phrase(text).match at s (words.py): the words as whole words, with any spaces between them. Returns where the
// match ends, or npos.
static size_t match_at(const u32 &text, size_t s, const std::vector<u32> &words)
{
	if (s > 0 && word_or_apostrophe(text[s - 1])) // (?<![\w'])
		return u32::npos;
	size_t p = s;
	for (size_t k = 0; k < words.size(); k++) {
		if (k > 0) { // \s+
			if (p >= text.size() || !is_space(text[p]))
				return u32::npos;
			while (p < text.size() && is_space(text[p]))
				p++;
		}
		if (text.compare(p, words[k].size(), words[k]) != 0)
			return u32::npos;
		p += words[k].size();
	}
	if (p < text.size() && word_or_apostrophe(text[p])) // (?![\w'])
		return u32::npos;
	return p;
}

// Every match, left to right, none overlapping (finditer).
static std::vector<std::pair<size_t, size_t>> find_all(const u32 &text, const std::vector<u32> &words)
{
	std::vector<std::pair<size_t, size_t>> out;
	for (size_t s = 0; s < text.size();) {
		size_t e = match_at(text, s, words);
		if (e == u32::npos) {
			s++;
			continue;
		}
		out.emplace_back(s, e);
		s = e > s ? e : s + 1;
	}
	return out;
}

static u32 tidied(const std::string &s)
{
	return join(split(from_utf8(s)));
}

WordFixes::WordFixes(const std::vector<Fix> &fixes)
{
	std::vector<std::pair<u32, u32>> swaps;
	for (const Fix &f : fixes) {
		u32 write = tidied(f.second), heard = join(split(lower(from_utf8(f.first))));
		if (write.empty())
			continue;
		fixes_.emplace_back(heard, write);
		std::vector<u32> words = units(write), key;
		for (const u32 &w : words)
			key.push_back(lower(w));
		auto it = std::find_if(spell_.begin(), spell_.end(), [&](const auto &s) { return s.first == key; });
		if (it != spell_.end())
			it->second = words; // a dict keeps the first one's place
		else
			spell_.emplace_back(key, words);
		if (!heard.empty() && heard != lower(write))
			swaps.emplace_back(join(units(heard)), join(units(lower(write))));
	}
	std::stable_sort(swaps.begin(), swaps.end(), [](const auto &a, const auto &b) {
		return a.first.size() > b.first.size(); // "and video card" before "and video"
	});
	for (auto &s : swaps)
		swaps_.push_back({units(s.first), units(s.second), s.second});
	std::stable_sort(spell_.begin(), spell_.end(), [](const auto &a, const auto &b) {
		return a.first.size() > b.first.size(); // the longest phrase first
	});
}

u32 WordFixes::heard(const u32 &input) const
{
	u32 raw = input;
	for (const Swap &s : swaps_) {
		// Matched without case: the English model writes lower case, but a language pack writes Latin words as
		// they are ("OB" in Japanese), and the fix's heard words are kept in lower case. lower() keeps one
		// character per character, so places found in it are the same places in raw.
		const u32 low = lower(raw);
		std::vector<std::pair<size_t, size_t>> found = find_all(low, s.heard);
		if (found.empty())
			continue;
		std::vector<std::pair<size_t, size_t>> spans = find_all(low, s.right);
		u32 out;
		size_t at = 0;
		for (const auto &f : found) {
			const size_t a = f.first, b = f.second; // not captured as structured bindings (C++20 only)
			bool inside = std::any_of(spans.begin(), spans.end(),
						  [a, b](const auto &r) { return r.first <= a && b <= r.second; });
			out += raw.substr(at, a - at);
			out += inside ? raw.substr(a, b - a) : s.write;
			at = b;
		}
		out += raw.substr(at);
		raw = std::move(out);
	}
	return raw;
}

std::vector<u32> WordFixes::spelled(const std::vector<u32> &words) const
{
	if (spell_.empty())
		return words;
	std::vector<u32> out(words);
	std::vector<Core> cores;
	for (const u32 &w : out)
		cores.push_back(core(w));
	for (size_t i = 0; i < out.size();) {
		bool found = false;
		for (const auto &[key, spelling] : spell_) {
			size_t n = key.size();
			if (i + n > out.size())
				continue;
			bool same = true;
			for (size_t j = 0; j < n && same; j++)
				same = lower(cores[i + j].word) == key[j];
			if (!same)
				continue;
			for (size_t j = 0; j < n; j++)
				if (cores[i + j].word != spelling[j])
					out[i + j] = cores[i + j].before + spelling[j] + cores[i + j].after;
			i += n;
			found = true;
			break;
		}
		if (!found)
			i++;
	}
	return out;
}

WordFixes::Core WordFixes::core(const u32 &word)
{
	size_t start = 0, end = word.size();
	while (start < end && in_set(EDGE_MARKS, word[start]))
		start++;
	while (end > start && in_set(EDGE_MARKS, word[end - 1]))
		end--;
	u32 c = word.substr(start, end - start);
	for (const u32 &s : {u32(U"'s"), u32(U"’s")}) {
		u32 l = lower(c);
		if (c.size() > 2 && l.compare(l.size() - 2, 2, s) == 0)
			return {word.substr(0, start), c.substr(0, c.size() - 2),
				c.substr(c.size() - 2) + word.substr(end)};
	}
	return {word.substr(0, start), c, word.substr(end)};
}

static std::vector<u32> lines_of(const u32 &text)
{
	std::vector<u32> lines;
	size_t start = 0;
	for (size_t nl; (nl = text.find(U'\n', start)) != u32::npos; start = nl + 1)
		lines.push_back(text.substr(start, nl - start));
	lines.push_back(text.substr(start));
	return lines;
}

std::vector<WordFixes::Fix> parse_word_fixes(const std::string &text, int *bad)
{
	std::vector<WordFixes::Fix> out;
	int wrong = 0;
	for (const u32 &raw : lines_of(from_utf8(text))) {
		u32 line = strip(raw);
		if (line.empty())
			continue;
		size_t at = u32::npos, len = 0;
		int arrows = 0;
		for (const u32 &arrow : {u32(U"->"), u32(U"→"), u32(U"=>")})
			for (size_t p = line.find(arrow); p != u32::npos; p = line.find(arrow, p + arrow.size())) {
				arrows++;
				at = p;
				len = arrow.size();
			}
		if (arrows > 1) {
			wrong++;
			continue;
		}
		u32 heard = arrows ? strip(line.substr(0, at)) : U"";
		u32 write = arrows ? strip(line.substr(at + len)) : line;
		if (write.empty()) {
			wrong++;
			continue;
		}
		out.emplace_back(to_utf8(heard), to_utf8(write));
	}
	if (bad)
		*bad = wrong;
	return out;
}

} // namespace nc
