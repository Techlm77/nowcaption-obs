// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: right-to-left rows made ready for a Text source (see rtl-rows.h).
#include "outputs/rtl-rows.h"

#include "engine/text.h"
#include "outputs/arabic-shaping.h"
#include "style/bidi.h"

#include <vector>

using nc::u32;

namespace {

std::vector<std::string> split_on(const std::string &s, char sep)
{
	std::vector<std::string> out;
	size_t start = 0;
	for (;;) {
		size_t end = s.find(sep, start);
		out.push_back(s.substr(start, end == std::string::npos ? std::string::npos : end - start));
		if (end == std::string::npos)
			return out;
		start = end + 1;
	}
}

std::vector<std::string> words_of(const std::string &row)
{
	std::vector<std::string> out;
	for (std::string &w : split_on(row, ' '))
		if (!w.empty())
			out.push_back(std::move(w));
	return out;
}

char32_t mirrored(char32_t c)
{
	switch (c) {
	case U'(':
		return U')';
	case U')':
		return U'(';
	case U'[':
		return U']';
	case U']':
		return U'[';
	case U'{':
		return U'}';
	case U'}':
		return U'{';
	case U'<':
		return U'>';
	case U'>':
		return U'<';
	case U'«':
		return U'»';
	case U'»':
		return U'«';
	case U'‹':
		return U'›';
	case U'›':
		return U'‹';
	default:
		return c;
	}
}

// Direction and joining controls, which have done their work once the letters are joined and the row is in the
// order it is seen (a FreeType 2 source would draw them as boxes).
bool is_control(char32_t c)
{
	return c == 0x061C || (c >= 0x200B && c <= 0x200F) || (c >= 0x202A && c <= 0x202E) ||
	       (c >= 0x2066 && c <= 0x2069);
}

bool is_left_to_right(char32_t c)
{
	bidi::Class k = bidi::class_of(c);
	return k == bidi::Class::L || k == bidi::Class::EN || k == bidi::Class::AN;
}

// A word that reads right to left, as it is seen from the left: its letters (each with the marks on it) in the
// opposite order and its brackets mirrored; digits and Latin letters inside it (and a mark between two of them, as
// in ۱۲:۳۰) keep their order, and so does a percent sign beside European digits ("50%", as the caption source draws
// it: Unicode's bidi rule W5).
u32 seen_right_to_left(const u32 &w)
{
	using bidi::Class;
	struct Piece {
		u32 text;
		bool ltr;
	};
	std::vector<Piece> pieces;
	for (size_t i = 0; i < w.size();) {
		size_t j = i + 1;
		while (j < w.size() && (arabic::is_mark(w[j]) || (w[j] >= 0x0300 && w[j] <= 0x036F)))
			j++;
		pieces.push_back({w.substr(i, j - i), is_left_to_right(w[i])});
		i = j;
	}
	auto class_at = [&](size_t i) {
		return bidi::class_of(pieces[i].text[0]);
	};
	for (size_t i = 1; i + 1 < pieces.size(); i++)
		if ((class_at(i) == Class::Other || class_at(i) == Class::ET) && pieces[i - 1].ltr && pieces[i + 1].ltr)
			pieces[i].ltr = true;
	for (size_t i = 0; i < pieces.size();) { // a run of ETs beside a European digit reads with it
		size_t j = i;
		while (j < pieces.size() && class_at(j) == Class::ET)
			j++;
		if (j == i) {
			i++;
			continue;
		}
		bool by_digit = (i > 0 && class_at(i - 1) == Class::EN) ||
				(j < pieces.size() && class_at(j) == Class::EN);
		for (; i < j; i++)
			pieces[i].ltr = pieces[i].ltr || by_digit;
	}
	u32 out;
	for (size_t end = pieces.size(); end > 0;) {
		size_t start = end - 1;
		if (pieces[start].ltr) {
			while (start > 0 && pieces[start - 1].ltr)
				start--;
			for (size_t k = start; k < end; k++)
				out += pieces[k].text;
		} else {
			u32 t = pieces[start].text;
			t[0] = mirrored(t[0]);
			out += t;
		}
		end = start;
	}
	return out;
}

// A row for Text (FreeType 2): letters joined, everything in the order it is seen, left to right. Its words are
// placed as style/bidi places them: a run of left-to-right words, or one right-to-left word, the row's last first.
std::string freetype_row(const std::vector<std::string> &words, const std::vector<bool> &ltr)
{
	u32 out;
	for (size_t end = words.size(); end > 0;) {
		size_t start = end - 1;
		if (ltr[start])
			while (start > 0 && ltr[start - 1])
				start--;
		for (size_t k = start; k < end; k++) {
			u32 shaped = arabic::shape(nc::from_utf8(words[k])), w;
			for (char32_t c : shaped)
				if (!is_control(c))
					w += c;
			if (!out.empty())
				out += U' ';
			out += ltr[k] ? w : seen_right_to_left(w);
		}
		end = start;
	}
	return nc::to_utf8(out);
}

// A row for Text (GDI+): as written, between two right-to-left marks (U+200F, in UTF-8).
std::string gdiplus_row(const std::string &row)
{
	const std::string rlm = "\xE2\x80\x8F";
	return row.empty() ? row : rlm + row + rlm;
}

} // namespace

std::string rows_for_text_source(const std::string &rows, TextSourceKind kind)
{
	if (kind == TextSourceKind::Other)
		return rows;
	std::vector<std::string> lines = split_on(rows, '\n'), all;
	std::vector<std::vector<std::string>> words;
	for (const std::string &line : lines) {
		words.push_back(words_of(line));
		all.insert(all.end(), words.back().begin(), words.back().end());
	}
	if (!bidi::right_to_left(all))
		return rows;
	std::vector<bool> ltr = bidi::left_to_right_words(all);
	std::string out;
	size_t k = 0; // the passage's word at the row's start
	for (size_t r = 0; r < lines.size(); r++) {
		if (r > 0)
			out += '\n';
		if (kind == TextSourceKind::GdiPlus) {
			out += gdiplus_row(lines[r]);
		} else {
			std::vector<bool> row_ltr(ltr.begin() + (long)k, ltr.begin() + (long)(k + words[r].size()));
			out += freetype_row(words[r], row_ltr);
		}
		k += words[r].size();
	}
	return out;
}

bool text_source_cannot_show(const std::string &language, TextSourceKind kind)
{
	return kind == TextSourceKind::FreeType2 && language == "hi";
}
