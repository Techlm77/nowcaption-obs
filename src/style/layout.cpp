// NowCaption for OBS: the visible words wrapped into rows (see layout.h).
#include "style/layout.h"

#include "style/bidi.h"

std::vector<Row> layout_rows(const std::vector<ShownWord> &words, const std::vector<std::string> &texts,
			     double max_width, double space_width,
			     const std::function<double(const std::string &)> &measure)
{
	std::vector<Row> rows;
	Row row;
	for (size_t i = 0; i < words.size(); i++) {
		if (words[i].hidden)
			continue;
		double w = measure(texts[i]);
		double gap = row.words.empty() || words[i].joins ? 0 : space_width;
		if (!row.words.empty() && row.width + gap + w > max_width) {
			rows.push_back(std::move(row));
			row = Row();
			gap = 0;
		}
		row.words.push_back({i, row.width + gap, w});
		row.width += gap + w;
		if (!row.key.empty() && !words[i].joins)
			row.key += ' ';
		row.key += words[i].bare;
	}
	if (!row.words.empty())
		rows.push_back(std::move(row));
	bidi::place_rows(rows, texts);
	return rows;
}
