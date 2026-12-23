// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the desktop app's engine/tokens.py, ported (see tokens.h).
#include "engine/tokens.h"

#include <cmath>
#include <utility>

namespace nc {

// Two tokens are on the same frame when their times are closer than this: frames are 80 ms apart for
// NowCaption's models, and no model's are closer than the 10 ms step of the audio features.
static const double SAME_FRAME_S = 0.005;

u32 join_tokens(const std::vector<u32> &tokens, const std::vector<float> &times)
{
	size_t n = tokens.size();
	auto all = [&](void) {
		u32 s;
		for (auto &t : tokens)
			s += t;
		return strip(s);
	};
	if (times.size() != n)
		return all();
	auto starts_word = [&](size_t i) {
		return !tokens[i].empty() && tokens[i][0] == U' ';
	};
	std::vector<std::pair<size_t, size_t>> copies;
	for (size_t i = 1; i < n; i++) {
		if (!(std::fabs((double)times[i] - (double)times[i - 1]) < SAME_FRAME_S) || !starts_word(i))
			continue;
		size_t first = i - 1;
		while (first && !starts_word(first))
			first--;
		size_t end = i + 1;
		while (end < n && !starts_word(end))
			end++;
		u32 before, word;
		for (size_t k = first; k < i; k++)
			before += tokens[k];
		for (size_t k = i; k < end; k++)
			word += tokens[k];
		if (word == before || (end == n && before.compare(0, word.size(), word) == 0))
			copies.emplace_back(i, end);
	}
	if (copies.empty())
		return all();
	u32 kept;
	size_t at = 0;
	for (auto &c : copies) {
		for (size_t k = at; k < c.first; k++)
			kept += tokens[k];
		at = c.second;
	}
	for (size_t k = at; k < n; k++)
		kept += tokens[k];
	return strip(kept);
}

} // namespace nc
