// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of engine/text and engine/words: Python's string handling and Chinese as words.
#include "check.h"
#include "engine/text.h"
#include "engine/words.h"

using namespace nc;

static std::string u8(const u32 &s)
{
	return to_utf8(s);
}
static u32 U(const char *s)
{
	return from_utf8(s);
}

int main()
{
	CHECK_EQ(u8(from_utf8("héllo 普通话 😀")), "héllo 普通话 😀");
	CHECK_EQ(u8(from_utf8(std::string("a\xff"
					  "b"))),
		 "a\xef\xbf\xbd"
		 "b"); // a bad byte is U+FFFD
	CHECK(split(U("  a  b\tc\n")).size() == 3);
	CHECK(word_count(U("  a  b\tc\n")) == 3);
	CHECK_EQ(u8(strip(U("\u3000 x y  "))), "x y"); // Python strips the ideographic space too
	CHECK_EQ(u8(rstrip_chars(U("hello,;"), U(",;"))), "hello");
	CHECK(is_lower(U("hello world 1")));
	CHECK(!is_lower(U("Hello")));
	CHECK(is_upper(U("HELLO 2")));
	CHECK(!is_lower(U("123"))); // no cased character
	CHECK(is_lower(U("привет")));
	CHECK(is_alnum(U'中') && is_alnum(U'ß') && !is_alnum(U'，') && !is_alnum(U'.'));
	CHECK_EQ(u8(upper(U("straße ñ ж"))), "STRAßE Ñ Ж");
	CHECK_EQ(u8(lower(U("ÉCOLE ΣΟΦΊΑ"))), "école σοφία");
	// one word per Chinese character; marks stay with the character next to them
	CHECK_EQ(u8(spaced(U("我们看YouTube视频，好吗？"))), "我 们 看 YouTube 视 频， 好 吗？");
	CHECK_EQ(u8(unspaced(U("我 们 看 YouTube 视 频， 好 吗？"))), "我们看 YouTube 视频，好吗？");
	CHECK_EQ(u8(spaced(U("「你好」"))), "「你 好」");
	CHECK_EQ(u8(spaced(U("hello world"))), "hello world");
	CHECK_EQ(u8(gap(U("好"), U("吗"))), "");
	CHECK_EQ(u8(gap(U("看"), U("YouTube"))), " ");
	CHECK(units(U("我们 ok")).size() == 3);
	// Japanese as Chinese: kanji and kana are one word each inside, the marks 、。？！ stay with the character before
	// them, and the text people read has no spaces again
	CHECK(is_cjk(U'の') && is_cjk(U'カ') && is_cjk(U'ー') && is_cjk(U'・') && is_cjk(U'漢'));
	CHECK_EQ(u8(spaced(U("今日は、いい天気ですね。"))), "今 日 は、 い い 天 気 で す ね。");
	CHECK_EQ(u8(unspaced(U("今 日 は、 い い 天 気 で す ね。"))), "今日は、いい天気ですね。");
	CHECK_EQ(u8(spaced(U("コーヒー？本当！"))), "コ ー ヒ ー？ 本 当！");
	CHECK_EQ(u8(unspaced(spaced(U("「コーヒー」を飲みますか？はい！")))), "「コーヒー」を飲みますか？はい！");
	// 々 and 〆 (repeat the kanji before, close) are no kanji or kana themselves, but still run on
	CHECK_EQ(u8(unspaced(spaced(U("人々が時々来る。〆切は明日")))), "人々が時々来る。〆切は明日");
	CHECK_EQ(u8(gap(U("人"), U("々"))), "");
	CHECK_EQ(u8(gap(U("々"), U("が"))), "");
	// a Latin word in Japanese is a word of its own, with a space either side, as in Chinese
	CHECK_EQ(u8(spaced(U("YouTubeを見る"))), "YouTube を 見 る");
	CHECK_EQ(u8(unspaced(U("YouTube を 見 る"))), "YouTube を見る");
	// ...but Japanese itself runs Latin letters and digits on with its characters (tight); Chinese keeps its space,
	// and two Latin words keep theirs
	CHECK(tight("ja") && !tight("zh") && !tight("en") && !tight(""));
	CHECK_EQ(u8(gap(U("10"), U("月"), true)), "");
	CHECK_EQ(u8(gap(U("月"), U("1"), true)), "");
	CHECK_EQ(u8(gap(U("看"), U("YouTube"), false)), " ");
	CHECK_EQ(u8(gap(U("Windows"), U("11"), true)), " ");
	for (const char *ja : {"10月1日にTシャツを買った。", "OKです", "YouTubeの動画", "Windows 11を使う。", "人々",
			       "「コーヒー」をiPhoneで"}) {
		CHECK_EQ(u8(unspaced(spaced(U(ja)), true)), ja);
		CHECK(units(joined(units(U(ja)), true)) == units(U(ja))); // the same words back
	}
	CHECK_EQ(u8(unspaced(spaced(U("10月1日にTシャツ")))), "10 月 1 日に T シャツ"); // not tight: as Chinese
	CHECK_EQ(u8(unspaced(U("看 YouTube 视 频\n好 吗"), false)), "看 YouTube 视频\n好吗");
	// a small kana or ー never starts a Japanese row
	for (char32_t c : std::u32string_view(U"ぁっゃゅょァッャュョヵヶーㇰㇿ"))
		CHECK(non_starter(c));
	for (char32_t c : std::u32string_view(U"あカ日、。Aa"))
		CHECK(!non_starter(c));
	return check_report("text");
}
