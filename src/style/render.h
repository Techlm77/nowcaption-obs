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

// Text as a path, its outlines filled wherever they overlap: variable fonts (Fredoka, Nunito, Inter and others)
// draw a letter from parts that overlap, and joined letters (Persian) overlap their neighbours, which the default
// odd-even fill would leave as holes.
QPainterPath text_path(const QFont &font, const QString &text);

class CaptionRenderer {
public:
	void set_style(const CaptionStyle &style);
	const CaptionStyle &style() const { return style_; }
	// The captions' language ("ja", "zh"...): it picks the fonts for characters the chosen font lacks (Japanese
	// ones for Japanese, see platform.h). Nothing changes while it stays the same.
	void set_language(const std::string &language);
	const std::string &language() const { return language_; }
	const QFont &font() const { return font_; }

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
	std::unordered_map<std::string, double> widths_;
	std::unordered_map<std::string, Sprite> sprites_;
	std::vector<Row> rows_;
	std::vector<std::string> texts_;
	uint64_t laid_version_ = (uint64_t)-1;
	motion::Glide glide_;
};
