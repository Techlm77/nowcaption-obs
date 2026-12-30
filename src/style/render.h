// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a caption source's captions drawn into an image with Qt, in its style: the box, the
// shadow, the outline and the text, the newest rows of the passage, gliding up and fading in as they come.
// Qt's font matching gives the same font names as OBS's font picker on every platform. The image is
// premultiplied BGRA (QImage::Format_ARGB32_Premultiplied), ready to become an OBS texture.
#pragma once

#include "style/caption-style.h"
#include "style/layout.h"
#include "style/motion.h"
#include "style/word-tracker.h"

#include <QFont>
#include <QImage>
#include <QPainterPath>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// NowCaption's own font for Hindi: NowCaption Sans Devanagari, the desktop app's (Noto Sans Devanagari cut down to
// Devanagari; SIL Open Font License 1.1, data/fonts/OFL.txt). Debian, openSUSE and other systems install no font with
// Devanagari, and Hindi would show as boxes there. It has no Latin letters or digits: those stay in the chosen font.
inline constexpr const char *DEVANAGARI_FAMILY = "NowCaption Sans Devanagari";
inline constexpr const char *DEVANAGARI_FONT_FILE = "fonts/NowCaptionSansDevanagari.ttf"; // in the plugin's data

// Adds a font file to this program's own fonts (Qt's application fonts): nothing is installed on the system, and
// OBS's own windows can use it too. Needs a QGuiApplication, as OBS has. Returns its family, or "" if not added.
std::string add_own_font(const std::string &path);

// Text as a path, its outlines filled wherever they overlap: variable fonts (Fredoka, Nunito, Inter and others)
// draw a letter from parts that overlap, and joined letters (Persian) overlap their neighbours, which the default
// odd-even fill would leave as holes.
QPainterPath text_path(const QFont &font, const QString &text);

class CaptionRenderer {
public:
	void set_style(const CaptionStyle &style);
	const CaptionStyle &style() const { return style_; }
	// The captions' language ("ja", "zh"...): it picks the fonts for characters the chosen font lacks (Japanese
	// ones for Japanese, see platform.h), for Hindi NowCaption's own Devanagari font (see set_style), and for
	// Vietnamese the room above the first row (top_room). Nothing changes while it stays the same.
	void set_language(const std::string &language);
	const std::string &language() const { return language_; }
	const QFont &font() const { return font_; }
	// A row's height above and below its baseline (for Hindi, as both its fonts need: see set_style).
	double ascent() const { return ascent_; }
	double descent() const { return line_height_ - ascent_; }
	// Room added above the first row, in pixels: for Vietnamese, when the font's capitals with two marks (Ỗ Ẫ Ễ Ở)
	// rise above what a row leaves for them, so the top row keeps its upper marks (MỖI, not MÔI); otherwise 0.
	int top_room() const { return top_room_; }

	// Draw the words as of now into out (opacity: the whole caption's, for fading in and out). version: grows
	// whenever the words change. Returns true while something still moves: draw again next frame.
	bool render(const std::vector<ShownWord> &words, uint64_t version, double now, double opacity, QImage &out);

	int width() const; // the image's size: the box, and room around it for the outline and shadow
	int height() const;

private:
	struct Sprite {
		QImage image;
		QPoint origin; // where the word's start, on its baseline, is in the image (negative)
	};
	const Sprite &sprite(const std::string &word, double width, bool right_to_left);
	void relayout(const std::vector<ShownWord> &words, double now);
	double measure(const std::string &text);
	int margin() const;

	CaptionStyle style_;
	std::string language_;
	QFont font_;
	double ascent_ = 0, line_height_ = 0, pitch_ = 0, space_ = 0;
	int top_room_ = 0;
	std::unordered_map<std::string, double> widths_;
	std::unordered_map<std::string, Sprite> sprites_;
	std::vector<Row> rows_;
	std::vector<std::string> texts_;
	uint64_t laid_version_ = (uint64_t)-1;
	motion::Glide glide_;
};
