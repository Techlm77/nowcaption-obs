// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of style/render: captions drawn in a few styles (with Qt's offscreen platform), checked by their
// pixels, and saved as PNG files to look at: test-render OUT_DIR.
#include "check.h"
#include "style/render.h"

#include "engine/words.h"
#include "platform/platform.h"

#include <QDir>
#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QGuiApplication>

#include <algorithm>
#include <chrono>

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
