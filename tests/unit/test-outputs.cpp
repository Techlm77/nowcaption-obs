// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of the outputs' OBS-free parts: rows for a Text source and the stream (outputs/caption-rows), Persian and
// Arabic rows made ready for OBS's Text sources (outputs/rtl-rows, outputs/arabic-shaping), subtitle files
// (outputs/srt), and the feed caption sources read (outputs/caption-feed).
#include "check.h"
#include "engine/text.h"
#include "outputs/arabic-shaping.h"
#include "outputs/caption-feed.h"
#include "outputs/caption-rows.h"
#include "outputs/caption-track.h"
#include "outputs/profanity.h"
#include "outputs/srt.h"
#include "outputs/rtl-rows.h"
#include "outputs/stream-captions.h"
#include "util/files.h"

#include <algorithm>
#include <cctype>
#include <optional>

using namespace nc;

// Code points as hex, to compare.
static std::string hex(const std::string &utf8)
{
	std::string out;
	char buf[16];
	for (char32_t c : from_utf8(utf8)) {
		snprintf(buf, sizeof(buf), "%s%04X", out.empty() ? "" : " ", (unsigned)c);
		out += buf;
	}
	return out;
}

static std::string shaped(const char *word)
{
	return hex(to_utf8(arabic::shape(from_utf8(word))));
}

int main()
{
	{ // a Text source's rows for Japanese: Latin words run on (tight), a small kana or ー never starts a row
		CaptionRows rows;
		CaptionRows::Options o;
		o.rows = 3;
		o.columns = 8;
		o.min_interval_s = 0;
		o.tight = true;
		rows.set_options(o);
		rows.passage("10 月 1 日 に T シ ャ ツ を 買 っ た。", 0.0);
		auto t = rows.due(0.0);
		CHECK(t && *t == "10月1日にT\nシャツを買った。"); // not "...Tシ" and a row starting with ャ
	}
	{
		CaptionRows rows;
		CaptionRows::Options o;
		o.rows = 2;
		o.columns = 12;
		o.clear_after_s = 5;
		o.min_interval_s = 1;
		rows.set_options(o);
		rows.passage("one two three four five six", 0.0);
		auto t = rows.due(0.0);
		CHECK(t && *t == "three four\nfive six"); // the newest two rows of 12 characters
		CHECK(!rows.due(0.5));                    // not again before min_interval_s
		rows.passage("one two three four five six seven", 1.0);
		t = rows.due(1.2);
		CHECK(t && *t == "five six\nseven");
		CHECK(!rows.due(2.5)); // nothing new
		t = rows.due(6.5);     // 5 s without new words: cleared
		CHECK(t && t->empty());
		rows.passage("one two three four five six seven eight", 7.0);
		t = rows.due(7.6);
		CHECK(t && *t == "eight"); // only the words after the silence
		o.uppercase = true;
		rows.set_options(o);
		rows.passage("one two three four five six seven eight nine", 8.0);
		t = rows.due(9.0);
		CHECK(t && *t == "EIGHT NINE");
	}
	{
		std::vector<TimedLine> lines = {{100.6, "Hello there."}, {102.6, "How are you?"}, {104.0, " "}};
		std::string srt = format_srt(lines, 100.0, 110.0);
		CHECK_EQ(srt, "1\n00:00:00,100 --> 00:00:02,100\nHello there.\n\n"
			      "2\n00:00:02,100 --> 00:00:03,500\nHow are you?\n\n");
		CHECK_EQ(format_srt({{50.0, "before"}}, 100.0, 110.0), ""); // ended before the recording began
		SrtCollector c;
		c.line(1.0, "not recording");
		c.started(10.0);
		c.line(11.0, "one");
		double started = 0;
		auto got = c.stopped(&started);
		CHECK(got.size() == 1 && started == 10.0);
		c.line(12.0, "after");
		CHECK(c.stopped(&started).empty() && started < 0);
		CHECK_EQ(ustr(upath(srt_path("/videos/2026-12-15 10-00-00.mkv", "en", "Mic"))),
			 "/videos/2026-12-15 10-00-00.en.srt");
	}
	{ // Persian, written right to left: the text outputs keep its words in reading order, with nothing added (a
		// Text source, a player or an editor lays them out from the right itself)
		CaptionRows rows;
		CaptionRows::Options o;
		o.rows = 2;
		o.columns = 16;
		o.min_interval_s = 0;
		rows.set_options(o);
		rows.passage("من هر روز با Linux و Windows 11 کار می کنم", 0.0);
		auto t = rows.due(0.0);
		CHECK(t && *t == "Linux و Windows\n11 کار می کنم");
		std::string line = "سال ۱۴۰۳ را دوست دارم، شما چطور؟";
		CHECK_EQ(format_srt({{100.6, line}}, 100.0, 110.0),
			 "1\n00:00:00,100 --> 00:00:02,233\n" + line + "\n\n");
		CHECK_EQ(ustr(upath(srt_path("/videos/a.mkv", "fa", "Mic"))), "/videos/a.fa.srt");
	}
	{ // Persian letters in their joined forms (the same as arabic-reshaper 3.0 gives)
		CHECK_EQ(shaped("سلام"), "FEB3 FEFC FEE1"); // lam and alef as one
		CHECK_EQ(shaped("پژوهش"), "FB58 FB8B FEED FEEB FEB6");
		CHECK_EQ(shaped("گزارش"), "FB94 FEB0 FE8D FEAD FEB5");
		CHECK_EQ(shaped("اینترنتی"), "FE8D FBFE FEE8 FE98 FEAE FEE7 FE98 FBFD");
		CHECK_EQ(shaped("مسئله"), "FEE3 FEB4 FE8C FEE0 FEEA");
		CHECK_EQ(shaped("چطور؟"), "FB7C FEC4 FEEE FEAD 061F");
		CHECK_EQ(shaped("می\u200cخواهم"),
			 "FEE3 FBFD 200C FEA7 FEEE FE8D FEEB FEE2");                    // the ZWNJ breaks the join
		CHECK_EQ(shaped("شاهنامهٔ"), "FEB7 FE8E FEEB FEE8 FE8E FEE3 FEEA 0654"); // joined across a mark
		CHECK_EQ(shaped("ـا"), "0640 FE8E");
		CHECK_EQ(shaped("۱۴۰۳، Windows"), "06F1 06F4 06F0 06F3 060C 0020 0057 0069 006E 0064 006F 0077 0073");
	}
	{ // Persian rows for OBS's Text sources: FreeType 2 gets joined letters in the order they are seen, left to
		// right; GDI+ gets each row between right-to-left marks; any other source and any other passage, the rows
		// as they are
		std::string rows = "سلام دنیا\nسال ۱۴۰۳، (خوب) Windows 11 بود";
		CHECK_EQ(
			hex(rows_for_text_source(rows, TextSourceKind::FreeType2)),
			"FE8E FBFF FEE7 FEA9 0020 FEE1 FEFC FEB3 000A " // دنیا سلام, each read from its right
			"FEA9 FEEE FE91 0020 0057 0069 006E 0064 006F 0077 0073 0020 0031 0031 0020 0028 FE8F FEEE FEA7 "
			"0029 0020 060C 06F1 06F4 06F0 06F3 0020 FEDD FE8E FEB3");
		CHECK_EQ(rows_for_text_source(rows, TextSourceKind::GdiPlus),
			 "\u200fسلام دنیا\u200f\n\u200fسال ۱۴۰۳، (خوب) Windows 11 بود\u200f");
		CHECK_EQ(rows_for_text_source(rows, TextSourceKind::Other), rows);
		CHECK_EQ(
			hex(rows_for_text_source("ساعت ۱۲:۳۰ است", TextSourceKind::FreeType2)),
			"FE96 FEB3 FE8D 0020 06F1 06F2 003A 06F3 06F0 0020 FE96 FECB FE8E FEB3"); // its digits in order
		// a percent sign stays on its number's right, as the caption source draws it (Unicode's bidi rule W5)
		CHECK_EQ(hex(rows_for_text_source("نسبة 50% فقط", TextSourceKind::FreeType2)),
			 "FEC2 FED8 FED3 0020 0035 0030 0025 0020 FE94 FE92 FEB4 FEE7");
		CHECK_EQ(hex(rows_for_text_source("۵۰٪ مردم", TextSourceKind::FreeType2)),
			 "FEE1 FEA9 FEAE FEE3 0020 06F5 06F0 066A");
		CHECK_EQ(hex(rows_for_text_source("و50%.", TextSourceKind::FreeType2)), "002E 0035 0030 0025 FEED");
		for (TextSourceKind k : {TextSourceKind::FreeType2, TextSourceKind::GdiPlus}) {
			CHECK_EQ(rows_for_text_source("Hello there\nhow are you", k), "Hello there\nhow are you");
			CHECK_EQ(rows_for_text_source("I said سلام", k), "I said سلام"); // more Latin letters
			CHECK_EQ(rows_for_text_source("", k), "");
		}
	}
	{ // Arabic, in the same script as Persian: its letters in their joined forms (the same as arabic-reshaper 3.0
		// gives with only its lam-alef ligatures, but a letter that joins nothing, as hamza, stays as written), teh
		// marbuta, alef maksura and the hamzas among them
		CHECK_EQ(shaped("مرحبا"), "FEE3 FEAE FEA3 FE92 FE8E");
		CHECK_EQ(shaped("بكم"), "FE91 FEDC FEE2");
		CHECK_EQ(shaped("السلام"), "FE8D FEDF FEB4 FEFC FEE1");
		CHECK_EQ(shaped("مدرسة"), "FEE3 FEAA FEAD FEB3 FE94");
		CHECK_EQ(shaped("على"), "FECB FEE0 FEF0");
		CHECK_EQ(shaped("إلى"), "FE87 FEDF FEF0");
		CHECK_EQ(shaped("مسؤول"), "FEE3 FEB4 FE86 FEED FEDD");
		CHECK_EQ(shaped("شيء"), "FEB7 FEF2 0621");
		CHECK_EQ(shaped("لأن"), "FEF7 FEE5");       // lam with alef and hamza as one
		CHECK_EQ(shaped("الآن"), "FE8D FEF5 FEE5"); // lam with alef and madda as one
		CHECK_EQ(shaped("ڤيديو"), "FB6C FEF4 FEAA FEF3 FEEE");
		CHECK_EQ(shaped("الله"), "FE8D FEDF FEE0 FEEA"); // its letters, not a ligature of the word
		CHECK_EQ(shaped("حالك؟"), "FEA3 FE8E FEDF FEDA 061F");
		// rows for OBS's Text sources, as for Persian: digits 0-9 (as the Arabic pack writes them), a number with a
		// comma in it, and a Latin word at the end of a row, which the caption source puts at its left. (Text (GDI+)
		// gets the row between right-to-left marks and puts the Latin word at the right: not mended yet.)
		std::string rows = "أهلا بكم جميعا\nشاهدنا 1,500 مقطع على YouTube";
		CHECK_EQ(
			hex(rows_for_text_source(rows, TextSourceKind::FreeType2)),
			"FE8E FECC FEF4 FEE4 FE9F 0020 FEE2 FEDC FE91 0020 FEFC FEEB FE83 000A " // جميعا بكم أهلا
			"0059 006F 0075 0054 0075 0062 0065 0020 FEF0 FEE0 FECB 0020 FECA FEC4 FED8 FEE3 0020 0031 002C "
			"0035 0030 0030 0020 FE8E FEE7 FEAA FEEB FE8E FEB7");
		CHECK_EQ(rows_for_text_source(rows, TextSourceKind::GdiPlus),
			 "\u200fأهلا بكم جميعا\u200f\n\u200fشاهدنا 1,500 مقطع على YouTube\u200f");
		CHECK_EQ(rows_for_text_source(rows, TextSourceKind::Other), rows);
		CHECK_EQ(ustr(upath(srt_path("/videos/a.mkv", "ar", "Mic"))), "/videos/a.ar.srt");
	}
	{ // Hindi (Devanagari) for OBS's Text sources: its rows go as they are to every kind of source (nothing to join
		// or turn round), and the filter's settings say a Text (FreeType 2) source cannot show it, as it draws each
		// character on its own; Text (GDI+) has not been tried with Hindi, so no note; every other language as before
		const std::string rows = "कृपया क्षमा कीजिए, श्री शर्मा जी\nआज विद्यालय नहीं आएँगे।";
		for (TextSourceKind k : {TextSourceKind::FreeType2, TextSourceKind::GdiPlus, TextSourceKind::Other})
			CHECK_EQ(rows_for_text_source(rows, k), rows);
		CHECK(text_source_cannot_show("hi", TextSourceKind::FreeType2));
		CHECK(!text_source_cannot_show("hi", TextSourceKind::GdiPlus) &&
		      !text_source_cannot_show("hi", TextSourceKind::Other));
		for (const char *lang : {"en", "ar", "fa", "he", "zh", "ja", "ru", "tr", ""})
			for (TextSourceKind k : {TextSourceKind::FreeType2, TextSourceKind::GdiPlus})
				CHECK(!text_source_cannot_show(lang, k));
	}
	{ // the profanity filter: whole words and phrases, without case but with accents; marks and 's kept
		const std::string list = "# a note\nfuck\nano\nblow job\nShit\n他妈的\n";
		ProfanityFilter off(list, ProfanityMode::Off), mask(list, ProfanityMode::Mask),
			hide(list, ProfanityMode::Hide), remove(list, ProfanityMode::Remove);
		const std::string text = "What the Fuck? \"fuck's\" a blow job, shit! Año ano fuckin dofuck";
		CHECK(!off.active() && off.apply(text) == text);
		CHECK_EQ(mask.apply(text), "What the F***? \"f***'s\" a b*** j**, s***! Año a** fuckin dofuck");
		CHECK_EQ(hide.apply(text), "What the ****? \"****'s\" a **** ***, ****! Año *** fuckin dofuck");
		CHECK_EQ(remove.apply(text), "What the? a! Año fuckin dofuck");
		CHECK_EQ(remove.apply("Fuck, it is ¿fuck? fine"), "it is? fine");
		CHECK_EQ(mask.apply("Nothing here."), "Nothing here.");
		// Chinese: found as runs of characters, in the passage (one word a character) and in a line
		CHECK_EQ(mask.apply("我 说 他 妈 的 好"), "我 说 他 ** 好");
		CHECK_EQ(mask.apply("我说他妈的好"), "我说他**好");
		CHECK_EQ(hide.apply("我说他妈的好"), "我说***好");
		CHECK_EQ(remove.apply("我说他妈的好"), "我说好");
		// kana and kanji are found the same way (Japanese has no list yet: this one is only for the test)
		ProfanityFilter kana("くそ\n", ProfanityMode::Mask);
		CHECK_EQ(kana.apply("これはくそだ。"), "これはく*だ。");
		CHECK_EQ(kana.apply("こ れ は く そ だ。"), "こ れ は く * だ。");
		// entries left out, and the lists that come with the plugin
		CHECK_EQ(left_out_for("# note\nit pesce\nit porco\nen scat\n", "it"), "pesce\nporco\n");
		ProfanityFilter it("pesce\ncazzo\n", ProfanityMode::Hide, "pesce\n");
		CHECK_EQ(it.apply("un pesce, cazzo"), "un pesce, *****");
		// Persian marks right after a word (، ؛ ؟) are marks too, as . , ? are
		ProfanityFilter fa("سکس\n", ProfanityMode::Mask);
		CHECK_EQ(fa.apply("هیچ کس سکس نگفت؟ سکس؟"), "هیچ کس س** نگفت؟ س**؟");
		std::string en, left;
		CHECK(read_file("data/profanity/en.txt", en, 1 << 20) &&
		      read_file("data/profanity/left-out.txt", left, 1 << 20));
		ProfanityFilter english(en, ProfanityMode::Mask, left_out_for(left, "en"));
		CHECK_EQ(english.apply("Holy shit, that's a fucking great escort."),
			 "Holy s***, that's a f****** great escort.");
		CHECK(profanity_mode("mask") == ProfanityMode::Mask &&
		      profanity_mode("remove") == ProfanityMode::Remove && profanity_mode("") == ProfanityMode::Off);
	}
	{ // the stream's caption track carries Latin letters only
		for (const char *lang : {"en", "es", "fr", "de", "pt", "pl", "cs", "hr", "sk", "tr", "id", "lt", "vi"})
			CHECK(StreamCaptionsOutput::can_carry(lang));
		for (const char *lang : {"zh", "ru", "uk", "bg", "el", "fa", "ar", "he", "ja", "hi", ""})
			CHECK(!StreamCaptionsOutput::can_carry(lang)); // Bulgarian too: Cyrillic; Hindi: Devanagari
	}
	{ // letters the caption track lacks go as the nearest it has, one for one; the letters it has stay as they are
		CHECK_EQ(for_caption_track("Chủ nhật ngày mùng chín"), "Chu nhât ngày mùng chín");
		CHECK_EQ(for_caption_track("Tiếng Việt, đường, Ơn, Ưu, ỹ Ỹ, ạ Ạ"),
			 "Tiêng Viêt, duòng, On, Uu, y Y, a A");
		CHECK_EQ(for_caption_track("Lietuvių šalis, ąžuolas, ė"), "Lietuviu salis, azuolas, e");
		CHECK_EQ(for_caption_track("Türkçe ışık, şehir, ğ; Łódź; Română: ș ț"),
			 "Türkçe isik, sehir, g; Lódz; Româna: s t");
		CHECK_EQ(for_caption_track("Ça va, élève, Straße, año, naïve; 50% ♪ — “ok”"),
			 "Ça va, élève, Straße, año, naïve; 50% ♪ — “ok”");
		CHECK_EQ(for_caption_track("Dansk tæt på, Æble; cœur – „Anführung“… 5 €"),
			 "Dansk taet på, AEble; coeur - “Anführung“... 5 EUR");
		// anything else it lacks is left out, so the row goes on: a Chinese word inside Vietnamese, an emoji
		CHECK_EQ(for_caption_track("Công ty 公司 mới 🎉 nhé"), "Công ty  mói  nhé");
		CHECK(from_utf8(for_caption_track("Đây là một câu tiếng Việt khá dài để thử")).size() ==
		      from_utf8("Đây là một câu tiếng Việt khá dài để thử").size());     // letters one for one
		CHECK_EQ(for_caption_track("hai dòng\nhai dòng"), "hai dòng\nhai dòng"); // line breaks stay
	}
	{ // Vietnamese goes with base letters only: no partial marks that make other words (mỗi as môi, "lips")
		CHECK(caption_track_base_letters("vi"));
		for (const char *lang : {"en", "fr", "de", "lt", "tr", "cs", "da", "pl", "ro", "hu", "id", ""})
			CHECK(!caption_track_base_letters(lang)); // the others keep the nearest letter, marks and all
		CHECK_EQ(for_caption_track("Mỗi người đều có quyền", true), "Moi nguoi deu co quyen");
		CHECK_EQ(for_caption_track("Chủ nhật ngày mùng chín", true), "Chu nhat ngay mung chin");
		CHECK_EQ(for_caption_track("Tiếng Việt, ĐƯỜNG, Ơn, Ưu, ỹ Ỹ, ạ Ạ, Đà Nẵng", true),
			 "Tieng Viet, DUONG, On, Uu, y Y, a A, Da Nang");
		CHECK_EQ(for_caption_track("MỖI NGƯỜI Ỗ Ẫ Ễ Ổ Ể Ẩ", true), "MOI NGUOI O A E O E A");
		// what is not a letter stays as for the other languages: marks the track has, æ as ae, the rest left out
		CHECK_EQ(for_caption_track("“Xin chào” — 50% ♪ … 5 €; ß", true), "“Xin chao” — 50% ♪ ... 5 EUR; ß");
		CHECK_EQ(for_caption_track("Công ty 公司 mới 🎉 nhé", true), "Cong ty  moi  nhe");
		CHECK_EQ(for_caption_track("hai dòng\nhai dòng", true), "hai dong\nhai dong");
		CHECK_EQ(for_caption_track("plain text, 1 2 3", true), "plain text, 1 2 3");
		// every Vietnamese letter (both cases) is one ASCII letter
		std::u32string letters;
		for (char32_t c = 0x1EA0; c <= 0x1EF9; c++)
			letters += c;
		letters += from_utf8("ÀÁÂÃÈÉÊÌÍÒÓÔÕÙÚÝàáâãèéêìíòóôõùúýĂăĐđĨĩŨũƠơƯư");
		CHECK(letters.size() == 134);
		const std::u32string sent = from_utf8(for_caption_track(to_utf8(letters), true));
		CHECK(sent.size() == letters.size() && std::all_of(sent.begin(), sent.end(), [](char32_t c) {
			      return c < 0x80 && std::isalpha((int)c);
		      }));
		CHECK_EQ(to_utf8(sent.substr(0, 12)), "AaAaAaAaAaAa"); // Ạ ạ Ả ả Ấ ấ ...
	}
	{ // the stream captions as sent: the passage made ready for the track before it is cut into rows
		StreamCaptionsOutput vi, lt, da;
		vi.configure(true, "vi", 0);
		vi.passage("Mỗi người đường", 1.0);
		CHECK(vi.due(2.0) == std::optional<std::string>("Moi nguoi duong"));
		CHECK(!vi.due(2.5)); // at most one a second
		lt.configure(true, "lt", 0);
		lt.passage("Lietuvių šalis", 1.0);
		CHECK(lt.due(2.0) == std::optional<std::string>("Lietuviu salis"));
		// æ goes as ae: rows are cut by what is sent, so the two rows hold at most 2 x 32 characters and a space
		da.configure(true, "da", 0);
		std::string many;
		for (int i = 0; i < 10; i++)
			many += (i ? " " : "") + std::string("ææææææ");
		da.passage(many, 1.0);
		auto sent_da = da.due(2.0);
		CHECK(sent_da && from_utf8(*sent_da).size() <= 65 &&
		      sent_da->find("aeaeaeaeaeae") != std::string::npos);
		printf("stream caption of ten ææææææ: '%s'\n", sent_da ? sent_da->c_str() : "");
	}
	{
		auto feed = std::make_shared<CaptionFeed>();
		feeds::publish("uuid-1", feed);
		feed->set_passage("hello", 1.0);
		CHECK(feeds::find("uuid-1") == feed);
		CHECK(feeds::find("uuid-1")->snapshot().passage == "hello");
		auto second = std::make_shared<CaptionFeed>();
		feeds::publish("uuid-1", second); // the first filter on a source is the one shown
		CHECK(feeds::find("uuid-1") == feed);
		feeds::withdraw("uuid-1", feed.get());
		CHECK(!feeds::find("uuid-1"));
		uint64_t v = feed->snapshot().version;
		feed->set_passage("hello", 2.0); // no change: no new version
		CHECK(feed->snapshot().version == v);
	}
	return check_report("outputs");
}
