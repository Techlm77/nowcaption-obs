// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of audio/input-buffer and audio/caption-worker: sound from OBS's audio thread reaches the Captioner,
// the language's models load (or the filter says what to download), silence is fed when the sound stops, and where
// the sound is cut (the source was muted) the line ends and nothing of it is left for what comes after.
#include "check.h"
#include "audio/caption-worker.h"

#include <atomic>
#include <chrono>
#include <thread>

using namespace nc;

static double now_s()
{
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Hears a word as soon as it has decoded a second of sound (warm-up included), and counts the sound it took.
class CountingRecognizer : public Recognizer {
public:
	struct S : Stream {
		size_t accepted = 0, decoded = 0;
	};
	std::unique_ptr<Stream> create_stream() override { return std::make_unique<S>(); }
	void accept(Stream &s, const float *, size_t n) override
	{
		static_cast<S &>(s).accepted += n;
		total += n;
	}
	bool is_ready(Stream &s) override { return static_cast<S &>(s).accepted >= static_cast<S &>(s).decoded + 1280; }
	void decode(Stream &s) override { static_cast<S &>(s).decoded += 1280; }
	u32 result(Stream &s) override { return static_cast<S &>(s).decoded >= 16000 ? U"hello" : U""; }
	void reset(Stream &) override {}
	bool rewrites() const override { return false; }
	static std::atomic<size_t> total;
};
std::atomic<size_t> CountingRecognizer::total{0};

// A word for each stream as soon as it has heard anything, and the sound of every stream.
class RememberingRecognizer : public Recognizer {
public:
	struct S : Stream {
		size_t id = 0, decoded = 0;
	};
	std::unique_ptr<Stream> create_stream() override
	{
		auto s = std::make_unique<S>();
		s->id = streams.size();
		streams.emplace_back();
		return s;
	}
	void accept(Stream &s, const float *samples, size_t n) override
	{
		auto &sound = streams[static_cast<S &>(s).id];
		sound.insert(sound.end(), samples, samples + n);
	}
	bool is_ready(Stream &s) override
	{
		auto &t = static_cast<S &>(s);
		return streams[t.id].size() >= t.decoded + 1280;
	}
	void decode(Stream &s) override { static_cast<S &>(s).decoded += 1280; }
	u32 result(Stream &s) override
	{
		auto &t = static_cast<S &>(s);
		return t.decoded <= 15360 ? U"" : t.id == 0 ? U"before" : U"after";
	}
	void reset(Stream &) override {}
	bool rewrites() const override { return false; }
	static std::vector<std::vector<float>> streams;
};
std::vector<std::vector<float>> RememberingRecognizer::streams;

class FakeModels : public ModelSource {
public:
	std::atomic<bool> have{false}, remember{false};
	std::atomic<uint64_t> gen{0};
	bool installed(const std::string &) override { return have; }
	bool load(const std::string &, LoadedModels &out, std::string *) override
	{
		if (remember)
			out.recognizer = std::make_unique<RememberingRecognizer>();
		else
			out.recognizer = std::make_unique<CountingRecognizer>();
		return true;
	}
	uint64_t generation() override { return gen; }
};

class Sink : public CaptionSink {
public:
	std::atomic<int> ready{0}, needs{0}, ticks{0};
	std::string passage;
	std::mutex m;
	void on_passage(const std::string &p, double) override
	{
		std::lock_guard<std::mutex> lock(m);
		passage = p;
	}
	void on_line(double, const std::string &) override {}
	void on_status(WorkerStatus s, const std::string &) override
	{
		if (s == WorkerStatus::Ready)
			ready++;
		if (s == WorkerStatus::NeedsDownload)
			needs++;
	}
	void on_tick(double) override { ticks++; }
	std::string get()
	{
		std::lock_guard<std::mutex> lock(m);
		return passage;
	}
};

class Passthrough : public Resampler {
public:
	void process(const float *s, size_t n, std::vector<float> &out) override { out.insert(out.end(), s, s + n); }
};

// Keeps the last sample, as a resampler's filter keeps some sound, and gives it before the next.
class KeepingResampler : public Resampler {
public:
	void process(const float *s, size_t n, std::vector<float> &out) override
	{
		if (kept_)
			out.push_back(last_);
		out.insert(out.end(), s, s + n - 1);
		last_ = s[n - 1];
		kept_ = true;
	}

private:
	float last_ = 0;
	bool kept_ = false;
};

static void wait_for(const std::function<bool()> &done, double seconds)
{
	double end = now_s() + seconds;
	while (!done() && now_s() < end)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

int main()
{
	{ // the buffer mixes channels down and keeps at most MAX_SECONDS
		InputBuffer b;
		float l[4] = {1, 1, 1, 1}, r[4] = {0, 0, 0, 0};
		const float *planes[2] = {l, r};
		b.push(planes, 2, 4, 16000, 1.0);
		InputBuffer::Taken t = b.take(0);
		CHECK(t.samples.size() == 4 && t.samples[0] == 0.5f && t.rate == 16000 && t.last_push == 1.0);
		std::vector<float> big(16000 * 11, 0.1f);
		const float *one[1] = {big.data()};
		b.push(one, 1, big.size(), 16000, 2.0);
		t = b.take(0);
		CHECK(t.samples.size() == 160000 && t.dropped);
	}
	FakeModels models;
	Sink sink;
	InputBuffer input;
	CaptionWorker worker(models, sink, input, [](uint32_t) { return std::make_unique<Passthrough>(); }, now_s);
	worker.set_language("xx");
	worker.start();
	wait_for([&] { return sink.needs > 0; }, 2);
	CHECK(sink.needs == 1); // not installed: the filter says to download it
	models.have = true;
	models.gen++; // installed now: the worker loads it
	wait_for([&] { return sink.ready > 0; }, 2);
	CHECK(sink.ready == 1);
	std::vector<float> sound(1600, 0.2f); // 0.1 s blocks, as OBS hands them over
	const float *planes[1] = {sound.data()};
	for (int i = 0; i < 5; i++)
		input.push(planes, 1, sound.size(), 16000, now_s());
	wait_for([&] { return sink.get() == "Hello"; }, 2);
	CHECK_EQ(sink.get(), "Hello");
	size_t before = CountingRecognizer::total;
	std::this_thread::sleep_for(std::chrono::milliseconds(800)); // no sound now: silence is fed in real time
	CHECK(CountingRecognizer::total > before + 16000 / 4);
	CHECK(sink.ticks > 10);
	std::atomic<bool> ran{false};
	worker.post([&](Captioner *c) { ran = c != nullptr; });
	wait_for([&] { return ran.load(); }, 1);
	CHECK(ran);
	worker.stop();
	{ // the sound cut in the middle of a block
		FakeModels remembering;
		remembering.have = remembering.remember = true;
		Sink s;
		InputBuffer in;
		CaptionWorker w(
			remembering, s, in, [](uint32_t) { return std::make_unique<KeepingResampler>(); }, now_s);
		w.start();
		std::vector<float> a(1000, 0.25f), b(1000, 0.5f);
		const float *pa[1] = {a.data()}, *pb[1] = {b.data()};
		in.push(pa, 1, a.size(), 16000, now_s());
		in.cut();
		wait_for([&] { return s.get() == "Before"; }, 2);
		CHECK_EQ(s.get(), "Before"); // the last words come at the mute, not after the unmute
		std::this_thread::sleep_for(std::chrono::milliseconds(600));
		std::atomic<size_t> made{0}, sound{0};
		w.post([&](Captioner *) {
			made = RememberingRecognizer::streams.size();
			sound = RememberingRecognizer::streams.back().size();
		});
		wait_for([&] { return sound > 0; }, 2);
		CHECK(made == 2 && sound == 15360); // a new stream, warmed up, and no silence fed since
		in.push(pb, 1, b.size(), 16000, now_s());
		wait_for([&] { return s.get() == "Before after"; }, 2);
		CHECK_EQ(s.get(), "Before after");
		w.stop();
		auto &streams = RememberingRecognizer::streams;
		bool old = false; // the new stream heard nothing of the sound before the cut
		for (float v : streams[1])
			old = old || v == 0.25f;
		CHECK(!old);
		CHECK(streams[1].size() > 15360 &&
		      streams[1][15360] == 0.5f); // and the sound after it from its first sample
	}
	return check_report("caption-worker");
}
