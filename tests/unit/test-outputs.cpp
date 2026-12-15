// Tests of the outputs' OBS-free parts: rows for a Text source and the stream (outputs/caption-rows),
// subtitle files (outputs/srt), and the feed caption sources read (outputs/caption-feed).
#include "check.h"
#include "outputs/caption-feed.h"
#include "outputs/caption-rows.h"
#include "outputs/srt.h"
#include "outputs/stream-captions.h"
#include "util/files.h"

using namespace nc;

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
