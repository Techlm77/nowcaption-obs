// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a caption source's captions drawn with Qt (see render.h).
#include "style/render.h"

#include "platform/platform.h"
#include "style/blur.h"

#include <QFontDatabase>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QStringList>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

static QColor qcolour(const Rgba &c, double opacity = 1.0)
{
	return QColor(c.r, c.g, c.b, (int)std::lround(c.a * std::clamp(opacity, 0.0, 1.0)));
}

std::string add_own_font(const std::string &path)
{
	if (!qobject_cast<QGuiApplication *>(QCoreApplication::instance())) // Qt's fonts need one
		return "";
	int id = QFontDatabase::addApplicationFont(QString::fromStdString(path));
	QStringList families = id < 0 ? QStringList() : QFontDatabase::applicationFontFamilies(id);
	return families.isEmpty() ? "" : families.first().toStdString();
}

// NowCaption's own font for a language's script, or "": NowCaption Sans Devanagari for Hindi.
static QString own_family(const std::string &language)
{
	return language == "hi" ? QString::fromLatin1(DEVANAGARI_FAMILY) : QString();
}

// The languages whose letters stack two marks above a capital (Vietnamese Ỗ Ẫ Ễ Ở), and those letters: in many fonts
// they rise above the font's ascent, past the top of the rows (see CaptionRenderer::top_room).
static bool stacks_marks(const std::string &language)
{
	return language == "vi";
}

static QString stacked_capitals()
{
	QString s = QString::fromUtf8("ÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝĂĐĨŨƠƯ");
	for (char32_t c = 0x1EA0; c <= 0x1EF8; c += 2) // Ạ to Ỹ: the capitals
		s += QString::fromUcs4(&c, 1);
	return s;
}

// Whether a font has Devanagari itself (Qt's font database: the scripts it covers).
static bool draws_devanagari(const QString &family)
{
	return QFontDatabase::writingSystems(family).contains(QFontDatabase::Devanagari);
}

QPainterPath text_path(const QFont &font, const QString &text)
{
	QPainterPath path;
	path.addText(0, 0, font, text);
	path.setFillRule(Qt::WindingFill);
	return path;
}

void CaptionRenderer::set_style(const CaptionStyle &style)
{
	style_ = style;
	QString family =
		QString::fromStdString(style.font_family.empty() ? platform::default_font_family() : style.font_family);
	// the chosen font first, then for the characters it lacks a Japanese font (Japanese captions), the system's
	// Devanagari ones (Hindi) or a Simplified Chinese one (see platform.h). Hindi takes NowCaption's own Devanagari
	// font before the chosen one, unless that has Devanagari itself, as the desktop app does (its ui/fonts.py): the
	// systems' Devanagari fonts differ, and many systems have none.
	QStringList families{family};
	const QString own = own_family(language_);
	const bool own_first = !own.isEmpty() && !draws_devanagari(family);
	if (!own.isEmpty())
		families.insert(own_first ? 0 : 1, own);
	for (const std::string &f : platform::fallback_font_families(language_))
		families << QString::fromStdString(f);
	font_ = QFont();
	font_.setFamilies(families);
	if (!style.font_style.empty())
		font_.setStyleName(QString::fromStdString(style.font_style));
	font_.setPixelSize(std::max(4, style.font_size));
	if (style.bold)
		font_.setBold(true);
	if (style.italic)
		font_.setItalic(true);
	QFontMetricsF fm(font_);
	ascent_ = fm.ascent();
	line_height_ = fm.height();
	if (own_first) {
		// rows as tall as both fonts need: NowCaption's, for Hindi's vowel signs above and below, and the chosen one,
		// for Latin words and digits (the desktop app sizes Hindi's rows for "Agकि")
		QFont chosen = font_;
		chosen.setFamilies({family});
		QFontMetricsF cm(chosen);
		const double descent = std::max(fm.descent(), cm.descent());
		ascent_ = std::max(ascent_, cm.ascent());
		line_height_ = ascent_ + descent;
	}
	pitch_ = std::max(1.0, line_height_ * std::max(50, style.line_spacing) / 100.0);
	// room above the first row, only as much as its tallest letters need beyond what the row leaves above its
	// baseline (the rows' band starts there: render), and a pixel for the rounding of where a row goes
	top_room_ = 0;
	if (stacks_marks(language_)) {
		const double above = -text_path(font_, stacked_capitals()).boundingRect().top();
		const double leaves = (pitch_ - line_height_) / 2 + ascent_;
		if (above > leaves)
			top_room_ = (int)std::ceil(above - leaves) + 1;
	}
	space_ = fm.horizontalAdvance(QStringLiteral(" "));
	widths_.clear();
	sprites_.clear();
	laid_version_ = (uint64_t)-1; // lay the rows out again with the new font
	glide_.reset();
}

void CaptionRenderer::set_language(const std::string &language)
{
	if (language == language_)
		return;
	bool fonts_change = platform::fallback_font_families(language) != platform::fallback_font_families(language_) ||
			    own_family(language) != own_family(language_) ||
			    stacks_marks(language) != stacks_marks(language_);
	language_ = language;
	if (fonts_change)
		set_style(style_);
}

int CaptionRenderer::margin() const
{
	int shadow = style_.shadow ? std::max(std::abs(style_.shadow_x), std::abs(style_.shadow_y)) + style_.shadow_blur
				   : 0;
	return std::max(0, style_.outline) + shadow + 2;
}

int CaptionRenderer::width() const
{
	return std::max(16, style_.width) + 2 * margin();
}

int CaptionRenderer::height() const
{
	return (int)std::ceil(std::max(1, style_.rows) * pitch_) + top_room_ + 2 * style_.pad_y + 2 * margin();
}

double CaptionRenderer::measure(const std::string &text)
{
	auto it = widths_.find(text);
	if (it != widths_.end())
		return it->second;
	if (widths_.size() > 20000)
		widths_.clear();
	double w = QFontMetricsF(font_).horizontalAdvance(QString::fromStdString(text));
	widths_[text] = w;
	return w;
}

void CaptionRenderer::relayout(const std::vector<ShownWord> &words, double now)
{
	texts_.resize(words.size());
	for (size_t i = 0; i < words.size(); i++)
		texts_[i] = style_.uppercase ? QString::fromStdString(words[i].text).toUpper().toStdString()
					     : words[i].text;
	double inner = std::max(16, style_.width - 2 * style_.pad_x);
	std::vector<Row> rows =
		layout_rows(words, texts_, inner, space_, [this](const std::string &t) { return measure(t); });
	std::vector<std::string> before, after;
	for (auto &r : rows_)
		before.push_back(r.key);
	for (auto &r : rows)
		after.push_back(r.key);
	int moved = motion::rows_moved(before, after, std::max(1, style_.rows));
	if (!style_.glide || moved < 0 || moved > style_.rows)
		glide_.reset();
	else if (moved > 0)
		glide_.moved(moved, now);
	rows_ = std::move(rows);
}

// A word drawn once in the style, with its outline and blurred shadow, ready to be put on the caption each
// frame: turning text into paths, stroking and blurring them is most of the cost of drawing, and a word
// stays on screen for many frames (fading in, gliding up). Neighbouring words' shadows overlap a little,
// as they would on one layer. right_to_left: a number or marks in a right-to-left passage, drawn after a
// right-to-left mark (U+200F, which has no width) so that its marks go on its left, where it ends ("۱۴۰۲،").
const CaptionRenderer::Sprite &CaptionRenderer::sprite(const std::string &word, double width, bool right_to_left)
{
	const std::string text = right_to_left ? "\xE2\x80\x8F" + word : word; // U+200F in UTF-8
	auto it = sprites_.find(text);
	if (it != sprites_.end())
		return it->second;
	if (sprites_.size() > 400) // the words on screen are far fewer
		sprites_.clear();
	QPainterPath fill = text_path(font_, QString::fromStdString(text)), outline;
	if (style_.underline) {
		QFontMetricsF fm(font_);
		fill.addRect(0, fm.underlinePos(), width, std::max(1.0, fm.lineWidth()));
	}
	if (style_.outline > 0) {
		QPainterPathStroker stroker;
		stroker.setWidth(2.0 * style_.outline);
		stroker.setJoinStyle(Qt::RoundJoin);
		stroker.setCapStyle(Qt::RoundCap);
		outline = stroker.createStroke(fill);
	}
	QRectF area = fill.boundingRect() | outline.boundingRect();
	if (style_.shadow) {
		int grow = style_.shadow_blur + 1;
		area |= area.translated(style_.shadow_x, style_.shadow_y).adjusted(-grow, -grow, grow, grow);
	}
	QRect r = area.adjusted(-2, -2, 2, 2).toAlignedRect();
	Sprite sp;
	sp.origin = r.topLeft();
	sp.image = QImage(std::max(1, r.width()), std::max(1, r.height()), QImage::Format_ARGB32_Premultiplied);
	sp.image.fill(Qt::transparent);
	if (style_.shadow && style_.shadow_colour.a) {
		QImage layer(sp.image.size(), QImage::Format_ARGB32_Premultiplied);
		layer.fill(Qt::transparent);
		QPainter s(&layer);
		s.setRenderHint(QPainter::Antialiasing);
		s.translate(style_.shadow_x - r.x(), style_.shadow_y - r.y());
		if (style_.outline > 0)
			s.fillPath(outline, qcolour(style_.shadow_colour));
		s.fillPath(fill, qcolour(style_.shadow_colour));
		s.end();
		box_blur(layer, style_.shadow_blur);
		sp.image = layer;
	}
	QPainter p(&sp.image);
	p.setRenderHint(QPainter::Antialiasing);
	p.translate(-r.x(), -r.y());
	if (style_.outline > 0 && style_.outline_colour.a)
		p.fillPath(outline, qcolour(style_.outline_colour));
	p.fillPath(fill, qcolour(style_.text));
	p.end();
	return sprites_.emplace(text, std::move(sp)).first->second;
}

bool CaptionRenderer::render(const std::vector<ShownWord> &words, uint64_t version, double now, double opacity,
			     QImage &out)
{
	if (version != laid_version_) {
		relayout(words, now);
		laid_version_ = version;
	}
	int W = width(), H = height(), m = margin(), shown = std::max(1, style_.rows);
	if (out.width() != W || out.height() != H || out.format() != QImage::Format_ARGB32_Premultiplied)
		out = QImage(W, H, QImage::Format_ARGB32_Premultiplied);
	out.fill(Qt::transparent);
	if (rows_.empty() || opacity <= 0)
		return false;

	// the rows on screen: the newest, and while gliding the ones on their way out above them
	double glide = glide_.remaining(now);
	int extra = std::min((int)std::ceil(glide), std::max(0, (int)rows_.size() - shown));
	size_t first = rows_.size() > (size_t)(shown + extra) ? rows_.size() - (size_t)(shown + extra) : 0;
	double offset = (extra - std::min(glide, (double)extra)) * pitch_;
	double widest = 0;
	for (size_t r = first; r < rows_.size(); r++)
		widest = std::max(widest, rows_[r].width);

	QPainter p(&out);
	p.setRenderHint(QPainter::Antialiasing);
	double box_w = style_.box_fits_text ? std::min<double>(style_.width, widest + 2 * style_.pad_x) : style_.width;
	double box_x = m + (style_.align == Align::Left    ? 0
			    : style_.align == Align::Right ? style_.width - box_w
							   : (style_.width - box_w) / 2);
	// a box that fits the text is only as tall as the rows in use, at the bottom, growing upwards
	double drop = style_.box_fits_text ? (shown - std::min<int>(shown, (int)rows_.size())) * pitch_ : 0;
	if (style_.box && style_.box_colour.a) {
		QPainterPath rounded;
		rounded.addRoundedRect(QRectF(box_x, m + drop, box_w, H - 2 * m - drop), style_.radius, style_.radius);
		p.fillPath(rounded, qcolour(style_.box_colour, opacity));
	}
	// only the rows' band shows: rows gliding out above it are cut off at its edge. Below the last row it reaches
	// as far as that row's letters go, also when rows are closer together than the font's line height (a row of
	// "jpqy" or Vietnamese ợ, whose tone mark is under it, keeps its lowest part).
	int below = style_.shadow ? std::max(0, style_.shadow_y) + style_.shadow_blur : 0;
	below += (int)std::ceil(std::max(0.0, (line_height_ - pitch_) / 2));
	p.setClipRect(QRectF(0, m + drop + style_.pad_y - style_.outline, W,
			     top_room_ + shown * pitch_ + 2 * style_.outline + below));
	bool moving = glide > 0;
	double word_s = style_.effect == WordEffect::Fade ? motion::WORD_S * style_.effect_speed : 0;
	double inner = style_.width - 2 * style_.pad_x;
	for (size_t r = first; r < rows_.size(); r++) {
		const Row &row = rows_[r];
		double x0 = m + style_.pad_x +
			    (style_.align == Align::Left    ? 0
			     : style_.align == Align::Right ? inner - row.width
							    : (inner - row.width) / 2);
		double y = m + drop + style_.pad_y + top_room_ + (double)(r - first) * pitch_ - offset +
			   (pitch_ - line_height_) / 2 + ascent_;
		for (const RowWord &w : row.words) {
			double a = motion::word_alpha(words[w.index].appeared, now, word_s);
			moving = moving || a < 1;
			const Sprite &sp = sprite(texts_[w.index], w.width, w.right_to_left);
			p.setOpacity(a * opacity);
			p.drawImage(QPointF(std::round(x0 + w.x) + sp.origin.x(), std::round(y) + sp.origin.y()),
				    sp.image);
		}
	}
	return moving;
}
