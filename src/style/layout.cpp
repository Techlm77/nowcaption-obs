// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the visible words wrapped into rows (see layout.h).
#include "style/layout.h"

#include "engine/text.h"
#include "engine/words.h"
#include "style/bidi.h"

std::vector<std::pair<size_t, size_t>> break_rows(const std::vector<RowItem> &items, double space_width,
						  double max_width)
{
	std::vector<std::pair<size_t, size_t>> rows;
	size_t first = 0;
	double width = 0;
	for (size_t i = 0; i < items.size(); i++) {
		double gap = i == first || items[i].joins ? 0 : space_width;
		if (i > first && width + gap + items[i].width > max_width) {
			size_t start = i; // where the next row starts
			while (start > first + 1 && !items[start].may_start)
				start--;
			if (!items[start].may_start)
				start = i; // the row before would be empty: break where it overflows after all
			rows.emplace_back(first, start);
			first = start;
			width = 0;
			for (size_t k = first; k < i; k++)
				width += (k == first || items[k].joins ? 0 : space_width) + items[k].width;
			gap = i == first || items[i].joins ? 0 : space_width;
		}
		width += gap + items[i].width;
	}
	if (first < items.size())
		rows.emplace_back(first, items.size());
	return rows;
}

bool may_start_row(const ShownWord &word)
{
	nc::u32 t = nc::from_utf8(word.text);
	return t.empty() || !nc::non_starter(t[0]);
}

std::vector<Row> layout_rows(const std::vector<ShownWord> &words, const std::vector<std::string> &texts,
			     double max_width, double space_width,
			     const std::function<double(const std::string &)> &measure)
{
	std::vector<size_t> shown; // the visible words' indices
	std::vector<RowItem> items;
	for (size_t i = 0; i < words.size(); i++) {
		if (words[i].hidden)
			continue;
		shown.push_back(i);
		items.push_back({measure(texts[i]), words[i].joins, may_start_row(words[i])});
	}
	std::vector<Row> rows;
	for (auto &span : break_rows(items, space_width, max_width)) {
		Row row;
		for (size_t k = span.first; k < span.second; k++) {
			size_t i = shown[k];
			double gap = k == span.first || words[i].joins ? 0 : space_width;
			row.words.push_back({i, row.width + gap, items[k].width});
			row.width += gap + items[k].width;
			if (!row.key.empty() && !words[i].joins)
				row.key += ' ';
			row.key += words[i].bare;
		}
		rows.push_back(std::move(row));
	}
	bidi::place_rows(rows, texts);
	return rows;
}
