// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the profanity filter. Words from a list for the caption language are masked ("f***": the
// first letter kept), hidden ("****") or removed, as the user chose; it is off unless they turn it on. Words
// are matched whole (and a phrase of several words, word for word), after the word fixes, without case but with
// accents: "año" is not "ano". The marks around a word and an 's stay. A language written without spaces
// (Chinese) has its entries found as runs of characters inside the text. Applied to the passage and to each
// line, so every output shows the same: the caption source, a Text source, stream captions and subtitle files.
// Pure: no OBS.
#pragma once

#include "engine/text.h"

#include <string>
#include <unordered_map>
#include <vector>

enum class ProfanityMode { Off, Mask, Hide, Remove };

ProfanityMode profanity_mode(const std::string &setting); // "mask", "hide", "remove"; anything else: Off

class ProfanityFilter {
public:
	ProfanityFilter() = default;
	// list: a list's text, one entry a line (a line starting with # is a note). left_out: entries not filtered,
	// one a line, for this language only.
	ProfanityFilter(const std::string &list, ProfanityMode mode, const std::string &left_out = "");

	bool active() const { return mode_ != ProfanityMode::Off && (!phrases_.empty() || !runs_.empty()); }
	std::string apply(const std::string &text) const; // a passage or a line, UTF-8

private:
	nc::u32 apply_words(const nc::u32 &text) const;
	nc::u32 apply_runs(const nc::u32 &text) const;

	ProfanityMode mode_ = ProfanityMode::Off;
	// first word (lower case) -> the phrases starting with it, longest first
	std::unordered_map<nc::u32, std::vector<std::vector<nc::u32>>> phrases_;
	std::vector<nc::u32> runs_; // entries with Chinese characters, without spaces, longest first
};

// The entries a language leaves out, from the file of entries left out: "code<space>entry" lines, # for notes.
std::string left_out_for(const std::string &file, const std::string &language);
