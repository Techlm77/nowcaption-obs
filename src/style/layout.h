// NowCaption for OBS: the visible words wrapped into rows of at most a width, as the desktop app wraps its
// caption passage (ui/rows.py): words go on a row while they fit; Chinese runs on with no space; a word wider
// than the row has a row of its own. A passage that reads right to left (Persian) is then placed from the right
// (style/bidi.h). Widths come from a measuring function, so this needs neither OBS nor Qt (the renderer
// measures with the font; tests with character counts).
#pragma once

#include "style/word-tracker.h"

#include <functional>
#include <string>
#include <vector>

struct RowWord {
	size_t index; // into the words given
	double x;     // from the row's left edge
	double width;
	bool right_to_left = false; // a number or marks drawn right to left (style/bidi.h shape_right_to_left)
};

struct Row {
	std::vector<RowWord> words; // in the order they are drawn, left to right
	double width = 0;
	std::string key; // the row's words without marks: how the glide knows a row again
};

// texts: each word as shown (upper case already applied); words: their state (hidden ones are left out).
std::vector<Row> layout_rows(const std::vector<ShownWord> &words, const std::vector<std::string> &texts,
			     double max_width, double space_width,
			     const std::function<double(const std::string &)> &measure);
