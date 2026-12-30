// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of style/render: captions drawn in a few styles (with Qt's offscreen platform), checked by their
// pixels, and saved as PNG files to look at: test-render OUT_DIR.
#include "check.h"
#include "style/render.h"

#include "engine/words.h"
#include "platform/platform.h"

#include <QDir>
#include <QFontDatabase>
#include <QGlyphRun>
#include <QPainter>
#include <QPainterPath>
#include <QGuiApplication>
#include <QRawFont>
#include <QTextLayout>

#include <algorithm>
#include <chrono>
#include <set>

static int count_pixels(const QImage &img, std::function<bool(QRgb)> want)
{
	int n = 0;
	for (int y = 0; y < img.height(); y++)
		for (int x = 0; x < img.width(); x++)
			n += want(img.pixel(x, y));
	return n;
}

static std::vector<ShownWord> words(const char *text, double appeared = 0)
{
	WordTracker t;
	t.update(text, appeared);
	return t.words();
}

// text as Qt lays it out on one line in a font, in runs of glyphs from one font each
static QList<QGlyphRun> glyph_runs(const QFont &font, const QString &text)
{
	QTextLayout layout(text, font);
	layout.beginLayout();
	layout.createLine();
	layout.endLayout();
	return layout.glyphRuns();
}

// a box: glyph 0 of a font without the character, or a glyph of Qt's box engine, where no font has it at all
static int boxes_in(const QGlyphRun &run)
{
	const bool no_font = !run.rawFont().isValid() || run.rawFont().familyName().isEmpty();
	int n = 0;
	for (quint32 g : run.glyphIndexes())
		n += no_font || g == 0;
	return n;
}

int main(int argc, char **argv)
{
	QGuiApplication app(argc, argv);
	QString out = argc > 1 ? argv[1] : "render-samples";
	QDir().mkpath(out);
	const char *sample = "Captions appear here as people talk, with NowCaption for OBS.";
	CaptionRenderer r;
	QImage img;

	CaptionStyle def; // white text on a dark box
	r.set_style(def);
	r.render(words(sample), 1, 10.0, 1.0, img);
	CHECK(img.width() == r.width() && img.height() == r.height());
	QRgb corner_in = img.pixel(r.width() / 2, 8); // inside the box, above the text
	CHECK(qAlpha(corner_in) > 150 && qRed(corner_in) < 10);
	CHECK(count_pixels(img, [](QRgb p) { return qRed(p) > 240 && qGreen(p) > 240 && qAlpha(p) > 240; }) > 500);
	CHECK(qAlpha(img.pixel(0, 0)) == 0); // outside the rounded corner
	img.save(out + "/default.png");

	CaptionStyle bold = def; // yellow, outline and shadow, no box
	bold.box = false;
	bold.text = Rgba{255, 255, 0, 255};
	bold.outline = 4;
	bold.shadow = true;
	bold.shadow_blur = 8;
	r.set_style(bold);
	r.render(words(sample), 1, 10.0, 1.0, img);
	CHECK(count_pixels(img, [](QRgb p) { return qRed(p) > 240 && qGreen(p) > 240 && qBlue(p) < 30; }) > 500);
	CHECK(count_pixels(img, [](QRgb p) { return qAlpha(p) > 200 && qRed(p) < 20 && qGreen(p) < 20; }) > 500);
	CHECK(qAlpha(img.pixel(r.width() / 2, 3)) < 40); // no box
	img.save(out + "/outline-shadow-yellow.png");

	CaptionStyle fit = def; // a box that fits the text, left, upper case, three rows
	fit.box_fits_text = true;
	fit.align = Align::Left;
	fit.uppercase = true;
	fit.rows = 3;
	fit.radius = 30;
	fit.box_colour = Rgba{122, 26, 156, 230};
	r.set_style(fit);
	r.render(words("short line"), 1, 10.0, 1.0, img);
	CHECK(qAlpha(img.pixel(r.width() - 10, r.height() / 2)) == 0); // the box ends after the text
	CHECK(qAlpha(img.pixel(20, 8)) == 0 && qAlpha(img.pixel(40, r.height() - 30)) > 200); // one row: at the bottom
	img.save(out + "/fit-left-upper.png");

	r.set_style(def); // Chinese, and a word still fading in
	r.render(words("我们一起看直播，今天天气很好。"), 2, 10.0, 1.0, img);
	img.save(out + "/chinese.png");
	CHECK(count_pixels(img, [](QRgb p) { return qRed(p) > 240 && qAlpha(p) > 240; }) > 200);
	// Chinese in a font without it comes from one Simplified Chinese font, the same as choosing that font: not a
	// different fallback font for each character (Windows 11 mixed Japanese and Chinese ones)
	CHECK(r.font().families().size() > 1 &&
	      r.font().families()[1].toStdString() == platform::chinese_font_families()[0]);
	std::string sc = platform::chinese_font_families()[0];
	if (QFontDatabase::hasFamily(QString::fromStdString(sc))) {
		QString zh = QString::fromUtf8("边缘组织选举保护了多数席位");
		QFont direct(QString::fromStdString(sc));
		direct.setPixelSize(r.font().pixelSize());
		QPainterPath fallback, chosen;
		fallback.addText(0, 0, r.font(), zh);
		chosen.addText(0, 0, direct, zh);
		CHECK(fallback == chosen); // every character's outline is the Simplified Chinese font's
	} else {
		printf("(no %s here: the Chinese fallback font is not compared)\n", sc.c_str());
	}
	// Japanese: a Japanese font for what the chosen font lacks, so the kanji Chinese shares take their Japanese
	// shapes; then the Simplified Chinese fonts, as for every other language
	r.set_language("ja");
	QStringList families = r.font().families();
	CHECK(families.size() > 2 && families[1].toStdString() == platform::japanese_font_families()[0]);
	CHECK(families.back().toStdString() == platform::chinese_font_families().back());
	// as the filter gives a passage: a word for each character
	std::string passage =
		nc::to_utf8(nc::spaced(nc::from_utf8("今日は、いい天気ですね。人々がコーヒーを飲みに行きます！")));
	r.render(words(passage.c_str()), 4, 10.0, 1.0, img);
	img.save(out + "/japanese.png");
	CHECK(count_pixels(img, [](QRgb p) { return qRed(p) > 240 && qAlpha(p) > 240; }) > 200);
	std::string jp = platform::japanese_font_families()[0];
	if (QFontDatabase::hasFamily(QString::fromStdString(jp))) {
		QString ja = QString::fromUtf8("直角の骨を今日は化けるコーヒー、人々");
		QFont direct(QString::fromStdString(jp)), chinese(QString::fromStdString(sc));
		direct.setPixelSize(r.font().pixelSize());
		chinese.setPixelSize(r.font().pixelSize());
		QPainterPath fallback, chosen, zh_shapes;
		fallback.addText(0, 0, r.font(), ja);
		chosen.addText(0, 0, direct, ja);
		zh_shapes.addText(0, 0, chinese, ja);
		CHECK(fallback == chosen); // every character's outline is the Japanese font's
		// and not the Chinese font's: 直, 角, 骨, 今 and 化 are drawn differently there
		if (QFontDatabase::hasFamily(QString::fromStdString(sc)))
			CHECK(fallback != zh_shapes);
	} else {
		printf("(no %s here: the Japanese fallback font is not compared)\n", jp.c_str());
	}
	r.set_language("zh"); // back: the Simplified Chinese fonts first
	CHECK(r.font().families()[1].toStdString() == platform::chinese_font_families()[0]);
	r.set_language("en");
	CHECK(r.font().families()[1].toStdString() == platform::chinese_font_families()[0]);
	CHECK(platform::fallback_font_families("es") == platform::chinese_font_families());
	CHECK(platform::fallback_font_families("ja").size() ==
	      platform::japanese_font_families().size() + platform::chinese_font_families().size());

	// Hindi (Devanagari): NowCaption's own font, added as the plugin adds it when it loads (from its data folder,
	// for this program only), comes first for Hindi: Debian, openSUSE and other systems have no Devanagari font
	{
		const std::string file = std::string("data/") + DEVANAGARI_FONT_FILE;
		CHECK_EQ(add_own_font(file), DEVANAGARI_FAMILY);
		const QString own = QString::fromLatin1(DEVANAGARI_FAMILY);
		printf("%s: styles %s\n", DEVANAGARI_FAMILY,
		       QFontDatabase::styles(own).join(", ").toUtf8().constData());
		r.set_style(def);
		r.set_language("hi");
		QStringList fams = r.font().families();
		printf("Hindi's fonts: %s\n", fams.join(", ").toUtf8().constData());
		CHECK(fams.size() > 2 && fams[0] == own && fams[1].toStdString() == platform::default_font_family());
		CHECK(fams[2].toStdString() == platform::devanagari_font_families()[0]);
		CHECK(fams.back().toStdString() == platform::chinese_font_families().back());
		CHECK(platform::fallback_font_families("hi").size() ==
		      platform::devanagari_font_families().size() + platform::chinese_font_families().size());

		// a real sentence ("Please forgive me: Mr Sharma will not come to school today."), with conjuncts (क्ष, श्र, द्य),
		// a reph (र्म), vowel signs before, above and below their letters (ि, ी, ृ, ँ, ं) and the danda
		const QString hindi = QString::fromUtf8("कृपया क्षमा कीजिए, श्री शर्मा जी आज विद्यालय नहीं आएँगे।");
		QRawFont bundled(QString::fromStdString(file), 40);
		CHECK(bundled.isValid() && bundled.familyName() == own);
		int lacking = 0;
		for (char32_t c : hindi.toStdU32String())
			lacking += nc::is_devanagari(c) && !bundled.supportsCharacter(c);
		CHECK(lacking == 0); // every Devanagari character of it is in the bundled font itself

		// as Qt lays the sentence out in the caption source's font: every glyph found (no box), the Devanagari ones
		// from NowCaption's font, the comma from the chosen font
		int boxes = 0, own_glyphs = 0, other_glyphs = 0;
		for (const QGlyphRun &run : glyph_runs(r.font(), hindi)) {
			boxes += boxes_in(run);
			(run.rawFont().familyName() == own ? own_glyphs : other_glyphs) +=
				(int)run.glyphIndexes().size();
			printf("  run: %s, %d glyphs\n", run.rawFont().familyName().toUtf8().constData(),
			       (int)run.glyphIndexes().size());
		}
		printf("Hindi: %d glyphs, %d of them boxes\n", own_glyphs + other_glyphs, boxes);
		CHECK(boxes == 0 && own_glyphs > 30 && other_glyphs == 1);

		// shaped, not drawn a character at a time: क्ष (three characters) is one glyph, श्री (four) fewer than four, and the
		// vowel sign ि of कि is drawn before क, to its left, though it is written after it
		auto glyphs = [&](const char *text) {
			int n = 0;
			for (const QGlyphRun &run : glyph_runs(r.font(), QString::fromUtf8(text)))
				n += (int)run.glyphIndexes().size();
			return n;
		};
		printf("glyphs: क्ष %d, श्री %d, कि %d\n", glyphs("क्ष"), glyphs("श्री"), glyphs("कि"));
		CHECK(glyphs("क्ष") == 1 && glyphs("श्री") < 4);
		QList<QGlyphRun> ki = glyph_runs(r.font(), QString::fromUtf8("कि"));
		const quint32 ka = bundled.glyphIndexesForString(QString::fromUtf8("क")).value(0);
		CHECK(ki.size() == 1 && ki[0].glyphIndexes().size() == 2 && ka != 0);
		if (ki.size() == 1 && ki[0].glyphIndexes().size() == 2) {
			const auto &g = ki[0].glyphIndexes();
			const auto &at = ki[0].positions();
			int left = at[0].x() < at[1].x() ? 0 : 1;
			CHECK(g[left] != ka && g[1 - left] == ka); // the vowel sign on the left
		}

		// drawn in the caption source: rows tall enough for the vowel signs above and below (none cut off)
		r.render(words(hindi.toUtf8().constData()), 30, 10.0, 1.0, img);
		img.save(out + "/hindi.png");
		CHECK(count_pixels(img, [](QRgb p) { return qRed(p) > 240 && qAlpha(p) > 240; }) > 500);
		double above = 0, below = 0;
		for (const QString &w : hindi.split(' ')) {
			QRectF ink = text_path(r.font(), w).boundingRect();
			above = std::max(above, -ink.top());
			below = std::max(below, ink.bottom());
		}
		printf("Hindi: ink %.1f above and %.1f below the baseline; rows %.1f and %.1f\n", above, below,
		       r.ascent(), r.descent());
		CHECK(above <= r.ascent() && below <= r.descent());

		// in bold, with an outline and shadow: still every glyph found
		CaptionStyle hb = bold;
		hb.bold = true;
		r.set_style(hb);
		boxes = 0;
		for (const QGlyphRun &run : glyph_runs(r.font(), hindi))
			boxes += boxes_in(run);
		CHECK(boxes == 0 && r.font().families()[0] == own);
		r.render(words(hindi.toUtf8().constData()), 31, 10.0, 1.0, img);
		img.save(out + "/hindi-outline-shadow.png");

		// a chosen font that has Devanagari itself stays first, as in the desktop app; NowCaption's comes next
		const std::string sys = platform::devanagari_font_families()[0];
		if (QFontDatabase::hasFamily(QString::fromStdString(sys))) {
			CaptionStyle chosen = def;
			chosen.font_family = sys;
			r.set_style(chosen);
			CHECK(r.font().families()[0].toStdString() == sys && r.font().families()[1] == own);
		} else {
			printf("(no %s here: a chosen Devanagari font is not tried)\n", sys.c_str());
		}
		r.set_language("en"); // every other language: no Devanagari font in its list, as before
		r.set_style(def);
		CHECK(!r.font().families().contains(own) &&
		      r.font().families()[1].toStdString() == platform::chinese_font_families()[0]);
	}

	// Vietnamese: every letter, with its stacked marks (all of Ạ to ỹ, and đ, ơ, ư, ă...), and none is a box; when the
	// font Qt draws the first of them from has them all, every one comes from it (no letter of a word from another
	// font). On Linux the default "Sans Serif" is no family of its own, so Qt draws from the next in the list.
	{
		QString letters;
		for (char32_t c = 0x1EA0; c <= 0x1EF9; c++)
			letters += QString::fromUcs4(&c, 1);
		letters += QString::fromUtf8("ÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝàáâãèéêìíòóôõùúýĂăĐđĨĩŨũƠơƯư");
		CHECK(letters.toStdU32String().size() == 134);
		r.set_language("vi");
		r.set_style(def);
		int boxes = 0;
		std::set<QString> fonts;
		QRawFont first;
		for (const QGlyphRun &run : glyph_runs(r.font(), letters)) {
			boxes += boxes_in(run);
			fonts.insert(run.rawFont().familyName());
			if (!first.isValid())
				first = run.rawFont();
		}
		int lacking = 0;
		for (char32_t c : letters.toStdU32String())
			lacking += !first.supportsCharacter(c);
		printf("Vietnamese: the 134 letters drawn from %d font(s), %d boxes; %s, the first, lacks %d of them\n",
		       (int)fonts.size(), boxes, first.familyName().toUtf8().constData(), lacking);
		CHECK(boxes == 0);
		if (lacking == 0)
			CHECK(fonts.size() == 1);
		const char *sentence = "Chủ nhật này, Người Việt ở Đà Nẵng xem trực tiếp: những trường học mới.";
		r.render(words(sentence), 40, 10.0, 1.0, img);
		img.save(out + "/vietnamese.png");
		CHECK(count_pixels(img, [](QRgb p) { return qRed(p) > 240 && qAlpha(p) > 240; }) > 500);
		CaptionStyle vb = bold; // bold, outlined, in capitals: Ư and Ơ among them
		vb.bold = true;
		vb.uppercase = true;
		r.set_style(vb);
		boxes = 0;
		for (const QGlyphRun &run : glyph_runs(r.font(), letters.toUpper()))
			boxes += boxes_in(run);
		CHECK(boxes == 0);
		r.render(words(sentence), 41, 10.0, 1.0, img);
		img.save(out + "/vietnamese-bold-capitals.png");
		r.set_language("en");
		r.set_style(def);
		CHECK(r.font().families()[1].toStdString() == platform::chinese_font_families()[0]);
	}

	// Vietnamese capitals with two marks (Ỗ Ẫ Ễ: a circumflex with a tilde above it) on the TOP row keep their upper
	// mark: MỖI must not show as MÔI. The line is drawn as the top row, under it a plain line, and the same pixels of
	// text must show as when it is drawn as the lower row with the rows far apart (nothing near it), less the plain
	// line's. In several styles (the default, bold with an outline and shadow, rows closer together, capitals, large
	// text, one row) and in each of the fonts this computer has of a few common ones, also in bold capitals.
	{
		const std::string vi_line = "MỖI NGƯỜI Ỗ Ẫ Ễ Ổ Ể Ẩ", plain = "xin chao cac ban";
		CaptionStyle tight = def, big = def, one = def, caps = def, vb = bold;
		tight.line_spacing = 80;
		caps.uppercase = true;
		big.font_size = 96;
		one.rows = 1;
		vb.bold = true;
		struct Case {
			const char *name;
			CaptionStyle style;
		};
		auto text_pixels = [](const QImage &im) {
			return count_pixels(im,
					    [](QRgb p) { return qRed(p) > 200 && qGreen(p) > 200 && qAlpha(p) > 200; });
		};
		std::vector<Case> cases{{"default", def},   {"bold-outline-shadow", vb},
					{"rows-80", tight}, {"capitals", caps},
					{"large", big},     {"one-row", one}};
		for (const char *family : {"Noto Sans", "DejaVu Sans", "Liberation Sans", "Adwaita Sans", "FreeSans",
					   "Cantarell", "Ubuntu", "Arial", "Segoe UI", "Helvetica Neue"}) {
			if (!QFontDatabase::hasFamily(QString::fromLatin1(family)))
				continue; // the fonts this computer has
			CaptionStyle f = def;
			f.font_family = family;
			cases.push_back({family, f});
			f.uppercase = true;
			f.bold = true;
			f.line_spacing = 90;
			cases.push_back({family, f}); // in bold capitals, rows a little closer
		}
		uint64_t version = 1000;
		int needed = 0;
		for (const Case &c : cases) {
			CaptionStyle s = c.style;
			r.set_language("vi");
			r.set_style(s);
			QFontMetricsF fm(r.font()); // as wide as the longer line, so each line is a row of its own
			double wide = std::max(fm.horizontalAdvance(QString::fromStdString(vi_line)),
					       fm.horizontalAdvance(QString::fromStdString(plain)));
			s.width = (int)std::ceil(wide) + 2 * s.pad_x + 4;
			r.set_style(s);
			QImage top_img, lower_img, plain_img;
			r.render(words((s.rows >= 2 ? vi_line + " " + plain : vi_line).c_str()), ++version, 10.0, 1.0,
				 top_img);
			const int room = r.top_room();
			int top = text_pixels(top_img);
			CaptionStyle apart = s; // the reference: the line as the lower of two rows, far apart
			apart.rows = 2;
			apart.line_spacing = 200;
			r.set_style(apart);
			r.render(words((plain + " " + vi_line).c_str()), ++version, 10.0, 1.0, lower_img);
			r.render(words(plain.c_str()), ++version, 10.0, 1.0, plain_img);
			int lower = text_pixels(lower_img) - text_pixels(plain_img);
			if (s.rows >= 2) // the plain line under it, as in the reference
				top = text_pixels(top_img) - text_pixels(plain_img);
			printf("Vietnamese on the top row (%s%s): %d text pixels, %d as a lower row; room above the rows %d px\n",
			       c.name, c.style.bold && !c.style.outline ? ", bold capitals" : "", top, lower, room);
			CHECK(top > 500 && std::abs(top - lower) <= 2);
			needed += room > 0;
			top_img.save(out + "/vietnamese-top-row-" + QString::fromLatin1(c.name).replace(' ', '-') +
				     (c.style.bold && !c.style.outline ? "-bold" : "") + ".png");
		}
		CHECK(needed > 0); // some of them need the room (rows at 80% do in any font)
		// and the lowest row keeps what is under it when rows are closer together: descenders, and the tone mark
		// under a letter (Ợ, Ậ, ặ, ạ), against the same rows far apart (closer than about 70%, the rows' letters touch
		// one another, and the pixels counted differ for that reason)
		const std::string under = "gặp ạy jpqy Ậ Ợ";
		for (int spacing : {100, 80}) {
			CaptionStyle s = def;
			s.line_spacing = spacing;
			r.set_style(s);
			QFontMetricsF fm(r.font());
			s.width = (int)std::ceil(std::max(fm.horizontalAdvance(QString::fromStdString(under)),
							  fm.horizontalAdvance(QString::fromStdString(plain)))) +
				  2 * s.pad_x + 4;
			r.set_style(s);
			QImage close_img, apart_img;
			r.render(words((plain + " " + under).c_str()), ++version, 10.0, 1.0, close_img);
			CaptionStyle apart = s;
			apart.line_spacing = 200;
			r.set_style(apart);
			r.render(words((plain + " " + under).c_str()), ++version, 10.0, 1.0, apart_img);
			int close = text_pixels(close_img), far = text_pixels(apart_img);
			printf("Vietnamese on the bottom row, rows at %d%%: %d text pixels, %d with the rows far apart\n",
			       spacing, close, far);
			CHECK(close > 500 && std::abs(close - far) <= 2);
			close_img.save(out + "/vietnamese-bottom-row-" + QString::number(spacing) + ".png");
		}
		// another language takes no room above the rows: the image keeps its size
		for (const Case &c : cases) {
			r.set_language("en");
			r.set_style(c.style);
			CHECK(r.top_room() == 0);
		}
		r.set_style(def);
	}

	bool moving = r.render(words("fading in", 10.0), 3, 10.06, 1.0, img);
	CHECK(moving); // still fading
	CHECK(!r.render(words("fading in", 10.0), 3, 11.0, 1.0, img));
	img.save(out + "/faded.png");

	// Persian, written right to left: each row placed from the right. With the captions right-aligned, a row's first
	// word is where it would be alone, and the next word is to its left.
	CaptionStyle right = def;
	right.align = Align::Right;
	right.box = false;
	r.set_style(right);
	QImage alone, both;
	r.render(words("سلام"), 10, 10.0, 1.0, alone);
	r.render(words("سلام دنیا"), 11, 10.0, 1.0, both);
	int first = alone.width(), last = 0;
	for (int y = 0; y < alone.height(); y++)
		for (int x = 0; x < alone.width(); x++)
			if (qAlpha(alone.pixel(x, y)) > 0) {
				first = std::min(first, x);
				last = std::max(last, x);
			}
	CHECK(last - first > 20 && last > alone.width() * 3 / 4); // at the right
	bool same = true;
	for (int y = 0; y < alone.height(); y++)
		for (int x = first; x < alone.width(); x++)
			same = same && alone.pixel(x, y) == both.pixel(x, y);
	CHECK(same);
	CHECK(count_pixels(both.copy(0, 0, first - 2, both.height()), [](QRgb p) { return qAlpha(p) > 200; }) > 100);
	// the same in English: the first word at the left end
	r.render(words("Hello"), 12, 10.0, 1.0, alone);
	r.render(words("Hello there"), 13, 10.0, 1.0, both);
	CHECK(alone != both && count_pixels(alone, [](QRgb p) { return qAlpha(p) > 200; }) > 100);
	bool moved = false;
	for (int y = 0; y < alone.height() && !moved; y++)
		for (int x = alone.width() * 3 / 4; x < alone.width() && !moved; x++)
			moved = alone.pixel(x, y) != both.pixel(x, y);
	CHECK(moved); // "Hello" moved to the left to make room for "there" after it

	// Persian samples to look at: three rows; Latin words and numbers in it, new words fading in, a box that fits;
	// each alignment
	const char *fa =
		"همزمان اسرائیل نیز در فضای مجازی عملیات روانی علیه ارتش سودان انجام می دهد. در حالی که نهادهای "
		"بین المللی برای ثبت جنایات و حمایت از غیر نظامیان فعال شدند؟ سال ۱۴۰۳ تمام شد.";
	const char *mixed = "من هر روز با Linux و Windows 11 کار می کنم و سال ۱۴۰۳ را دوست دارم، شما چطور؟";
	CaptionStyle three = def;
	three.rows = 3;
	r.set_style(three);
	r.render(words(fa), 20, 10.0, 1.0, img);
	img.save(out + "/persian-three-rows.png");
	CaptionStyle fade = def;
	fade.box_fits_text = true;
	r.set_style(fade);
	WordTracker t;
	t.update("من هر روز با Linux و Windows 11 کار می کنم و سال", 9.0);
	t.update(mixed, 10.0); // the last words still fading in
	CHECK(r.render(t.words(), 21, 10.05, 1.0, img));
	img.save(out + "/persian-mixed-fading.png");
	r.render(t.words(), 21, 11.0, 1.0, img);
	img.save(out + "/persian-mixed.png");
	for (Align a : {Align::Left, Align::Right}) {
		CaptionStyle s = fade;
		s.align = a;
		r.set_style(s);
		r.render(words(mixed), 22, 10.0, 1.0, img);
		img.save(out + (a == Align::Left ? "/persian-left.png" : "/persian-right.png"));
	}
	r.set_style(bold);
	r.render(words(mixed), 23, 10.0, 1.0, img);
	img.save(out + "/persian-outline-shadow.png");
	// a number in a right-to-left passage is drawn after a right-to-left mark: its comma goes to its left, but its
	// percent sign stays on its right, where a Text (FreeType 2) source gets it too (outputs/rtl-rows)
	const QString rlm(QChar(0x200F));
	CHECK(text_path(r.font(), rlm + QString::fromUtf8("50،")) != text_path(r.font(), QString::fromUtf8("50،")));
	for (const char *n : {"50%", "۵۰٪"}) {
		const QString number = QString::fromUtf8(n);
		CHECK(text_path(r.font(), rlm + number) == text_path(r.font(), number));
	}

	// Arabic, in the system's fonts as Persian (NowCaption brings no Arabic font): every glyph found, the letters
	// joined (a letter inside a word takes another glyph than alone) and each word laid out from the right
	{
		r.set_style(def);
		r.set_language("ar");
		CHECK(platform::fallback_font_families("ar") == platform::chinese_font_families());
		const char *arabic = "مرحبا بكم جميعا في NowCaption، شاهدنا 1,500 مقطع على YouTube وارتفعت المشاهدات "
				     "بنسبة 50% اليوم. أليس هذا رائعا؟";
		int boxes = 0, glyphs = 0;
		for (const QGlyphRun &run : glyph_runs(r.font(), QString::fromUtf8(arabic))) {
			boxes += boxes_in(run);
			glyphs += (int)run.glyphIndexes().size();
			printf("  run: %s, %d glyphs\n", run.rawFont().familyName().toUtf8().constData(),
			       (int)run.glyphIndexes().size());
		}
		printf("Arabic: %d glyphs, %d of them boxes\n", glyphs, boxes);
		CHECK(boxes == 0 && glyphs > 60);
		auto glyph_set = [&](const char *text) {
			std::set<quint32> out;
			for (const QGlyphRun &run : glyph_runs(r.font(), QString::fromUtf8(text)))
				for (quint32 g : run.glyphIndexes())
					out.insert(g);
			return out;
		};
		// ب ك م alone, and joined in بكم: none of the joined word's glyphs is a letter's glyph alone
		const std::set<quint32> alone = glyph_set("ب ك م"), joined = glyph_set("بكم");
		CHECK(joined.size() == 3);
		for (quint32 g : joined)
			CHECK(!alone.count(g));
		CHECK(glyph_set("لا").size() == 1); // lam and alef as one glyph
		// a word's first letter at its right: where the text starts is right of where it ends
		QTextLayout word(QString::fromUtf8("مرحبا"), r.font());
		word.beginLayout();
		QTextLine line = word.createLine();
		word.endLayout();
		CHECK(line.cursorToX(0) > line.cursorToX(5));

		// to look at: in the default style, right-aligned in three rows, with an outline and shadow; and a passage with
		// as many Latin letters as Arabic ones, which style/bidi lays out left to right
		r.render(words(arabic), 40, 10.0, 1.0, img);
		img.save(out + "/arabic.png");
		CHECK(count_pixels(img, [](QRgb p) { return qRed(p) > 240 && qAlpha(p) > 240; }) > 500);
		CaptionStyle s = three;
		s.align = Align::Right;
		r.set_style(s);
		r.render(words(arabic), 41, 10.0, 1.0, img);
		img.save(out + "/arabic-three-rows-right.png");
		r.set_style(bold);
		r.render(words("مرحبا بكم جميعا في NowCaption"), 42, 10.0, 1.0, img);
		img.save(out + "/arabic-outline-shadow.png");
		r.set_style(def);
		r.render(words("مرحبا بكم في NowCaption"), 43, 10.0, 1.0, img);
		img.save(out + "/arabic-as-many-latin-letters.png");
		r.set_language("en");
	}

	// overlapping outlines are filled, not left as holes: glyphs pushed into each other stand in for a variable
	// font's overlapping parts (and Persian letters joining their neighbours)
	{
		QFont f = r.font();
		f.setPixelSize(80);
		f.setLetterSpacing(QFont::AbsoluteSpacing, -30);
		QPainterPath winding = text_path(f, "OOO"), odd_even = winding;
		odd_even.setFillRule(Qt::OddEvenFill);
		CHECK(winding.fillRule() == Qt::WindingFill);
		auto filled = [](const QPainterPath &path) {
			QImage im(400, 140, QImage::Format_ARGB32_Premultiplied);
			im.fill(Qt::transparent);
			QPainter p(&im);
			p.translate(10, 110);
			p.fillPath(path, Qt::white);
			p.end();
			return count_pixels(im, [](QRgb px) { return qAlpha(px) > 128; });
		};
		int w = filled(winding), o = filled(odd_even);
		CHECK(w > o + 50);
		printf("overlapping outlines: %d pixels filled (odd-even fill: %d)\n", w, o);
	}

	// how long a frame takes, with the heaviest style (outline, blurred shadow)
	r.set_style(bold);
	auto t0 = std::chrono::steady_clock::now();
	for (int i = 0; i < 30; i++)
		r.render(words(sample, 10.0), 1, 10.0 + i * 0.016, 1.0, img);
	double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 30;
	printf("a frame with outline and shadow: %.1f ms (%dx%d)\n", ms, img.width(), img.height());
	CHECK(ms < 40);
	return check_report("render");
}
