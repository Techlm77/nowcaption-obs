// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of the style's maths: words followed from update to update (style/word-tracker), rows
// (style/layout), right-to-left rows (style/bidi), motion (style/motion) and colours (style/caption-style).
#include "check.h"
#include "engine/text.h"
#include "engine/words.h"
#include "style/bidi.h"
#include "style/caption-style.h"
#include "style/layout.h"
#include "style/motion.h"
#include "style/word-tracker.h"

#include <cmath>

// Rows of a passage, each word as wide as its characters, a space 1 wide.
static std::vector<Row> rows_of(const std::string &passage, double max_width, std::vector<std::string> *texts = nullptr)
{
	WordTracker w;
	w.update(passage, 0);
	std::vector<std::string> t;
	for (auto &x : w.words())
		t.push_back(x.text);
	if (texts)
		*texts = t;
	return layout_rows(w.words(), t, max_width, 1,
			   [](const std::string &s) { return (double)nc::from_utf8(s).size(); });
}

// A row's words as drawn, left to right.
static std::string drawn(const Row &row, const std::vector<std::string> &texts)
{
	std::string s;
	for (auto &w : row.words)
		s += (s.empty() ? "" : "|") + texts[w.index];
	return s;
}

int main()
{
	{ // words keep the time they appeared, through punctuation and case changes and lines leaving the front
		WordTracker w;
		w.update("hello world", 1.0);
		w.update("Hello world, how", 2.0);
		auto &a = w.words();
		CHECK(a.size() == 3 && a[0].appeared == 1.0 && a[1].appeared == 1.0 && a[2].appeared == 2.0);
		w.update("world, how are", 3.0); // the first word left the passage
		CHECK(w.words().size() == 3 && w.words()[0].appeared == 1.0 && w.words()[2].appeared == 3.0);
		w.update("world, how arena", 3.5); // the last word grew: it keeps its time
		CHECK(w.words()[2].appeared == 3.0);
		w.hide_all();
		CHECK(!w.any_visible());
		w.update("world, how arena you", 4.0);
		CHECK(w.any_visible() && w.words()[3].appeared == 4.0 && w.words()[0].hidden);
		WordTracker zh;
		zh.update("我 们 看 YouTube", 1.0);
		CHECK(zh.words()[1].joins && !zh.words()[3].joins); // Chinese runs on; Latin after it has a space
		CHECK_EQ(wrap_chars(zh.words(), 40, 2, false), "我们看 YouTube");
		WordTracker ja; // Japanese runs on as Chinese does, 々 and the marks too; rows break anywhere
		ja.update(nc::to_utf8(nc::spaced(nc::from_utf8("人々は、コーヒーを飲みますか？"))), 1.0);
		CHECK(ja.words().size() == 13 && ja.words()[1].text == "々" && ja.words()[1].joins);
		bool all_join = true;
		for (size_t i = 1; i < ja.words().size(); i++)
			all_join = all_join && ja.words()[i].joins;
		CHECK(all_join);
		CHECK_EQ(wrap_chars(ja.words(), 40, 2, false), "人々は、コーヒーを飲みますか？");
		CHECK_EQ(wrap_chars(ja.words(), 8, 2, false), "人々は、コーヒー\nを飲みますか？");
		// Japanese runs Latin words on (tight); set_tight changes which words join
		WordTracker latin;
		latin.update(nc::to_utf8(nc::spaced(nc::from_utf8("10月1日にYouTubeの動画"))), 1.0);
		CHECK_EQ(wrap_chars(latin.words(), 40, 2, false), "10 月 1 日に YouTube の動画");
		CHECK(latin.set_tight(true) && !latin.set_tight(true));
		CHECK_EQ(wrap_chars(latin.words(), 40, 2, false), "10月1日にYouTubeの動画");
		latin.update(nc::to_utf8(nc::spaced(nc::from_utf8("10月1日にYouTubeの動画をWindows 11で"))), 2.0);
		CHECK_EQ(wrap_chars(latin.words(), 40, 2, false), "10月1日にYouTubeの動画をWindows 11で");
		CHECK(latin.set_tight(false));
		CHECK_EQ(wrap_chars(latin.words(), 40, 2, false), "10 月 1 日に YouTube の動画を Windows 11 で");
		// a small kana or ー never starts a row: the row breaks before the character in front of it
		auto ja_rows = [](const char *text, int width) {
			WordTracker t;
			t.update(nc::to_utf8(nc::spaced(nc::from_utf8(text))), 1.0);
			return wrap_chars(t.words(), width, 3, false);
		};
		CHECK_EQ(ja_rows("あいうえコーヒー", 5), "あいうえ\nコーヒー");
		CHECK_EQ(ja_rows("あいうえおきゃく", 6), "あいうえお\nきゃく");
		CHECK_EQ(ja_rows("あいうジャー", 5), "あいう\nジャー"); // ャ and ー: both go with ジ
		CHECK_EQ(ja_rows("あいうえおコ", 5), "あいうえお\nコ"); // any other character may start a row
		CHECK_EQ(ja_rows("ジャ", 1), "ジ\nャ");                 // no row left before it: broken all the same
	}
	{ // the caption source's rows: a small kana or ー never starts one either; other rows as before
		auto rows = rows_of(nc::to_utf8(nc::spaced(nc::from_utf8("あいうえコーヒーを飲む"))), 5);
		CHECK(rows.size() == 3 && rows[0].key == "あいうえ" && rows[1].key == "コーヒーを" &&
		      rows[2].key == "飲む");
		CHECK(rows[1].words[0].x == 0 && rows[1].width == 5);
		auto chinese = rows_of(nc::to_utf8(nc::spaced(nc::from_utf8("我们一起看直播"))), 5);
		CHECK(chinese.size() == 2 && chinese[0].key == "我们一起看" && chinese[1].key == "直播");
	}
	{ // rows of at most a width, measured in characters here
		WordTracker w;
		w.update("aaa bb cccc d", 0);
		std::vector<std::string> texts;
		for (auto &x : w.words())
			texts.push_back(x.text);
		auto rows = layout_rows(w.words(), texts, 7, 1, [](const std::string &s) { return (double)s.size(); });
		CHECK(rows.size() == 2 && rows[0].words.size() == 2 && rows[0].width == 6 && rows[1].key == "cccc d");
		CHECK(rows[1].words[1].x == 5);
	}
	{ // right to left: each character's direction, from Unicode's data
		using bidi::Class;
		CHECK(bidi::class_of(U'a') == Class::L && bidi::class_of(U'я') == Class::L &&
		      bidi::class_of(U'中') == Class::L);
		CHECK(bidi::class_of(U'ب') == Class::R && bidi::class_of(U'پ') == Class::R &&
		      bidi::class_of(U'א') == Class::R);
		CHECK(bidi::class_of(U'؟') == Class::R &&
		      bidi::class_of(0x200F) == Class::R); // AL; the right-to-left mark
		CHECK(bidi::class_of(U'1') == Class::EN && bidi::class_of(U'۱') == Class::EN &&
		      bidi::class_of(U'١') == Class::AN);
		CHECK(bidi::class_of(U' ') == Class::Other && bidi::class_of(U'،') == Class::Other &&
		      bidi::class_of(0x064E) == Class::Other &&
		      bidi::class_of(0x200C) == Class::Other); // a mark, the ZWNJ
		CHECK(bidi::class_of(U'!') == Class::Other && bidi::class_of(0x2014) == Class::Other &&
		      bidi::class_of(0) == Class::Other);
		CHECK(bidi::class_of(U'%') == Class::ET && bidi::class_of(U'٪') == Class::ET &&
		      bidi::class_of(U'$') == Class::ET); // they read with European digits
	}
	{ // a passage reads right to left when more of its letters do
		CHECK(bidi::right_to_left({"سلام", "دنیا"}));
		CHECK(!bidi::right_to_left({"hello", "سلام"})); // 5 letters to 4
		CHECK(!bidi::right_to_left({"۱۴۰۳", "2024"}));  // digits are not letters
		CHECK(!bidi::right_to_left({}));
		CHECK(!bidi::right_to_left({"Hello", "world"}));
		CHECK(bidi::right_to_left({"من", "با", "Linux", "کار", "می", "کنم"}));
		CHECK(!bidi::right_to_left({"मैं", "ठीक", "हूँ।"})); // Hindi reads left to right
		// Arabic as Persian; a passage with as many Latin letters as Arabic ones (10 each) reads left to right, as in
		// the desktop app
		CHECK(bidi::right_to_left({"مرحبا", "بكم", "جميعا", "في", "NowCaption"}));
		CHECK(!bidi::right_to_left({"مرحبا", "بكم", "في", "NowCaption"}));
	}
	{ // which words keep left to right inside a right-to-left passage
		std::vector<std::string> w = {"من", "با", "Linux", "و", "Windows", "11", "کار", "سال", "۱۴۰۳", "را"};
		std::vector<bool> ltr = bidi::left_to_right_words(w);
		CHECK(ltr == (std::vector<bool>{false, false, true, false, true, true, false, false, false, false}));
		// a number after a Latin word reads with it, in Persian digits too; Arabic digits do not (as UAX #9 says)
		CHECK(bidi::left_to_right_words({"با", "Windows", "۱۱"}) == (std::vector<bool>{false, true, true}));
		CHECK(bidi::left_to_right_words({"با", "Windows", "١١"}) == (std::vector<bool>{false, true, false}));
		CHECK(bidi::left_to_right_words({"۱۱", "Windows"}) == (std::vector<bool>{false, true}));
		// marks alone go with Latin words on both sides, otherwise with the passage
		CHECK(bidi::left_to_right_words({"با", "Linux", "-", "Windows", "-", "کار"}) ==
		      (std::vector<bool>{false, true, true, true, false, false}));
		CHECK(bidi::left_to_right_words({"-", "Linux"}) == (std::vector<bool>{false, true}));
		// a number or marks reading right to left is drawn right to left, so its comma ends up on its left
		CHECK(bidi::shape_right_to_left("۱۴۰۳،", false) && bidi::shape_right_to_left("،", false));
		CHECK(!bidi::shape_right_to_left("۱۴۰۳", true) && !bidi::shape_right_to_left("سال", false) &&
		      !bidi::shape_right_to_left("Linux", false));
	}
	{ // right-to-left rows: placed from the right, a run of Latin words and its number kept in order
		std::vector<std::string> t;
		auto rows = rows_of("سلام دنیا Linux 11 خوب", 100, &t);
		CHECK(rows.size() == 1 && rows[0].width == 22);
		CHECK_EQ(drawn(rows[0], t), "خوب|Linux|11|دنیا|سلام");
		auto &w = rows[0].words;
		CHECK(w[0].x == 0 && w[1].x == 4 && w[2].x == 10 && w[3].x == 13 && w[4].x == 18);
		CHECK(rows[0].key == "سلام دنیا linux 11 خوب"); // the key stays in reading order
		CHECK(!w[2].right_to_left);
		// wrapped: each row starts at its right end, as the desktop app's rows do
		rows = rows_of("یک دو سه چهار پنج شش هفت", 12, &t);
		CHECK(rows.size() == 3);
		CHECK_EQ(drawn(rows[0], t), "سه|دو|یک");
		CHECK_EQ(drawn(rows[1], t), "شش|پنج|چهار");
		CHECK(rows[0].words.back().x + rows[0].words.back().width == rows[0].width);
		CHECK(rows[0].words.front().x == 0);
		// a run of Latin words across a row's end keeps its order on both rows
		rows = rows_of("من با Visual Studio Code کار می کنم و سال ۱۴۰۳، خوب بود", 22, &t);
		CHECK(rows.size() == 3);
		CHECK_EQ(drawn(rows[0], t), "Visual|Studio|با|من");
		CHECK_EQ(drawn(rows[1], t), "سال|و|کنم|می|کار|Code");
		CHECK_EQ(drawn(rows[2], t), "بود|خوب|۱۴۰۳،");
		CHECK(rows[2].words[2].right_to_left && !rows[2].words[0].right_to_left);
		// anything else is left as it was: English, and Persian outnumbered by Latin letters
		rows = rows_of("aaa bb cccc d", 7, &t);
		CHECK_EQ(drawn(rows[0], t), "aaa|bb");
		// Arabic: a Latin word at a row's end goes to its left; a number with its comma and percent sign keeps them
		rows = rows_of("مرحبا بكم جميعا في NowCaption", 100, &t);
		CHECK_EQ(drawn(rows[0], t), "NowCaption|في|جميعا|بكم|مرحبا");
		rows = rows_of("ارتفع 1,500 سهم بنسبة 50% اليوم", 100, &t);
		CHECK_EQ(drawn(rows[0], t), "اليوم|50%|بنسبة|سهم|1,500|ارتفع");
		CHECK(rows[0].words[1].right_to_left && rows[0].words[4].right_to_left);
		rows = rows_of("Visual Studio Code و", 100, &t);
		CHECK_EQ(drawn(rows[0], t), "Visual|Studio|Code|و");
		CHECK(rows[0].words[3].x == 19);
		// words hidden after a silence do not count
		WordTracker h;
		h.update("hello there everyone", 0);
		h.hide_all();
		h.update("hello there everyone سلام دنیا", 1);
		std::vector<std::string> ht;
		for (auto &x : h.words())
			ht.push_back(x.text);
		rows = layout_rows(h.words(), ht, 100, 1,
				   [](const std::string &s) { return (double)nc::from_utf8(s).size(); });
		CHECK(rows.size() == 1 && drawn(rows[0], ht) == "دنیا|سلام");
	}
	{ // motion: the desktop app's easing and glide
		CHECK(motion::ease_out(0) == 0 && motion::ease_out(1) == 1 && motion::ease_out(0.5) > 0.5);
		CHECK(motion::word_alpha(1.0, 1.06, 0.12) > 0.49 && motion::word_alpha(1.0, 1.06, 0.12) < 0.51);
		CHECK(motion::word_alpha(1.0, 1.0, 0) == 1.0);
		motion::Glide g;
		g.moved(1, 10.0);
		CHECK(g.remaining(10.0) == 1.0 && g.remaining(10.1) > 0 && g.remaining(10.1) < 0.2 && !g.active(10.2));
		CHECK(motion::rows_moved({"a", "b"}, {"a", "b", "c"}, 2) == 1);
		CHECK(motion::rows_moved({"a", "b"}, {"a", "b"}, 2) == 0);
		CHECK(motion::rows_moved({"a", "b"}, {"x", "y", "z"}, 2) == -1);
	}
	{
		Rgba c;
		CHECK(parse_hex_colour("#ff9900", c) && c.r == 255 && c.g == 0x99 && c.b == 0 && c.a == 255);
		CHECK(!parse_hex_colour("ff9900", c) && !parse_hex_colour("#ggg000", c));
		CaptionStyle s; // readable defaults: white text on a dark, mostly opaque box
		CHECK(s.text == (Rgba{255, 255, 255, 255}) && s.box && s.box_colour.a > 180 && s.rows == 2);
	}
	return check_report("style");
}
