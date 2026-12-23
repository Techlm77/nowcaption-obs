// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: word fixes: words the speech model mishears, and how to write them (the desktop app's
// words.py WordFixes, ported line by line). Each fix is (heard, write). heard is what the model writes instead,
// such as "obstudio" for "OBS Studio" (it was never taught some names); every time it says that, write is shown
// instead. Without heard, the fix only spells write the user's way (casing, such as "NVIDIA") wherever the model
// hears it right. The model writes lower-case words, so heard is matched without case, and only as whole words;
// Chinese is matched one character to a word, inside running text. The Captioner applies heard() to the model's
// words before punctuation, and spelled() to the punctuated words, keeping their marks and an 's: "nvidia's."
// shows as "NVIDIA's.".
#pragma once

#include "engine/text.h"

#include <string>
#include <utility>
#include <vector>

namespace nc {

class WordFixes {
public:
	using Fix = std::pair<std::string, std::string>; // (heard, write), UTF-8

	WordFixes() = default;
	explicit WordFixes(const std::vector<Fix> &fixes);

	explicit operator bool() const { return !fixes_.empty(); }
	bool operator==(const WordFixes &o) const { return fixes_ == o.fixes_; }
	bool operator!=(const WordFixes &o) const { return !(*this == o); }
	const std::vector<std::pair<u32, u32>> &fixes() const { return fixes_; } // as kept: spaces tidied

	// The model's raw words with each misheard phrase replaced (still lower case). A phrase that is part of the
	// right words already ("studio" in "visual studio" for a fix that writes "Visual Studio") is left alone.
	u32 heard(const u32 &raw) const;
	// Punctuated words with the user's spelling; the same number of words.
	std::vector<u32> spelled(const std::vector<u32> &words) const;

	struct Core {
		u32 before, word, after; // marks before; the word; marks and 's after
	};
	static Core core(const u32 &word);

private:
	struct Swap {
		std::vector<u32> heard, right; // as whole words, with any spaces between them
		u32 write;
	};
	std::vector<std::pair<u32, u32>> fixes_;
	std::vector<Swap> swaps_;
	std::vector<std::pair<std::vector<u32>, std::vector<u32>>> spell_; // lower-case words -> their spelling
};

// Word fixes as a filter's settings keep them (and NowCaption Web imports them): one fix a line, "heard -> written"
// (or →, =>), or just "written" for a spelling. bad: how many lines could not be read (nothing after the arrow, two
// arrows).
std::vector<WordFixes::Fix> parse_word_fixes(const std::string &text, int *bad = nullptr);

} // namespace nc
