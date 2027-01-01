// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of engine/captioner with a scripted recogniser: line ends at pauses, the restart after digital silence,
// late marks of a cased model, the overlap fix, the source muted, and final lines. (tests/tools/replay_record.py and
// `nowcaption-cli replay` check the port against the desktop app call for call, on real models.)
#include "check.h"
#include "engine/captioner.h"

#include <functional>
#include <vector>

using namespace nc;

// A recogniser whose text is a function of its stream and how much sound that stream has decoded.
class FakeRecognizer : public Recognizer {
public:
	using Script = std::function<std::string(int stream, double decoded_s)>;
	explicit FakeRecognizer(Script s) : script_(std::move(s)) {}
	struct FakeStream : Stream {
		int id;
		size_t accepted = 0, decoded = 0;
	};
	std::unique_ptr<Stream> create_stream() override
	{
		auto s = std::make_unique<FakeStream>();
		s->id = made++;
		return s;
	}
	void accept(Stream &s, const float *, size_t n) override { static_cast<FakeStream &>(s).accepted += n; }
	bool is_ready(Stream &s) override
	{
		auto &f = static_cast<FakeStream &>(s);
		return f.accepted >= f.decoded + 1280;
	}
	void decode(Stream &s) override { static_cast<FakeStream &>(s).decoded += 1280; }
	u32 result(Stream &s) override
	{
		auto &f = static_cast<FakeStream &>(s);
		return from_utf8(script_(f.id, (double)f.decoded / 16000));
	}
	void reset(Stream &s) override
	{
		auto &f = static_cast<FakeStream &>(s);
		f.accepted = f.decoded = 0;
		resets++;
	}
	bool rewrites() const override { return false; }
	int made = 0, resets = 0;

private:
	Script script_;
};

class FakePunctuation : public Punctuation {
public:
	bool add(const std::string &text, std::string &out) override
	{
		out = text;
		if (!out.empty())
			out[0] = (char)toupper(out[0]);
		out += ".";
		calls++;
		return true;
	}
	int calls = 0;
};

struct Run {
	std::vector<std::string> passages;
	std::vector<std::string> lines;
	double clock = 0;
	Captioner cap;
	Run(Recognizer &r, Punctuation *p, bool cased)
		: cap(
			  &r, p, cased, [this](const u32 &t) { passages.push_back(to_utf8(t)); },
			  [this](double, const u32 &t) { lines.push_back(to_utf8(t)); }, [this] { return clock; })
	{
	}
	void feed(double seconds, int16_t value)
	{
		std::vector<int16_t> block(640, value);
		for (int i = 0; i < (int)(seconds * 25); i++) {
			cap.feed(block.data(), block.size());
			clock += 0.04;
		}
	}
	std::string last() const { return passages.empty() ? "" : passages.back(); }
};

int main()
{
	const double W = Captioner::WARMUP_S;
	{ // words, then sound with no new words: a line ends after 0.8 s; the passage is punctuated
		FakeRecognizer rec(
			[W](int, double t) { return t > W + 0.5 ? (t > W + 0.8 ? "hello world" : "hello") : ""; });
		FakePunctuation punct;
		Run run(rec, &punct, false);
		run.feed(1.0, 1000);
		CHECK_EQ(run.last(), "Hello world.");
		CHECK(run.cap.count() == 0);
		run.feed(1.0, 3); // quiet, but not digital silence
		CHECK(run.cap.count() == 1);
		CHECK(rec.made == 1);
		run.cap.finish(); // every line final
		CHECK(run.lines.size() == 1 && run.lines[0] == "Hello world.");
	}
	{ // digital silence: flushed, then a new stream, warmed up (the silence-restart fix)
		FakeRecognizer rec([W](int s, double t) { return s == 0 && t > W + 0.3 ? "one two" : ""; });
		Run run(rec, nullptr, false);
		run.feed(1.0, 1000);
		run.feed(2.0, 0);
		CHECK(run.cap.count() == 1);
		CHECK(rec.made == 2);
		CHECK_EQ(run.last(), "One two"); // sentence case without a punctuation model
	}
	{ // a cased model's full stop that came with the next sentence goes back to the line it ends
		FakeRecognizer rec([W](int, double t) {
			return t > W + 2.2 ? "hola . que tal" : t > W + 0.3 ? "hola" : "";
		});
		Run run(rec, nullptr, true);
		run.feed(1.5, 1000);
		run.feed(1.5, 1000);
		CHECK_EQ(run.last(), "hola. que tal");
	}
	{ // the same with Persian's question mark (the app's test_a_late_persian_question_mark_goes_back_to_the_end_of_its_line)
		FakeRecognizer rec([W](int, double t) {
			return t > W + 2.2 ? "حال شما چطور است ؟ خوبم." : t > W + 0.3 ? "حال شما چطور است" : "";
		});
		Run run(rec, nullptr, true);
		run.feed(1.0, 1000);
		run.feed(
			1.5,
			3); // quiet (not loud for long without new words, which the overlap fix would take for two voices)
		CHECK(run.cap.count() == 1);
		run.feed(0.5, 1000);
		CHECK_EQ(run.last(), "حال شما چطور است؟ خوبم.");
		run.feed(1.0, 3);
		run.cap.finish();
		CHECK(run.lines.size() == 2 && run.lines[0] == "حال شما چطور است؟" && run.lines[1] == "خوبم.");
	}
	{ // and with Hindi's full stop, the danda (the app's test_a_late_hindi_danda_goes_back_to_the_end_of_its_line)
		FakeRecognizer rec([W](int, double t) {
			return t > W + 2.2 ? "मैं ठीक हूँ । धन्यवाद।" : t > W + 0.3 ? "मैं ठीक हूँ" : "";
		});
		Run run(rec, nullptr, true);
		run.feed(1.0, 1000);
		run.feed(1.5, 3); // quiet
		CHECK(run.cap.count() == 1);
		run.feed(0.5, 1000);
		CHECK_EQ(run.last(), "मैं ठीक हूँ। धन्यवाद।");
		run.feed(1.0, 3);
		run.cap.finish();
		CHECK(run.lines.size() == 2 && run.lines[0] == "मैं ठीक हूँ।" && run.lines[1] == "धन्यवाद।");
	}
	{ // two voices: the stream stops giving words in loud sound; a fresh stream hears them (the overlap fix)
		FakeRecognizer rec([W](int s, double t) {
			if (s > 0)
				return std::string("rescued words");
			return std::string(t > W + 0.6 ? "a b c" : t > W + 0.4 ? "a b" : t > W + 0.2 ? "a" : "");
		});
		Run run(rec, nullptr, false);
		run.feed(4.0, 3000);
		CHECK(run.cap.unstuck() == 1);
		CHECK(run.last().find("rescued words") != std::string::npos);
		CHECK(run.last().find("A b c") == 0); // the words before it are a line of their own
	}
	{ // the source muted in mid-sentence: the words on their way come out and end their line, and a new stream waits
		FakeRecognizer rec([W](int s, double t) {
			if (s > 0)
				return std::string(t > W + 0.3 ? "after" : "");
			return std::string(t > W + 1.3 ? "before the mute" : t > W + 0.3 ? "before the" : "");
		});
		Run run(rec, nullptr, false);
		run.feed(1.0, 1000);
		CHECK_EQ(run.last(), "Before the");
		run.cap.cut();
		CHECK_EQ(run.last(), "Before the mute"); // the model's lookahead
		CHECK(run.cap.count() == 1 && !run.cap.has_partial());
		CHECK(rec.made == 2);
		run.cap.cut(); // muted again with nothing said: the new stream is still new
		CHECK(rec.made == 2);
		run.feed(0.6, 1000);
		CHECK_EQ(run.last(), "Before the mute after");
		CHECK(run.cap.count() == 1 && run.cap.has_partial()); // a line of its own
		run.cap.finish();
		CHECK(run.lines.size() == 2 && run.lines[0] == "Before the mute" && run.lines[1] == "after");
	}
	{ // muted before anything was said, and after silence that had already ended the line: nothing to do
		FakeRecognizer rec([W](int s, double t) { return s == 0 && t > W + 0.3 ? "one two" : ""; });
		Run run(rec, nullptr, false);
		run.cap.cut();
		CHECK(rec.made == 1 && run.passages.empty());
		run.feed(1.0, 1000);
		run.feed(2.0, 0);
		CHECK(rec.made == 2);
		run.cap.cut();
		CHECK(rec.made == 2 && run.cap.count() == 1);
		CHECK_EQ(run.last(), "One two");
	}
	{ // the overlap fix hears the last seconds again: not those from before a mute
		FakeRecognizer rec([W](int s, double t) {
			if (s == 0)
				return std::string(t > W + 0.6   ? "a b c"
						   : t > W + 0.4 ? "a b"
						   : t > W + 0.2 ? "a"
								 : "");
			return std::string(s > 1 ? "heard again" : "");
		});
		Run run(rec, nullptr, false);
		run.feed(1.0, 3000);
		run.cap.cut();
		run.feed(4.0, 3000);
		CHECK(run.cap.unstuck() == 0);
		CHECK_EQ(run.last(), "A b c");
	}
	{ // a line longer than 160 characters is cut at its last word that fits
		std::string many;
		for (int i = 0; i < 40; i++)
			many += (many.empty() ? "" : " ") + std::string("word");
		FakeRecognizer rec([W, many](int, double t) { return t > W + 0.2 ? many : std::string(""); });
		Run run(rec, nullptr, false);
		run.feed(0.6, 1000);
		CHECK(run.cap.count() == 1);
	}
	return check_report("captioner");
}
