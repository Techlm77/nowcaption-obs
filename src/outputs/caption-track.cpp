// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: text made ready for the stream's caption track (see caption-track.h).
#include "outputs/caption-track.h"

#include "engine/text.h"
#include "outputs/caption-track-letters.h"

#include <algorithm>
#include <iterator>

static bool on_track(char32_t c)
{
	if (c >= 0x20 && c < 0x7F)
		return true;
	return std::binary_search(std::begin(CAPTION_TRACK_SET), std::end(CAPTION_TRACK_SET), c);
}

// characters written as one or more the track has (none: left out)
static const char *written_as(char32_t c)
{
	switch (c) {
	case 0xC6: // Æ
		return "AE";
	case 0xE6: // æ
		return "ae";
	case 0x152: // Œ
		return "OE";
	case 0x153: // œ
		return "oe";
	case 0x132: // Ĳ
		return "IJ";
	case 0x133: // ĳ
		return "ij";
	case 0xA0: // no-break spaces
	case 0x2007:
	case 0x202F:
	case 0x2009: // thin spaces
	case 0x200A:
		return " ";
	case 0x2010: // hyphens and the en dash
	case 0x2011:
	case 0x2012:
	case 0x2013:
	case 0x2212: // minus
		return "-";
	case 0x2015: // horizontal bar
		return "\u2014";
	case 0x2026: // …
		return "...";
	case 0x201A: // ‚
	case 0x2039: // ‹
	case 0x203A: // ›
	case 0x2032: // ′
		return "'";
	case 0x201E: // „
		return "\u201C";
	case 0x2033: // ″
		return "\"";
	case 0x20AC: // €
		return "EUR";
	case 0xB7: // ·
		return "\u2022";
	default:
		return nullptr;
	}
}

std::string for_caption_track(const std::string &text, bool base_letters)
{
	const std::u32string s = nc::from_utf8(text);
	auto as_is = [base_letters](char32_t c) {
		return c == '\n' || (base_letters ? c >= 0x20 && c < 0x7F : on_track(c));
	};
	if (std::all_of(s.begin(), s.end(), as_is))
		return text;
	std::u32string out;
	out.reserve(s.size());
	for (char32_t c : s) {
		if (as_is(c)) {
			out.push_back(c);
			continue;
		}
		auto it = std::lower_bound(std::begin(CAPTION_TRACK_LETTERS), std::end(CAPTION_TRACK_LETTERS), c,
					   [](const auto &e, char32_t v) { return e.letter < v; });
		if (it != std::end(CAPTION_TRACK_LETTERS) && it->letter == c)
			out.push_back(base_letters ? it->base : it->sent);
		else if (on_track(c))
			out.push_back(c); // a letter with no base letter of its own (ß, ø), a mark (—, “, ♪)
		else if (const char *w = written_as(c))
			out += nc::from_utf8(w);
	}
	return nc::to_utf8(out);
}
