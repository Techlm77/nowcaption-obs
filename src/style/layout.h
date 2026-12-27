// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the visible words wrapped into rows of at most a width, as the desktop app wraps its caption
// passage (ui/rows.py): words go on a row while they fit; Chinese runs on with no space; a word wider than the row has
// a row of its own; a small kana or ー never starts a row (Japanese). A passage that reads right to left (Arabic,
// Persian) is then placed from the right (style/bidi.h). Widths come from a measuring function, so this needs neither
// OBS nor Qt (the renderer measures with the font; tests with character counts).
#pragma once

#include "style/word-tracker.h"

#include <functional>
#include <string>
#include <utility>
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

// One word to put on rows: its width, whether it joins the word before it (no space), whether a row may start
// with it.
struct RowItem {
	double width;
	bool joins;
	bool may_start;
};

// Rows of items, each its [first, end) in items. An item goes on the row while the row's width, a space (none if
// it joins) and its width fit max_width; an item wider than a row has a row of its own. A row never starts with an
// item that may not start one: the row breaks before the item in front of it instead (and the one in front of that
// if it may not start one either), unless the row before would be left empty.
std::vector<std::pair<size_t, size_t>> break_rows(const std::vector<RowItem> &items, double space_width,
						  double max_width);

// Whether a row may start with the word: not with a small kana or ー (Japanese, engine/words.h non_starter).
bool may_start_row(const ShownWord &word);

// texts: each word as shown (upper case already applied); words: their state (hidden ones are left out).
std::vector<Row> layout_rows(const std::vector<ShownWord> &words, const std::vector<std::string> &texts,
			     double max_width, double space_width,
			     const std::function<double(const std::string &)> &measure);
