// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the profanity filter (see profanity.h).
#include "outputs/profanity.h"

#include "engine/word-fixes.h"
#include "engine/words.h"

#include <algorithm>
#include <unordered_set>

using namespace nc;

ProfanityMode profanity_mode(const std::string &setting)
{
	if (setting == "mask")
		return ProfanityMode::Mask;
	if (setting == "hide")
		return ProfanityMode::Hide;
	if (setting == "remove")
		return ProfanityMode::Remove;
	return ProfanityMode::Off;
}

// A list's entries: one a line, spaces tidied, lower case; blank lines and notes (#) left out.
static std::vector<u32> entries_of(const std::string &text)
{
	std::vector<u32> out;
	u32 all = from_utf8(text);
	size_t start = 0;
	for (;;) {
		size_t nl = all.find(U'\n', start);
		u32 line = join(split(lower(all.substr(start, nl == u32::npos ? u32::npos : nl - start))));
		if (!line.empty() && line[0] != U'#')
			out.push_back(line);
		if (nl == u32::npos)
			return out;
		start = nl + 1;
	}
}

ProfanityFilter::ProfanityFilter(const std::string &list, ProfanityMode mode, const std::string &left_out) : mode_(mode)
{
	std::vector<u32> skip_list = entries_of(left_out);
	std::unordered_set<u32> skip(skip_list.begin(), skip_list.end());
	for (const u32 &e : entries_of(list)) {
		if (skip.count(e))
			continue;
		if (has_cjk(e)) {
			u32 run;
			for (char32_t c : e)
				if (!is_space(c))
					run += c;
			runs_.push_back(run);
			continue;
		}
		std::vector<u32> words = split(e);
		phrases_[words[0]].push_back(words);
	}
	for (auto &kv : phrases_)
		std::stable_sort(kv.second.begin(), kv.second.end(),
				 [](const auto &a, const auto &b) { return a.size() > b.size(); });
	std::stable_sort(runs_.begin(), runs_.end(), [](const u32 &a, const u32 &b) { return a.size() > b.size(); });
}

static constexpr std::u32string_view SENTENCE_ENDS = U".?!…。？！؟";
static constexpr std::u32string_view MARKS = U".,?!;:…\"'»”’)。，？！：；、،؛؟";

static u32 hidden(const u32 &word, ProfanityMode mode)
{
	u32 out(word.size(), U'*');
	if (mode == ProfanityMode::Mask && !word.empty())
		out[0] = word[0];
	return out;
}

u32 ProfanityFilter::apply_words(const u32 &text) const
{
	std::vector<u32> words = split(text);
	std::vector<WordFixes::Core> cores;
	std::vector<u32> lowered;
	for (const u32 &w : words) {
		cores.push_back(WordFixes::core(w));
		lowered.push_back(lower(cores.back().word));
	}
	std::vector<u32> out;
	bool changed = false;
	for (size_t i = 0; i < words.size();) {
		size_t len = 0;
		auto it = phrases_.find(lowered[i]);
		if (it != phrases_.end())
			for (const auto &phrase : it->second) {
				bool same = i + phrase.size() <= words.size();
				for (size_t k = 1; k < phrase.size() && same; k++)
					same = lowered[i + k] == phrase[k];
				if (same) {
					len = phrase.size();
					break;
				}
			}
		if (!len) {
			out.push_back(words[i++]);
			continue;
		}
		changed = true;
		for (size_t k = i; k < i + len; k++) {
			const WordFixes::Core &c = cores[k];
			if (mode_ != ProfanityMode::Remove) {
				out.push_back(c.before + hidden(c.word, mode_) + c.after);
				continue;
			}
			// removed with its marks; a sentence's end stays, on the word before (if it has no mark of its own)
			for (char32_t m : c.after)
				if (in_set(SENTENCE_ENDS, m) && !out.empty() && !in_set(MARKS, out.back().back())) {
					out.back() += m;
					break;
				}
		}
		i += len;
	}
	return changed ? join(out) : text;
}

u32 ProfanityFilter::apply_runs(const u32 &text) const
{
	if (runs_.empty() || !has_cjk(text))
		return text;
	u32 plain = unspaced(text);
	u32 out;
	bool changed = false;
	for (size_t p = 0; p < plain.size();) {
		size_t len = 0;
		for (const u32 &r : runs_)
			if (plain.compare(p, r.size(), r) == 0) {
				len = r.size();
				break;
			}
		if (!len) {
			out += plain[p++];
			continue;
		}
		changed = true;
		if (mode_ != ProfanityMode::Remove)
			out += hidden(plain.substr(p, len), mode_);
		p += len;
	}
	if (!changed)
		return text;
	return plain == text ? out : spaced(out);
}

std::string ProfanityFilter::apply(const std::string &text) const
{
	if (!active() || text.empty())
		return text;
	u32 t = from_utf8(text);
	u32 out = apply_words(apply_runs(t));
	return out == t ? text : to_utf8(out);
}

std::string left_out_for(const std::string &file, const std::string &language)
{
	std::string out;
	size_t start = 0;
	while (start <= file.size()) {
		size_t nl = file.find('\n', start);
		std::string line = file.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
		size_t sp = line.find(' ');
		if (!line.empty() && line[0] != '#' && sp != std::string::npos && line.substr(0, sp) == language)
			out += line.substr(sp + 1) + "\n";
		if (nl == std::string::npos)
			break;
		start = nl + 1;
	}
	return out;
}
