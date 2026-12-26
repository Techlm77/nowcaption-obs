// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of engine/word-fixes, word fixes, ported from the desktop app's tests/engine/test_words.py
// (WordFixTests, CaptionerWordTests and the Chinese fix): fixes for words the model mishears and the user's
// spelling, alone and in the Captioner; and word fixes as the filter's settings keep them.
#include "check.h"
#include "engine/captioner.h"
#include "engine/word-fixes.h"
#include "engine/words.h"

#include <cctype>
#include <deque>
#include <string>
#include <vector>

using namespace nc;

static const std::vector<WordFixes::Fix> NVIDIA = {{"in video", "Nvidia"}, {"and video", "Nvidia"}};

static std::string heard(const WordFixes &f, const char *raw)
{
	return to_utf8(f.heard(from_utf8(raw)));
}

static std::string spelled(const WordFixes &f, const char *text)
{
	std::string out;
	for (const u32 &w : f.spelled(split(from_utf8(text))))
		out += (out.empty() ? "" : "|") + to_utf8(w);
	return out;
}

// The app's StrippedRecognizer: each block with sound adds the script's next piece to the text.
class ScriptRecognizer : public Recognizer {
public:
	explicit ScriptRecognizer(std::vector<std::string> script) : script_(script.begin(), script.end()) {}
	struct S : Stream {
		std::string text;
		bool ready = false;
	};
	std::unique_ptr<Stream> create_stream() override { return std::make_unique<S>(); }
	void accept(Stream &s, const float *x, size_t n) override
	{
		auto &f = static_cast<S &>(s);
		bool any = false;
		for (size_t i = 0; i < n && !any; i++)
			any = x[i] != 0;
		if (any && !script_.empty()) {
			f.text += script_.front();
			script_.pop_front();
		}
		f.ready = true;
	}
	bool is_ready(Stream &s) override { return static_cast<S &>(s).ready; }
	void decode(Stream &s) override { static_cast<S &>(s).ready = false; }
	u32 result(Stream &s) override { return strip(from_utf8(static_cast<S &>(s).text)); }
	void reset(Stream &s) override { static_cast<S &>(s).text.clear(); }
	bool rewrites() const override { return false; }

private:
	std::deque<std::string> script_;
};

// The app's FakePunct: a capital first and a full stop. comma_after_mac: also writes "mac" as "Mac," (what the
// real model did with "mac os" in the demo video).
class FakePunct : public Punctuation {
public:
	bool comma_after_mac = false;
	bool add(const std::string &text, std::string &out) override
	{
		out = text;
		if (comma_after_mac)
			for (size_t p = out.find("mac "); p != std::string::npos; p = out.find("mac ", p + 1))
				if (p == 0 || out[p - 1] == ' ')
					out.replace(p, 4, "Mac, ");
		if (!out.empty())
			out[0] = (char)toupper((unsigned char)out[0]);
		out += ".";
		return true;
	}
};

struct Run {
	std::vector<std::string> updates, lines;
	ScriptRecognizer rec;
	FakePunct punct;
	Captioner cap;
	Run(std::vector<std::string> script, const std::vector<WordFixes::Fix> &fixes = {}, bool comma = false)
		: rec(std::move(script)),
		  cap(
			  &rec, &punct, false, [this](const u32 &t) { updates.push_back(to_utf8(t)); },
			  [this](double, const u32 &t) { lines.push_back(to_utf8(t)); })
	{
		punct.comma_after_mac = comma;
		cap.set_fixes(WordFixes(fixes));
	}
	void speak(int blocks) // 100 ms blocks with sound
	{
		std::vector<int16_t> b(1600, 1000);
		for (int i = 0; i < blocks; i++)
			cap.feed(b.data(), b.size());
	}
	void quiet(int blocks)
	{
		std::vector<int16_t> b(1600, 0);
		for (int i = 0; i < blocks; i++)
			cap.feed(b.data(), b.size());
	}
	std::string last() const { return updates.empty() ? "" : updates.back(); }
	std::string transcript()
	{
		cap.finish();
		std::string out;
		for (auto &l : lines)
			out += (out.empty() ? "" : "\n") + l;
		return out;
	}
};

static bool ends_with(const std::string &s, const std::string &end)
{
	return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
}

int main()
{
	{ // a misheard phrase is replaced only as whole words
		WordFixes f(NVIDIA);
		CHECK_EQ(heard(f, "i bought an in video card"), "i bought an nvidia card");
		CHECK_EQ(heard(f, "and video is faster"), "nvidia is faster");
		CHECK_EQ(heard(f, "clips in videos"), "clips in videos"); // "videos" is another word
		CHECK_EQ(heard(f, "within video"), "within video");
	}
	{ // spelling keeps punctuation and possessives
		WordFixes f({{"", "NVIDIA"}, {"", "KDE Plasma"}});
		CHECK_EQ(spelled(f, "I like nvidia. \"Nvidia's\" drivers, kde plasma!"),
			 "I|like|NVIDIA.|\"NVIDIA's\"|drivers,|KDE|Plasma!");
	}
	{ // a fix never repeats words that are already right
		WordFixes f({{"visual studio", "Visual Studio Code"}});
		CHECK_EQ(heard(f, "open visual studio code"), "open visual studio code");
		CHECK_EQ(heard(f, "open visual studio now"), "open visual studio code now");
	}
	{ // empty fixes are ignored
		CHECK(!WordFixes({{"something", "  "}}));
		CHECK(!WordFixes());
	}
	{ // a Chinese fix is found inside running text
		WordFixes f({{"平果", "苹果"}, {"", "NowCaption"}});
		CHECK_EQ(to_utf8(unspaced(f.heard(spaced(from_utf8("我喜欢平果，你呢"))))), "我喜欢苹果，你呢");
		std::vector<u32> w = f.spelled(units(from_utf8("nowcaption，好")));
		CHECK(w.size() == 2 && to_utf8(w[0]) == "NowCaption，" && to_utf8(w[1]) == "好");
	}
	{ // a Latin word a language pack writes in capitals is fixed too, also run on with Japanese
		WordFixes f({{"OB", "OBS"}, {"ナウキャプション", "NowCaption"}});
		CHECK_EQ(to_utf8(unspaced(f.heard(spaced(from_utf8("ナウキャプションっていうOBのプラグイン"))), true)),
			 "nowcaptionっていうobsのプラグイン");
		CHECK_EQ(heard(f, "the OB plugin"), "the obs plugin");
	}
	{ // a Japanese fix is found inside running text too, kana and kanji alike
		WordFixes f({{"てんき", "天気"}, {"", "NowCaption"}});
		CHECK_EQ(to_utf8(unspaced(f.heard(spaced(from_utf8("今日はいいてんきですね。"))))),
			 "今日はいい天気ですね。");
		std::vector<u32> w = f.spelled(units(from_utf8("nowcaptionを使う。")));
		CHECK(w.size() == 4 && to_utf8(w[0]) == "NowCaption" && to_utf8(w[3]) == "う。");
	}
	{ // Hindi is written in Devanagari with spaces between words, so it is split like English (the app's
		// DevanagariTests); its danda is punctuation, as . is
		CHECK(has_devanagari(from_utf8("मैं ठीक हूँ, धन्यवाद। YouTube 10")));
		CHECK(!has_devanagari(from_utf8("Hello 10 国 سلام")));
		CHECK(!has_cjk(from_utf8("मैं ठीक हूँ")));
		std::vector<u32> w = units(from_utf8("मैं ठीक हूँ"));
		CHECK(w.size() == 3 && to_utf8(w[0]) == "मैं" && to_utf8(w[1]) == "ठीक" && to_utf8(w[2]) == "हूँ");
		WordFixes::Core c = WordFixes::core(from_utf8("हूँ।"));
		CHECK(c.before.empty() && to_utf8(c.word) == "हूँ" && to_utf8(c.after) == "।");
		CHECK(to_utf8(WordFixes::core(from_utf8("ठीक॥")).after) == "॥");
		// so a fix or a spelling is found with a danda straight after the word, and only as a whole word
		WordFixes f({{"यू ट्यूब", "YouTube"}, {"", "OBS"}});
		CHECK_EQ(heard(f, "मैं यू ट्यूब देखता हूँ।"), "मैं youtube देखता हूँ।");
		CHECK_EQ(heard(f, "वह यू ट्यूबर है"), "वह यू ट्यूबर है");
		CHECK_EQ(spelled(f, "मैंने obs। देखा"), "मैंने|OBS।|देखा");
	}
	{ // Japanese in the Captioner, as its pack writes it (kanji and kana, its own marks, no punctuation model):
		// shown without spaces, a fix applied, the lines made final kept as written
		std::vector<std::string> updates, lines;
		ScriptRecognizer rec(
			{"今日は", "、", "いいてんき", "ですね", "。", "人々が", "コーヒーを", "飲む", "？"});
		Captioner cap(
			&rec, nullptr, true, [&](const u32 &t) { updates.push_back(to_utf8(t)); },
			[&](double, const u32 &t) { lines.push_back(to_utf8(t)); });
		cap.set_fixes(WordFixes({{"てんき", "天気"}}));
		std::vector<int16_t> sound(1600, 1000), quiet(1600, 0);
		for (int i = 0; i < 9; i++)
			cap.feed(sound.data(), sound.size());
		CHECK(!updates.empty());
		CHECK_EQ(updates.empty() ? "" : to_utf8(unspaced(from_utf8(updates.back()))),
			 "今日は、いい天気ですね。人々がコーヒーを飲む？");
		for (int i = 0; i < 12; i++)
			cap.feed(quiet.data(), quiet.size());
		cap.finish();
		std::string all;
		for (auto &l : lines)
			all += l;
		CHECK_EQ(all, "今日は、いい天気ですね。人々がコーヒーを飲む？");
	}
	{ // Japanese lines run Latin words and digits on with the characters around them (tight), as people write it;
		// without tight (Chinese), a space either side
		for (bool tight : {true, false}) {
			std::vector<std::string> updates, lines;
			ScriptRecognizer rec({"10月1日に", "Tシャツを", "YouTubeで", "買った", "。"});
			Captioner cap(
				&rec, nullptr, true, [&](const u32 &t) { updates.push_back(to_utf8(t)); },
				[&](double, const u32 &t) { lines.push_back(to_utf8(t)); }, nullptr, true, tight);
			std::vector<int16_t> sound(1600, 1000), quiet(1600, 0);
			for (int i = 0; i < 5; i++)
				cap.feed(sound.data(), sound.size());
			for (int i = 0; i < 12; i++)
				cap.feed(quiet.data(), quiet.size());
			cap.finish();
			std::string all;
			for (auto &l : lines)
				all += l;
			CHECK_EQ(all, tight ? "10月1日にTシャツをYouTubeで買った。"
					    : "10 月 1 日に T シャツを YouTube で買った。");
			CHECK_EQ(to_utf8(cap.raw_text()), tight ? "10月1日にTシャツをYouTubeで買った。"
								: "10 月 1 日に T シャツを YouTube で買った。");
		}
	}
	{ // the demo video's captions: "Mac, OS" and "Obstudio" (and OBS in lower case) written right
		std::vector<WordFixes::Fix> demo = {{"mac os", "macOS"}, {"obstudio", "OBS Studio"}, {"", "OBS"}};
		WordFixes f(demo);
		CHECK_EQ(heard(f, "it works on windows mac os and linux with obstudio"),
			 "it works on windows macos and linux with obs studio");
		CHECK_EQ(spelled(f, "It works on Windows, Macos and Linux with Obs Studio. Add it in obs!"),
			 "It|works|on|Windows,|macOS|and|Linux|with|OBS|Studio.|Add|it|in|OBS!");
		// in the Captioner, with a punctuation model that writes "mac" as "Mac,": the fix comes first
		Run without({"it", " works", " on", " mac", " os", " with", " obstudio"}, {}, true);
		without.speak(7);
		CHECK_EQ(without.last(), "It works on Mac, os with obstudio.");
		Run with({"it", " works", " on", " mac", " os", " with", " obstudio"}, demo, true);
		with.speak(7);
		CHECK_EQ(with.last(), "It works on macOS with OBS Studio.");
		CHECK(ends_with(with.transcript(), "It works on macOS with OBS Studio."));
	}
	{ // captions and the lines made final show the fix
		Run run({"i", " bought", " an", " in", " video", " card"}, NVIDIA);
		run.speak(6);
		run.quiet(12);
		CHECK(run.last().find("Nvidia card") != std::string::npos);
		CHECK(ends_with(run.transcript(), "I bought an Nvidia card."));
	}
	{ // words still being spoken are fixed too
		Run run({"the", " in", " video"}, NVIDIA);
		run.speak(3);
		CHECK_EQ(run.last(), "The Nvidia.");
		CHECK(ends_with(run.transcript(), "The Nvidia."));
	}
	{ // a new list applies to the live passage
		Run run({"my", " nvidia"});
		run.speak(2);
		CHECK_EQ(run.last(), "My nvidia.");
		run.cap.set_fixes(WordFixes({{"", "NVIDIA"}}));
		CHECK_EQ(run.last(), "My NVIDIA.");
	}
	{ // without a list nothing changes
		Run run({"i", " bought", " an", " in", " video", " card"});
		run.speak(6);
		run.quiet(12);
		CHECK(ends_with(run.transcript(), "I bought an in video card."));
	}
	{ // word fixes as a filter keeps them: one a line; a line that cannot be read is left out and counted
		int bad = -1;
		auto fixes = parse_word_fixes("obstudio -> OBS Studio\n  NVIDIA  \n\nmac os → macOS\nkde=>KDE\n"
					      "-> spelled\nnothing ->\na -> b -> c\n",
					      &bad);
		CHECK(bad == 2 && fixes.size() == 5);
		CHECK(fixes[0] == WordFixes::Fix("obstudio", "OBS Studio") && fixes[1] == WordFixes::Fix("", "NVIDIA"));
		CHECK(fixes[2] == WordFixes::Fix("mac os", "macOS") && fixes[3] == WordFixes::Fix("kde", "KDE"));
		CHECK(fixes[4] == WordFixes::Fix("", "spelled"));
		CHECK(parse_word_fixes("", &bad).empty() && bad == 0);
	}
	return check_report("words");
}
