// Tests of the style's maths: words followed from update to update (style/word-tracker), rows
// (style/layout), motion (style/motion) and colours (style/caption-style).
#include "check.h"
#include "style/caption-style.h"
#include "style/layout.h"
#include "style/motion.h"
#include "style/word-tracker.h"

#include <cmath>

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
