// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the NowCaption filter (src/obs/filter.cpp, as the plugin has it) on a source of OBS's own
// library, with no OBS window, no plugins, no sound devices and no speech model: what is captioned while the source
// is silenced in each way OBS has or is not on air, and when the filter is turned off, moved, or swapped behind its
// back.
//
// The "speech" is a level: the source plays 0.1 for the word "one", 0.2 for "two"... and the recogniser here turns
// levels back into words, a little late, as a speech model does. It also keeps the loudest level it was ever given,
// so a test sees sound that should not have reached it even if no word came of it.
//
//   test-obs-filter
//   test-obs-filter speech SPEECH.wav MODELS_DIR OUT.txt
//       The real English model instead, on a recording (16 kHz mono) that is never muted. OUT.txt: a fingerprint of
//       every block of sound the model was given and the text after it, then the captions. Two builds of the plugin
//       that hear the same write the same file.
// OBS's library opens the X server for its hotkeys: on Linux run it under xvfb-run (ctest does).
#include "../unit/check.h"

#include "obs/plugin.h"
#include "outputs/caption-feed.h"
#include "packs/languages.h"
#include "packs/models.h"
#include "util/files.h"

#include <util/platform.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <functional>
#include <thread>

using namespace nc;

static const uint32_t RATE = 48000;
static const size_t PACKET = 480; // 10 ms
static const char *WORDS[] = {"", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"};

// ---- what src/obs/plugin-main.cpp gives the filter in the plugin

extern "C" const char *obs_module_text(const char *key)
{
	return key;
}
extern "C" obs_module_t *obs_current_module(void)
{
	return nullptr;
}
void filters_add(obs_source_t *) {}
void filters_remove(obs_source_t *) {}
void filters_refresh_properties() {}
double now_seconds()
{
	return (double)os_gettime_ns() / 1e9;
}

// ---- the recogniser

static std::atomic<float> loudest{0};

class LevelRecognizer : public Recognizer {
public:
	static constexpr size_t FRAME = 1280, LATE = 3; // 80 ms frames; a word comes 3 frames after it was heard
	struct S : Stream {
		std::vector<float> sound;
		size_t frames = 0;
		std::vector<int> levels; // of each frame: 0 for silence, or for a frame that is not one level throughout
	};
	std::unique_ptr<Stream> create_stream() override { return std::make_unique<S>(); }
	void accept(Stream &s, const float *samples, size_t n) override
	{
		auto &sound = static_cast<S &>(s).sound;
		sound.insert(sound.end(), samples, samples + n);
		for (size_t i = 0; i < n; i++)
			loudest = std::max(loudest.load(), samples[i]);
	}
	bool is_ready(Stream &s) override
	{
		auto &t = static_cast<S &>(s);
		return t.sound.size() >= (t.frames + 1) * FRAME;
	}
	void decode(Stream &s) override
	{
		auto &t = static_cast<S &>(s);
		const float *f = t.sound.data() + t.frames * FRAME;
		int level = (int)std::lround(f[0] * 10);
		for (size_t i = 0; i < FRAME && level; i++)
			if (std::fabs(f[i] - (float)level / 10) > 0.01f)
				level = 0;
		t.levels.push_back(level);
		t.frames++;
	}
	u32 result(Stream &s) override
	{
		auto &levels = static_cast<S &>(s).levels;
		std::string text;
		int last = 0;
		for (size_t i = 0; i + LATE < levels.size(); i++) {
			if (levels[i] && levels[i] != last)
				text += (text.empty() ? "" : " ") + std::string(WORDS[levels[i]]);
			last = levels[i] ? levels[i] : last;
		}
		return from_utf8(text);
	}
	void reset(Stream &s) override { static_cast<S &>(s) = S(); }
	bool rewrites() const override { return false; }
};

// The real model, writing down what it is given and what it says.
static std::vector<std::string> heard;

class WritingRecognizer : public Recognizer {
public:
	explicit WritingRecognizer(std::unique_ptr<Recognizer> r) : r_(std::move(r)) {}
	std::unique_ptr<Stream> create_stream() override
	{
		heard.push_back("stream");
		return r_->create_stream();
	}
	void accept(Stream &s, const float *samples, size_t n) override
	{
		uint64_t h = 1469598103934665603ull; // FNV-1a over the samples' bytes
		const unsigned char *b = (const unsigned char *)samples;
		bool any = false;
		for (size_t i = 0; i < n * sizeof(float); i++) {
			h = (h ^ b[i]) * 1099511628211ull;
			any = any || b[i];
		}
		char line[80];
		snprintf(line, sizeof(line), "sound %zu %016llx%s", n, (unsigned long long)h, any ? "" : " silence");
		heard.push_back(line);
		r_->accept(s, samples, n);
	}
	bool is_ready(Stream &s) override { return r_->is_ready(s); }
	void decode(Stream &s) override { r_->decode(s); }
	u32 result(Stream &s) override
	{
		u32 text = r_->result(s);
		heard.push_back("text " + to_utf8(text));
		return text;
	}
	void reset(Stream &s) override
	{
		heard.push_back("reset");
		r_->reset(s);
	}
	bool rewrites() const override { return r_->rewrites(); }

private:
	std::unique_ptr<Recognizer> r_;
};

// ---- the plugin's Languages, with these recognisers (packs/languages.cpp is left out of this program: nothing in it
// is needed once these are here)

static std::string real_models;

Languages &Languages::get()
{
	static Languages l;
	return l;
}
bool Languages::installed(const std::string &)
{
	return true;
}
bool Languages::load(const std::string &, LoadedModels &out, std::string *error)
{
	if (real_models.empty()) {
		out.recognizer = std::make_unique<LevelRecognizer>();
		return true;
	}
	auto r = load_recognizer(english_model(real_models), error);
	if (!r)
		return false;
	out.recognizer = std::make_unique<WritingRecognizer>(std::move(r));
	out.punctuation = load_punctuation(english_punct_model(real_models), english_punct_vocab(real_models), nullptr);
	return true;
}
std::string Languages::title(const std::string &code)
{
	return code;
}
std::vector<LanguageChoice> Languages::choices()
{
	return {};
}
LanguageState Languages::state(const std::string &)
{
	return {LanguageState::Ready};
}
void Languages::download(const std::string &) {}
void Languages::cancel() {}
void Languages::check_for_new() {}

// ---- OBS

static void sleep_s(double s)
{
	std::this_thread::sleep_for(std::chrono::duration<double>(s));
}

static bool wait_for(const std::function<bool()> &done, double seconds = 5)
{
	for (double end = now_seconds() + seconds; now_seconds() < end; sleep_s(0.01))
		if (done())
			return true;
	return done();
}

// An audio source that plays what the test says, with a NowCaption filter on it, in the program.
class Microphone {
public:
	explicit Microphone(const char *name, bool with_filter = true)
		: source(obs_source_create("test_microphone", name, nullptr, nullptr))
	{
		obs_source_inc_active(source);
		if (with_filter)
			add_filter();
	}
	~Microphone()
	{
		obs_source_dec_active(source);
		obs_source_release(filter);
		obs_source_release(source);
	}
	void add_filter()
	{
		obs_data_t *settings = obs_data_create();
		obs_data_set_string(settings, "language", "en");
		filter = obs_source_create(NOWCAPTION_FILTER_ID, "NowCaption", settings, nullptr);
		obs_data_release(settings);
		obs_source_filter_add(source, filter);
	}
	void play(const float *stereo[2], size_t frames)
	{
		struct obs_source_audio a = {};
		a.data[0] = (const uint8_t *)stereo[0];
		a.data[1] = (const uint8_t *)stereo[1];
		a.frames = (uint32_t)frames;
		a.speakers = SPEAKERS_STEREO;
		a.format = AUDIO_FORMAT_FLOAT_PLANAR;
		a.samples_per_sec = RATE;
		a.timestamp = os_gettime_ns();
		obs_source_output_audio(source, &a);
	}
	// A level for some seconds, then a little silence. realtime: as fast as a microphone gives it.
	void say(int word, double seconds = 0.4, bool realtime = false)
	{
		std::vector<float> on(PACKET, (float)word / 10), off(PACKET, 0.0f);
		int packets = (int)(seconds * 100);
		for (int i = 0; i < packets + 10; i++) {
			const float *planes[2] = {i < packets ? on.data() : off.data(),
						  i < packets ? on.data() : off.data()};
			play(planes, PACKET);
			if (realtime)
				sleep_s(0.01);
		}
	}
	// The captions, lower case, without what the sentence case adds.
	std::string captions() const
	{
		auto feed = feeds::find(obs_source_get_uuid(source));
		std::string text = feed ? feed->snapshot().passage : "";
		for (char &c : text)
			c = (char)tolower(c);
		return text;
	}
	// The captions are this, and stay this.
	void expect(const std::string &want, int line) const
	{
		wait_for([&] { return captions() == want; }, 3);
		sleep_s(0.3);
		check_eq(captions(), want, __FILE__, line);
	}
	void press(const char *hotkey, bool pressed) const
	{
		struct Find {
			const Microphone *mic;
			const char *name;
			obs_hotkey_id id = OBS_INVALID_HOTKEY_ID;
		} find{this, hotkey};
		obs_enum_hotkeys(
			[](void *data, obs_hotkey_id id, obs_hotkey_t *key) {
				Find *f = (Find *)data;
				if (obs_hotkey_get_registerer_type(key) != OBS_HOTKEY_REGISTERER_SOURCE ||
				    strcmp(obs_hotkey_get_name(key), f->name) != 0)
					return true;
				auto *weak = (obs_weak_source_t *)obs_hotkey_get_registerer(key);
				if (obs_weak_source_references_source(weak, f->mic->source))
					f->id = id;
				return true;
			},
			&find);
		CHECK(find.id != OBS_INVALID_HOTKEY_ID);
		obs_hotkey_trigger_routed_callback(find.id, pressed);
	}

	obs_source_t *source, *filter = nullptr;
};
#define EXPECT(mic, want) (mic).expect((want), __LINE__)

// One way to silence a source: on(mic) then off(mic).
static void test_silenced(const char *what, const std::function<void(Microphone &)> &on,
			  const std::function<void(Microphone &)> &off)
{
	int failures = check_failures();
	loudest = 0;
	Microphone mic(what);
	mic.say(1);
	mic.say(2); // still on its way through the model when the source is silenced
	on(mic);
	EXPECT(mic, "one two"); // all that OBS put out, and it does not wait for the unmute
	mic.say(9);
	mic.say(8);
	EXPECT(mic, "one two");
	off(mic);
	mic.say(3);
	mic.say(4);
	mic.say(5);
	EXPECT(mic, "one two three four five"); // from its first word
	on(mic);
	off(mic); // and again, with nothing said in between
	mic.say(6);
	EXPECT(mic, "one two three four five six");
	CHECK(loudest < 0.7f); // the model was never given what was said while it was silenced
	printf("%s: %s\n", what, check_failures() == failures ? "ok" : "FAILED");
}

static void test_ways_to_silence()
{
	test_silenced(
		"mute button", [](Microphone &m) { obs_source_set_muted(m.source, true); },
		[](Microphone &m) { obs_source_set_muted(m.source, false); });
	test_silenced(
		"volume at zero", [](Microphone &m) { obs_source_set_volume(m.source, 0); },
		[](Microphone &m) { obs_source_set_volume(m.source, 1); });
	test_silenced( // -80 dB: OBS's mixer puts out silence from there down
		"volume near zero", [](Microphone &m) { obs_source_set_volume(m.source, 0.0001f); },
		[](Microphone &m) { obs_source_set_volume(m.source, 0.001f); });
	test_silenced(
		"push-to-mute",
		[](Microphone &m) {
			obs_source_enable_push_to_mute(m.source, true);
			m.press("libobs.push-to-mute", true);
		},
		[](Microphone &m) { m.press("libobs.push-to-mute", false); });
	test_silenced(
		"source off", [](Microphone &m) { obs_source_set_enabled(m.source, false); },
		[](Microphone &m) { obs_source_set_enabled(m.source, true); });
	test_silenced(
		"filter off", [](Microphone &m) { obs_source_set_enabled(m.filter, false); },
		[](Microphone &m) { obs_source_set_enabled(m.filter, true); });
	// hidden with the eye in its scene, or only in scenes that are not on air
	test_silenced(
		"not in the program", [](Microphone &m) { obs_source_dec_active(m.source); },
		[](Microphone &m) { obs_source_inc_active(m.source); });
}

static void test_push_to_talk()
{
	loudest = 0;
	Microphone mic("push-to-talk");
	obs_source_enable_push_to_talk(mic.source, true);
	mic.say(9); // not pressed yet: nothing, from the very first packet
	mic.say(8);
	EXPECT(mic, "");
	mic.press("libobs.push-to-talk", true);
	mic.say(1);
	mic.say(2);
	mic.press("libobs.push-to-talk", false);
	mic.say(9);
	EXPECT(mic, "one two");
	CHECK(loudest < 0.7f);
	// OBS keeps the microphone open for the delay after the key is let go: so does NowCaption
	obs_source_set_push_to_talk_delay(mic.source, 500);
	mic.press("libobs.push-to-talk", true);
	mic.say(3, 0.3, true);
	mic.press("libobs.push-to-talk", false);
	mic.say(4, 0.3, true); // ends at 0.4 s
	sleep_s(0.2);
	mic.say(9, 0.3, true);
	EXPECT(mic, "one two three four");
	CHECK(loudest < 0.7f);
}

// A source turned down low is still put out. One on none of the audio tracks is not muted: it is captioned, as it was
// before (docs/CAPTIONS.md offers it for captions of sound the viewers do not hear).
static void test_not_muted()
{
	Microphone mic("not muted");
	obs_source_set_volume(mic.source, 0.001f); // -60 dB
	mic.say(1);
	EXPECT(mic, "one");
	obs_source_set_volume(mic.source, 1);
	obs_source_set_audio_mixers(mic.source, 0);
	mic.say(2);
	EXPECT(mic, "one two");
}

// A source shown in another canvas than the program's, as vertical-video plugins have: on air wherever OBS takes its
// sources as active. Not in a preview, a projector or a view of a plugin's own: OBS mixes no sound from those, and they
// are where a source is before it goes on air.
static void test_other_canvases()
{
#if LIBOBS_API_VER >= MAKE_SEMANTIC_VERSION(31, 1, 0)
	loudest = 0;
	Microphone mic("other canvases");
	obs_canvas_t *vertical = obs_canvas_create("Vertical", nullptr, PROGRAM);
	obs_canvas_t *copy = obs_canvas_create("Copy", nullptr, DEVICE);
	obs_canvas_t *preview = obs_canvas_create("Preview", nullptr, PREVIEW);
	obs_view_t *view = obs_view_create();
	std::vector<float> on(PACKET, 0.1f);
	const float *planes[2] = {on.data(), on.data()};

	obs_canvas_set_channel(vertical, 0, mic.source);
	for (int i = 0; i < 66; i++) {
		if (i == 33) // it leaves the program, and is still in the other canvas: nothing is cut
			obs_source_dec_active(mic.source);
		mic.play(planes, PACKET);
	}
	EXPECT(mic, "one"); // cut in two, it would be "one one"
	mic.say(2);
	EXPECT(mic, "one two");
	obs_canvas_set_channel(vertical, 0, nullptr);
	mic.say(9);
	EXPECT(mic, "one two");

	obs_canvas_set_channel(copy, 0, mic.source);
	mic.say(3);
	obs_canvas_set_channel(copy, 0, nullptr);
	mic.say(9);
	EXPECT(mic, "one two three");

	obs_source_inc_showing(mic.source); // Studio Mode's preview, a projector, the source's own settings
	mic.say(9);
	obs_source_dec_showing(mic.source);
	obs_canvas_set_channel(preview, 0, mic.source);
	mic.say(9);
	obs_canvas_set_channel(preview, 0, nullptr);
	obs_view_set_source(view, 0, mic.source);
	mic.say(9);
	obs_view_set_source(view, 0, nullptr);
	EXPECT(mic, "one two three");

	obs_source_inc_active(mic.source); // back in the program
	mic.say(4);
	EXPECT(mic, "one two three four");
	CHECK(loudest < 0.7f);
	obs_view_destroy(view);
	for (obs_canvas_t *c : {vertical, copy, preview}) {
		obs_canvas_remove(c);
		obs_canvas_release(c);
	}
#endif
}

// Silenced in the middle of a word: what came before it is a line of its own, and the word's two halves never meet.
static void test_cut_in_a_word(const char *what, const std::function<void(Microphone &)> &on,
			       const std::function<void(Microphone &)> &off)
{
	int failures = check_failures();
	Microphone mic(what);
	std::vector<float> level(PACKET, 0.1f);
	const float *planes[2] = {level.data(), level.data()};
	for (int i = 0; i < 33; i++) // 0.33 s: not a whole number of the model's blocks
		mic.play(planes, PACKET);
	on(mic);
	mic.play(planes, PACKET);
	off(mic);
	for (int i = 0; i < 33; i++)
		mic.play(planes, PACKET);
	EXPECT(mic, "one one"); // the same level on and on would be one word
	printf("cut, %s: %s\n", what, check_failures() == failures ? "ok" : "FAILED");
}

static void test_cuts()
{
	test_cut_in_a_word(
		"mute button", [](Microphone &m) { obs_source_set_muted(m.source, true); },
		[](Microphone &m) { obs_source_set_muted(m.source, false); });
	test_cut_in_a_word(
		"volume at zero", [](Microphone &m) { obs_source_set_volume(m.source, 0); },
		[](Microphone &m) { obs_source_set_volume(m.source, 1); });
	test_cut_in_a_word(
		"not in the program", [](Microphone &m) { obs_source_dec_active(m.source); },
		[](Microphone &m) { obs_source_inc_active(m.source); });
	test_cut_in_a_word(
		"filter off", [](Microphone &m) { obs_source_set_enabled(m.filter, false); },
		[](Microphone &m) { obs_source_set_enabled(m.filter, true); });
	test_cut_in_a_word(
		"filter taken off", [](Microphone &m) { obs_source_filter_remove(m.source, m.filter); },
		[](Microphone &m) { obs_source_filter_add(m.source, m.filter); });
}

// A filter after NowCaption's that holds sound back, as OBS's noise suppression does: a packet waits for the next.
static bool swallow_all = false;
static void test_filter_after()
{
	loudest = 0;
	Microphone mic("filter after");
	obs_source_t *after = obs_source_create("test_holding_filter", "Holding", nullptr, nullptr);
	obs_source_filter_add(mic.source, after);
	// OBS runs the filters from the last in its list to the first, and adds new ones at the front: last to run
	mic.say(1);
	EXPECT(mic, "one");
	obs_source_set_muted(mic.source, true);
	mic.say(9);
	obs_source_set_muted(mic.source, false);
	mic.say(2);
	EXPECT(mic, "one two");
	swallow_all = true; // it gives nothing on, so OBS puts nothing out
	mic.say(8);
	EXPECT(mic, "one two");
	obs_source_set_muted(mic.source, true);
	swallow_all = false;
	mic.say(7);
	obs_source_set_muted(mic.source, false);
	mic.say(3);
	EXPECT(mic, "one two three");
	CHECK(loudest < 0.65f);
	obs_source_release(after);
}

static void test_moved_filter()
{
	loudest = 0;
	Microphone a("first"), b("second", false);
	a.say(1);
	EXPECT(a, "one");
	std::swap(a.filter, b.filter);
	obs_source_filter_remove(a.source, b.filter);
	a.say(9);
	obs_source_filter_add(b.source, b.filter);
	b.say(2);
	a.say(9);
	EXPECT(b, "one two");
	obs_source_set_muted(a.source, true); // the source it was on says nothing about it any more
	a.say(9);
	b.say(3);
	EXPECT(b, "one two three");
	obs_source_set_muted(b.source, true);
	b.say(9);
	EXPECT(b, "one two three");
	CHECK(loudest < 0.7f);
}

// OBS's Undo of a paste of filters puts new filters in the place of the old without telling either.
static void test_undone_filters()
{
	loudest = 0;
	Microphone mic("undo");
	mic.say(1);
	EXPECT(mic, "one");
	obs_data_array_t *before = obs_source_backup_filters(mic.source);
	obs_data_array_t *none = obs_data_array_create();
	obs_source_release(mic.filter);
	mic.filter = nullptr;
	obs_source_restore_filters(mic.source, none); // the filter is gone, and OBS never said so
	wait_for([&] { return !feeds::find(obs_source_get_uuid(mic.source)); });
	mic.say(9); // a callback left behind would write into a filter that is gone
	obs_source_restore_filters(mic.source, before);
	mic.filter = obs_source_get_filter_by_name(mic.source, "NowCaption");
	CHECK(mic.filter != nullptr);
	mic.say(2);
	EXPECT(mic, "two");
	obs_source_set_muted(mic.source, true);
	mic.say(9);
	EXPECT(mic, "two");
	CHECK(loudest < 0.7f);
	obs_data_array_release(before);
	obs_data_array_release(none);
}

// Sound coming all the while, as a microphone's does, and on another thread filters and sources come and go and are
// muted: for the sanitizers.
static void test_threads()
{
	for (int round = 0; round < 12; round++) {
		Microphone mic("threads");
		std::atomic<bool> stop{false};
		std::thread sound([&] {
			while (!stop) {
				mic.say(1, 0.02);
				sleep_s(0.001);
			}
		});
		for (int i = 0; i < 6; i++) {
			obs_source_set_muted(mic.source, i % 2 == 0);
			sleep_s(0.005);
			obs_source_filter_remove(mic.source, mic.filter);
			sleep_s(0.002);
			if (i % 3 == 2) {
				obs_source_release(mic.filter);
				mic.add_filter();
			} else {
				obs_source_filter_add(mic.source, mic.filter);
			}
			sleep_s(0.005);
			obs_data_array_t *filters = obs_source_backup_filters(mic.source);
			obs_data_array_t *none = obs_data_array_create();
			obs_source_release(mic.filter);
			obs_source_restore_filters(mic.source, none);
			obs_source_restore_filters(mic.source, filters);
			mic.filter = obs_source_get_filter_by_name(mic.source, "NowCaption");
			obs_data_array_release(filters);
			obs_data_array_release(none);
		}
		stop = true;
		sound.join();
	}
	CHECK(true);
}

// ---- the real model on a recording

static int speech(const std::string &wav, const std::string &out)
{
	std::string data;
	if (!read_file(wav, data, 2000000000) || data.size() < 44 || data.compare(0, 4, "RIFF") != 0)
		return 2;
	size_t at = data.find("data", 12) + 8;
	std::vector<int16_t> pcm((data.size() - at) / 2);
	memcpy(pcm.data(), data.data() + at, pcm.size() * 2);
	std::string captions;
	{
		Microphone mic("speech");
		// 48 kHz stereo in packets of the odd lengths sound drivers have, the channels not alike
		std::vector<float> l, r;
		for (size_t i = 0; i + 1 < pcm.size(); i++)
			for (int k = 0; k < 3; k++) {
				float v = ((float)pcm[i] * (float)(3 - k) + (float)pcm[i + 1] * (float)k) / 3 / 32768;
				l.push_back(v);
				r.push_back(v * 0.8f);
			}
		const size_t lengths[] = {480, 1024, 441, 960, 1};
		size_t n = 0;
		double start = now_seconds();
		for (size_t i = 0; i < l.size(); n++) {
			size_t frames = std::min(lengths[n % 5], l.size() - i);
			const float *planes[2] = {l.data() + i, r.data() + i};
			mic.play(planes, frames);
			i += frames;
			while ((double)i / RATE > (now_seconds() - start) * 8 + 2) // 8 times as fast as it was said
				sleep_s(0.005);
		}
		std::string last;
		do { // until no more words come
			last = mic.captions();
			sleep_s(4);
		} while (mic.captions() != last);
		captions = last;
	}
	obs_wait_for_destroy_queue(); // the filter's thread is done with `heard`
	while (!heard.empty() && heard.back().compare(0, 5, "sound") != 0)
		heard.pop_back();
	std::string text;
	size_t blocks = 0;
	for (auto &line : heard) {
		blocks += line.compare(0, 5, "sound") == 0 && line.find("silence") == std::string::npos;
		text += line + "\n";
	}
	text += "captions " + captions + "\n";
	printf("%zu blocks of sound; captions: %s\n", blocks, captions.c_str());
	return write_file_replace(out, text) ? 0 : 2;
}

static void register_sources()
{
	static struct obs_source_info mic = {};
	mic.id = "test_microphone";
	mic.type = OBS_SOURCE_TYPE_INPUT;
	mic.output_flags = OBS_SOURCE_AUDIO;
	mic.get_name = [](void *) {
		return "Microphone";
	};
	mic.create = [](obs_data_t *, obs_source_t *s) -> void * {
		return s;
	};
	mic.destroy = [](void *) {
	};
	obs_register_source(&mic);

	struct Holding {
		std::vector<float> held[2], given[2];
		struct obs_audio_data out = {};
	};
	static struct obs_source_info holding = {};
	holding.id = "test_holding_filter";
	holding.type = OBS_SOURCE_TYPE_FILTER;
	holding.output_flags = OBS_SOURCE_AUDIO;
	holding.get_name = [](void *) {
		return "Holding";
	};
	holding.create = [](obs_data_t *, obs_source_t *) -> void * {
		return new Holding;
	};
	holding.destroy = [](void *h) {
		delete (Holding *)h;
	};
	holding.filter_audio = [](void *data, struct obs_audio_data *in) -> struct obs_audio_data * {
		Holding *h = (Holding *)data;
		if (swallow_all)
			return nullptr;
		for (int c = 0; c < 2; c++) {
			const float *s = (const float *)in->data[c];
			h->held[c].insert(h->held[c].end(), s, s + in->frames);
		}
		if (h->held[0].size() < 2 * PACKET)
			return nullptr;
		h->out.frames = (uint32_t)h->held[0].size();
		h->out.timestamp = in->timestamp;
		for (int c = 0; c < 2; c++) {
			h->given[c].swap(h->held[c]);
			h->held[c].clear();
			h->out.data[c] = (uint8_t *)h->given[c].data();
		}
		return &h->out;
	};
	obs_register_source(&holding);
	obs_register_source(&nowcaption_filter_info);
}

int main(int argc, char **argv)
{
	base_set_log_handler(
		[](int level, const char *format, va_list args, void *) {
			if (level > LOG_WARNING)
				return;
			vfprintf(stderr, format, args);
			fputc('\n', stderr);
		},
		nullptr);
	if (!obs_startup("en-US", nullptr, nullptr)) {
		fprintf(stderr, "OBS's library did not start (on Linux it needs an X server: xvfb-run)\n");
		return 2;
	}
	struct obs_audio_info audio = {RATE, SPEAKERS_STEREO};
	CHECK(obs_reset_audio(&audio));
	obs_hotkey_set_callback_routing_func([](void *, obs_hotkey_id, bool) {}, nullptr);
	obs_hotkey_enable_callback_rerouting(true);
	register_sources();
	int result = 0;
	if (argc == 5 && !strcmp(argv[1], "speech")) {
		real_models = argv[3];
		result = speech(argv[2], argv[4]);
	} else {
		test_ways_to_silence();
		test_push_to_talk();
		test_not_muted();
		test_other_canvases();
		test_cuts();
		test_filter_after();
		test_moved_filter();
		test_undone_filters();
		test_threads();
		result = check_report("obs-filter");
	}
	obs_wait_for_destroy_queue();
	obs_shutdown();
	return result;
}
