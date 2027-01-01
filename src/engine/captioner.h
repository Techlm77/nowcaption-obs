// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: caption text from 16 kHz audio, as the desktop app's Captioner makes it
// (src/nowcaption/engine/captioner.py, ported line by line; NowCaption Web's captioner.js is the same port
// in JavaScript). In short:
//   - a new stream is warmed up with 0.96 s of silence (the model shows the first words late without it);
//   - the stream is not reset at pauses (that drops the first words of the next phrase); 0.8 s without new
//     words, or 160 characters, ends a caption line;
//   - digital silence (exact zeros: nothing playing) is decoded for 1 s, then the last words are flushed
//     once with 0.8 s of zeros and the stream starts again, warmed up (the silence-restart fix);
//   - English: the newest 2 finished lines and the words being spoken are punctuated together as one
//     passage by the punctuation model; older lines keep the punctuation they were shown with;
//   - a language pack's model writes its own capitals and punctuation (cased): its words are shown as
//     written, with two habits put right (late marks, Spanish opening marks); Chinese is handled as one
//     word per character and shown without spaces;
//   - a beam search (Chinese) can change words it has already given: its text is held steady (SteadyText);
//   - two people talking at once: when the model is left following the voice that stopped, a fresh stream
//     decodes the last 3 s again and takes over (unstick: the overlap fix).
//   - the user's word fixes (engine/word-fixes.h): what the model mishears is fixed in its words before
//     punctuation, and the spelling in the punctuated words.
// Sound labels of the desktop app are not part of this port. cut() is the plugin's own: OBS can mute a source.
// Not thread-safe: one thread owns a Captioner.
#pragma once

#include "engine/recognizer.h"
#include "engine/steady.h"
#include "engine/text.h"
#include "engine/word-fixes.h"

#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace nc {

class Captioner {
public:
	static constexpr int RATE = 16000;
	static constexpr double SILENCE_FLUSH_S = 1.0;
	static constexpr double WARMUP_S = 0.96;
	static constexpr double PAUSE_S = 0.8;
	static constexpr double STALL_S = 1.2;
	static constexpr double STALL_BACK_S = 3.0;
	static constexpr double STALL_LEVEL = 0.1;
	static constexpr double STALL_FLOOR = 100.0 / 32768;
	static constexpr double STALL_MAX_S = 8.0;
	static constexpr double LOUD_S = 0.5;
	static constexpr size_t STALL_ARM_WORDS = 3;
	static constexpr double STALL_ARM_S = 3.0;
	static constexpr double STALL_EVERY_S = 10.0;
	static constexpr size_t MAX_LINE = 160;
	static constexpr size_t DISPLAY_LINES = 60;
	static constexpr size_t LIVE_LINES = 2;
	static constexpr size_t BEAM_RESET_CHARS = 1000;
	static constexpr size_t STREAM_RESET_CHARS = 20000;

	using UpdateFn = std::function<void(const u32 &passage)>;
	using LineFn = std::function<void(double start, const u32 &text)>; // a line made final, as people read it
	using ClockFn = std::function<double()>;                           // seconds, for line times

	// punctuation: nullptr for sentence case only. cased: the model writes its own capitals and
	// punctuation (a language pack's). keep_raw: keep the raw text, for raw_text(). tight: its language runs Latin
	// words on with its own characters (Japanese, words.h tight()): lines and raw text have no space around them.
	Captioner(Recognizer *rec, Punctuation *punct, bool cased, UpdateFn on_update = nullptr,
		  LineFn on_line = nullptr, ClockFn clock = nullptr, bool keep_raw = false, bool tight = false);

	void feed(const int16_t *pcm, size_t n); // 16 kHz mono
	void flush();
	// The sound ends here (OBS muted the source), and what comes next does not follow on from it: the words said so
	// far end their line, and a new stream waits for what comes next.
	void cut();
	void clear();
	void finish();
	u32 caption_text(bool growing = false);
	std::vector<std::pair<double, u32>> pending_lines(); // call caption_text() first
	u32 raw_text() const;
	size_t count() const { return first_ + recent_.size(); }
	int unstuck() const { return unstuck_; }
	bool punctuation_failed() const { return punct_failed_; }
	bool has_partial() const { return has_words(partial_); }
	// New word fixes. Their spelling applies to the lines still live and the words being spoken; what they say the
	// model mishears, to words heard from now on.
	void set_fixes(const WordFixes &fixes);
	const WordFixes &fixes() const { return fixes_; }

private:
	struct Line {
		double ts;
		u32 raw;
	};
	using Key = std::pair<std::vector<u32>, std::vector<u32>>;

	u32 format(const u32 &text);
	u32 spell(const u32 &text) const; // punctuated text with the word fixes' spelling
	u32 heard(const u32 &raw) const;  // the model's words with the fixes for what it mishears
	void restart_after_silence();
	void commit_partial();
	void add_line(const u32 &raw);
	void settle_lines(size_t live);
	u32 settle(const Line &line);
	void watch_reset();
	void watch(const float *samples, size_t n);
	bool unstick();
	void read();
	void decode(const float *samples, size_t n, bool force = false);
	void restart(bool new_stream);
	void end_line(const u32 &marks);
	std::vector<u32> punctuated(const std::vector<u32> &context, const std::vector<u32> &words);
	std::optional<std::vector<u32>> grown(const Key &key);
	double now() const { return clock_ ? clock_() : 0.0; }
	void update(bool growing);

	Recognizer *rec_;
	Punctuation *punct_;
	bool punct_failed_ = false;
	bool cased_;
	WordFixes fixes_;
	UpdateFn on_update_;
	LineFn on_line_;
	ClockFn clock_;

	std::vector<Line> recent_;
	size_t first_ = 0, settled_ = 0;
	std::vector<u32> shown_;
	std::vector<u32> live_;
	std::optional<Key> live_input_;
	bool live_exact_ = true;
	bool keep_raw_;
	bool tight_;
	std::vector<u32> raw_;
	std::unique_ptr<Stream> stream_;
	bool primed_ = false;
	std::optional<u32> result_;
	std::unique_ptr<SteadyText> steady_;
	double fed_ = 0.0;
	size_t done_ = 0;
	u32 partial_;
	double quiet_ = 0.0;
	std::optional<double> partial_since_;
	double silent_for_ = 0.0;
	bool flushed_ = true;

	// unstick
	std::optional<u32> heard_text_;
	double no_word_ = 0.0, stall_ = 0.0, stall_wait_ = STALL_S;
	std::deque<std::vector<float>> recent_audio_;
	size_t recent_len_ = 0;
	std::deque<std::pair<double, size_t>> energy_;
	double energy_sum_ = 0.0;
	size_t energy_len_ = 0;
	size_t words_ = 0;
	std::deque<double> word_times_;
	double clock_s_ = 0.0, last_unstick_ = -STALL_EVERY_S;
	double level_ = 0.0;
	int unstuck_ = 0;
};

} // namespace nc
