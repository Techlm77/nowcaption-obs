// NowCaption for OBS: the caption passage as words on screen. WordTracker follows the passage from one
// update to the next, so each word keeps the time it appeared (for the fade-in), and words hidden after a
// silence stay hidden while the next ones come. wrap_chars() makes rows for a Text source.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct ShownWord {
	std::string text;    // as shown (UTF-8)
	std::string bare;    // lower case without the marks around it, for matching
	double appeared = 0; // when it first appeared (seconds)
	bool hidden = false; // hidden after a silence
	bool joins = false;  // no space before it (Chinese runs on)
};

class WordTracker {
public:
	// The passage's words (split at spaces); words that were there before keep their state, even with new
	// punctuation or case; new words appear at now. Returns true if the visible words changed.
	bool update(const std::string &passage, double now);
	void hide_all(); // the words now shown are hidden from now on
	void clear() { words_.clear(); }
	const std::vector<ShownWord> &words() const { return words_; }
	bool any_visible() const;

private:
	std::vector<ShownWord> words_;
};

// The visible words as rows of at most max_chars characters (a word longer than that has a row of its own),
// the last `rows` of them, joined by newlines.
std::string wrap_chars(const std::vector<ShownWord> &words, int max_chars, int rows, bool uppercase);
std::string upper_utf8(const std::string &s);
