// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the caption passage as words on screen (see word-tracker.h).
#include "style/word-tracker.h"

#include "engine/text.h"
#include "engine/words.h"
#include "style/layout.h"

#include <algorithm>

using namespace nc;

static constexpr std::u32string_view EDGE_MARKS = U".,?!;:\"'()[]¿¡…“”‘’«»-" NC_CJK_OPEN NC_CJK_CLOSE;

static std::string bare_of(const u32 &w)
{
	u32 s = strip_chars(w, EDGE_MARKS);
	return to_utf8(lower(s.empty() ? w : s));
}

// For each of b's words, the word of a it continues (or -1): a's first lines may have gone (the passage keeps
// its last lines), then the two agree up to where the words still being spoken start; there the longest
// common subsequence, and words between matches paired in order (a word that grew or was reworded keeps
// its time, as the desktop app's difflib alignment does).
static std::vector<int> align(const std::vector<std::string> &a, const std::vector<std::string> &b)
{
	std::vector<int> map(b.size(), -1);
	if (a.empty() || b.empty())
		return map;
	size_t k = 0, m = std::min<size_t>({8, a.size(), b.size()}), limit = std::min<size_t>(a.size(), 3000);
	bool found = false;
	for (k = 0; k < limit && !found; k++) {
		size_t n = std::min(m, a.size() - k);
		found = n > 0;
		for (size_t j = 0; j < n && found; j++)
			found = a[k + j] == b[j];
		if (found)
			break;
	}
	if (!found)
		k = 0;
	size_t i = k, j = 0;
	while (i < a.size() && j < b.size() && a[i] == b[j])
		map[j++] = (int)i++;
	// the rest: at most the last 200 words of each
	size_t ai = std::max(i, a.size() > 200 ? a.size() - 200 : 0),
	       bj = std::max(j, b.size() > 200 ? b.size() - 200 : 0);
	size_t na = a.size() - ai, nb = b.size() - bj;
	if (!na || !nb)
		return map;
	std::vector<uint16_t> dp((na + 1) * (nb + 1), 0);
	auto at = [&](size_t x, size_t y) -> uint16_t & {
		return dp[x * (nb + 1) + y];
	};
	for (size_t x = na; x-- > 0;)
		for (size_t y = nb; y-- > 0;)
			at(x, y) = a[ai + x] == b[bj + y] ? at(x + 1, y + 1) + 1 : std::max(at(x + 1, y), at(x, y + 1));
	std::vector<std::pair<size_t, size_t>> matches;
	size_t x = 0, y = 0;
	while (x < na && y < nb) {
		if (a[ai + x] == b[bj + y]) {
			matches.emplace_back(x, y);
			x++;
			y++;
		} else if (at(x + 1, y) >= at(x, y + 1)) {
			x++;
		} else {
			y++;
		}
	}
	matches.emplace_back(na, nb);
	size_t px = 0, py = 0;
	for (auto &mt : matches) {
		size_t pair = std::min(mt.first - px, mt.second - py);
		for (size_t d = 0; d < pair; d++)
			map[bj + py + d] = (int)(ai + px + d);
		if (mt.first < na)
			map[bj + mt.second] = (int)(ai + mt.first);
		px = mt.first + 1;
		py = mt.second + 1;
	}
	return map;
}

bool WordTracker::update(const std::string &passage, double now)
{
	std::vector<u32> parts = split(from_utf8(passage));
	std::vector<ShownWord> next(parts.size());
	std::vector<std::string> old_bare, new_bare;
	for (auto &w : words_)
		old_bare.push_back(w.bare);
	for (size_t i = 0; i < parts.size(); i++) {
		next[i].text = to_utf8(parts[i]);
		next[i].bare = bare_of(parts[i]);
		next[i].joins = i > 0 && gap(parts[i - 1], parts[i], tight_).empty();
		new_bare.push_back(next[i].bare);
	}
	std::vector<int> map = align(old_bare, new_bare);
	bool changed = false;
	for (size_t i = 0; i < next.size(); i++) {
		if (map[i] >= 0) {
			const ShownWord &o = words_[(size_t)map[i]];
			next[i].appeared = o.appeared;
			next[i].hidden = o.hidden;
			changed = changed || (!o.hidden && o.text != next[i].text);
		} else {
			next[i].appeared = now;
			changed = true;
		}
	}
	size_t visible_before = 0, visible_after = 0;
	for (auto &w : words_)
		visible_before += !w.hidden;
	for (auto &w : next)
		visible_after += !w.hidden;
	changed = changed || visible_before != visible_after;
	words_ = std::move(next);
	return changed;
}

bool WordTracker::set_tight(bool tight)
{
	if (tight == tight_)
		return false;
	tight_ = tight;
	bool changed = false;
	for (size_t i = 1; i < words_.size(); i++) {
		bool joins = gap(from_utf8(words_[i - 1].text), from_utf8(words_[i].text), tight_).empty();
		changed = changed || joins != words_[i].joins;
		words_[i].joins = joins;
	}
	return changed;
}

void WordTracker::hide_all()
{
	for (auto &w : words_)
		w.hidden = true;
}

bool WordTracker::any_visible() const
{
	for (auto &w : words_)
		if (!w.hidden)
			return true;
	return false;
}

std::string upper_utf8(const std::string &s)
{
	return to_utf8(upper(from_utf8(s)));
}

std::string wrap_chars(const std::vector<ShownWord> &words, int max_chars, int rows, bool uppercase)
{
	std::vector<u32> texts;
	std::vector<RowItem> items;
	for (auto &w : words) {
		if (w.hidden)
			continue;
		texts.push_back(from_utf8(uppercase ? upper_utf8(w.text) : w.text));
		items.push_back({(double)texts.back().size(), w.joins && !items.empty(), may_start_row(w)});
	}
	std::vector<u32> lines;
	for (auto &r : break_rows(items, 1, max_chars)) {
		u32 line;
		for (size_t k = r.first; k < r.second; k++) {
			if (k > r.first && !items[k].joins)
				line += U' ';
			line += texts[k];
		}
		lines.push_back(line);
	}
	size_t from = lines.size() > (size_t)rows ? lines.size() - (size_t)rows : 0;
	std::string out;
	for (size_t i = from; i < lines.size(); i++) {
		if (i > from)
			out += "\n";
		out += to_utf8(lines[i]);
	}
	return out;
}
