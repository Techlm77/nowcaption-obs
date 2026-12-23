// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: right-to-left captions placed word by word (see bidi.h).
#include "style/bidi.h"

#include "engine/text.h"
#include "style/bidi-table.h"

#include <algorithm>
#include <iterator>

namespace bidi {

Class class_of(char32_t c)
{
	auto it = std::upper_bound(std::begin(BIDI_RANGES), std::end(BIDI_RANGES), c,
				   [](char32_t v, const auto &r) { return v < r.first; });
	if (it == std::begin(BIDI_RANGES))
		return Class::Other;
	--it;
	return c <= it->last ? it->cls : Class::Other;
}

namespace {

enum class Kind { L, R, Number, Neutral };

struct Word {
	Kind kind = Kind::Neutral;
	bool european = false; // a number in European digits (EN), which takes the direction of a Latin word before it
	int l = 0, r = 0;      // its left-to-right and right-to-left letters
};

// A word's direction is its first letter's (as Qt shapes a word); one without letters is a number if it has digits.
Word word_of(const std::string &text)
{
	Word w;
	bool strong = false, en = false, an = false;
	for (char32_t c : nc::from_utf8(text)) {
		Class k = class_of(c);
		if ((k == Class::L || k == Class::R) && !strong) {
			strong = true;
			w.kind = k == Class::L ? Kind::L : Kind::R;
		}
		w.l += k == Class::L ? 1 : 0;
		w.r += k == Class::R ? 1 : 0;
		en = en || k == Class::EN;
		an = an || k == Class::AN;
	}
	if (!strong && (en || an)) {
		w.kind = Kind::Number;
		w.european = !an;
	}
	return w;
}

} // namespace

bool right_to_left(const std::vector<std::string> &words)
{
	long l = 0, r = 0;
	for (const std::string &t : words) {
		Word w = word_of(t);
		l += w.l;
		r += w.r;
	}
	return r > l;
}

std::vector<bool> left_to_right_words(const std::vector<std::string> &words)
{
	size_t n = words.size();
	std::vector<Word> w(n);
	for (size_t i = 0; i < n; i++)
		w[i] = word_of(words[i]);
	// 0: right to left, 1: left to right, -1: neutral, still to be resolved
	std::vector<int> dir(n, -1);
	Kind strong = Kind::R; // the passage's own direction before its first letter
	for (size_t i = 0; i < n; i++) {
		if (w[i].kind == Kind::L || w[i].kind == Kind::R) {
			strong = w[i].kind;
			dir[i] = strong == Kind::L;
		} else if (w[i].kind == Kind::Number) {
			// a number in European digits after a Latin word reads with it; any other number is a word of its own,
			// read right to left among the others (its digits still read left to right inside it)
			dir[i] = w[i].european && strong == Kind::L;
		}
	}
	// marks with no letters or digits go with the words around them when both read left to right; otherwise with
	// the passage, right to left (the passage's ends count as right to left)
	for (size_t i = 0; i < n;) {
		if (dir[i] >= 0) {
			i++;
			continue;
		}
		size_t j = i;
		while (j < n && dir[j] < 0)
			j++;
		bool ltr = i > 0 && dir[i - 1] == 1 && j < n && dir[j] == 1;
		for (; i < j; i++)
			dir[i] = ltr;
	}
	std::vector<bool> out(n);
	for (size_t i = 0; i < n; i++)
		out[i] = dir[i] == 1;
	return out;
}

bool shape_right_to_left(const std::string &word, bool left_to_right)
{
	Kind k = word_of(word).kind;
	return !left_to_right && (k == Kind::Number || k == Kind::Neutral);
}

bool place_rows(std::vector<Row> &rows, const std::vector<std::string> &texts)
{
	std::vector<std::string> passage;
	for (const Row &row : rows)
		for (const RowWord &rw : row.words)
			passage.push_back(texts[rw.index]);
	if (!right_to_left(passage))
		return false;
	std::vector<bool> ltr = left_to_right_words(passage);
	size_t k = 0; // the passage's word at the row's start
	for (Row &row : rows) {
		std::vector<RowWord> &ws = row.words;
		// mirror the row, with each run of left-to-right words (or a single right-to-left word) as one block whose
		// inside keeps its order: the spaces between words stay as they were
		for (size_t i = 0; i < ws.size();) {
			size_t j = i + 1;
			if (ltr[k + i])
				while (j < ws.size() && ltr[k + j])
					j++;
			double from = ws[i].x, to = ws[j - 1].x + ws[j - 1].width;
			for (size_t m = i; m < j; m++) {
				ws[m].x = row.width - to + (ws[m].x - from);
				ws[m].right_to_left = shape_right_to_left(texts[ws[m].index], ltr[k + m]);
			}
			i = j;
		}
		k += ws.size();
		std::stable_sort(ws.begin(), ws.end(), [](const RowWord &a, const RowWord &b) { return a.x < b.x; });
	}
	return true;
}

} // namespace bidi
