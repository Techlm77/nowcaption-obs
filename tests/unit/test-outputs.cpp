// Tests of the outputs' OBS-free parts: rows for a Text source and the stream (outputs/caption-rows), Persian rows
// made ready for OBS's Text sources (outputs/rtl-rows, outputs/arabic-shaping), subtitle files (outputs/srt), and
// the feed caption sources read (outputs/caption-feed).
#include "check.h"
#include "engine/text.h"
#include "outputs/arabic-shaping.h"
#include "outputs/caption-feed.h"
#include "outputs/caption-rows.h"
#include "outputs/srt.h"
#include "outputs/rtl-rows.h"
#include "outputs/stream-captions.h"
#include "util/files.h"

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
		for (TextSourceKind k : {TextSourceKind::FreeType2, TextSourceKind::GdiPlus}) {
			CHECK_EQ(rows_for_text_source("Hello there\nhow are you", k), "Hello there\nhow are you");
			CHECK_EQ(rows_for_text_source("I said سلام", k), "I said سلام"); // more Latin letters
			CHECK_EQ(rows_for_text_source("", k), "");
		}
	}
	{ // the stream's caption track carries Latin letters only
		for (const char *lang : {"en", "es", "fr", "de", "pt", "pl", "cs", "hr", "sk"})
			CHECK(StreamCaptionsOutput::can_carry(lang));
		for (const char *lang : {"zh", "ru", "uk", "el", "fa", "ar", "he", "ja", ""})
			CHECK(!StreamCaptionsOutput::can_carry(lang));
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
