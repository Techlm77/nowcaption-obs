// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions in a language written right to left (Arabic, Persian) placed word by word, by the rule
// the desktop app and NowCaption Web use. A passage reads right to left when it has more right-to-left letters
// (Unicode's bidi classes R and AL) than left-to-right ones (L). Each of its rows is then laid from the right: the
// row's first word at its right end, the next to its left. A run of left-to-right words (Latin words, and a number
// after a Latin word, as in "Windows 11") keeps its own order inside the row. This is the Unicode bidi algorithm
// (UAX #9) with whole words in place of characters; the letters inside a word are Qt's to shape. Any other passage is
// left as it is. Pure: no OBS, no Qt.
#pragma once

#include "style/layout.h"

#include <cstdint>
#include <string>
#include <vector>

namespace bidi {

// A character's direction: L, R (Unicode's R and AL), EN (European digits, Persian's ۰-۹ among them), AN (Arabic
// digits), ET (a percent sign and the other marks that read with European digits, as in "50%"), or Other (marks,
// spaces, symbols).
enum class Class : uint8_t { Other, L, R, EN, AN, ET };
Class class_of(char32_t c);

// Words as shown, in reading order.
bool right_to_left(const std::vector<std::string> &words);
// For each word of a right-to-left passage: whether it is laid left to right, in a run with its neighbours.
std::vector<bool> left_to_right_words(const std::vector<std::string> &words);
// A word with no letters (a number or marks) that reads right to left here, so its marks belong on its left.
bool shape_right_to_left(const std::string &word, bool left_to_right);

// The rows of a right-to-left passage placed from the right: each word's x from the row's left edge, and the
// row's words in the order they are drawn, left to right. texts: every word as shown, by RowWord::index. A
// left-to-right passage is not touched. Returns whether the passage reads right to left.
bool place_rows(std::vector<Row> &rows, const std::vector<std::string> &texts);

} // namespace bidi
