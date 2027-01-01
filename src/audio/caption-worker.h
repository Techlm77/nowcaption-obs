// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the thread a NowCaption filter captions on. It takes the sound OBS's audio thread left
// in an InputBuffer, resamples it to 16 kHz and feeds it in 40 ms blocks of 16-bit samples to NowCaption's
// Captioner, exactly as the desktop app feeds its own, on one recogniser thread (NowCaption's CPU budget).
// When the source stops sending sound (a media file that ended, a source hidden), it feeds silence in real
// time for a few seconds, as the desktop app hears nothing playing, so the last words are flushed and the
// stream restarts as the app's does. At a cut in the sound (the source was muted) the caption line ends at once,
// and nothing of the sound before it is kept for what comes after. The captions go to a CaptionSink. No OBS in here.
#pragma once

#include "audio/input-buffer.h"
#include "audio/model-source.h"
#include "audio/resampler.h"
#include "engine/captioner.h"

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

enum class WorkerStatus { Ready, NeedsDownload, Loading, LoadFailed };

class CaptionSink {
public:
	virtual ~CaptionSink() = default;
	// All called on the worker's thread.
	virtual void on_passage(const std::string &passage, double now) = 0; // the caption passage changed
	virtual void on_line(double start, const std::string &text) = 0;     // a line is final
	virtual void on_status(WorkerStatus status, const std::string &language) = 0;
	virtual void on_tick(double now) = 0; // every 40 ms or so: outputs run their timers here
};

class CaptionWorker {
public:
	static constexpr double QUIET_AFTER_S = 0.3;  // no sound from the source for this long: feed silence
	static constexpr double SILENCE_FEED_S = 3.0; // ...for this long (the Captioner waits by then)

	CaptionWorker(ModelSource &models, CaptionSink &sink, InputBuffer &input, ResamplerFactory resamplers,
		      std::function<double()> clock);
	~CaptionWorker();

	void set_language(const std::string &language);
	void set_fixes(const nc::WordFixes &fixes); // the user's word fixes, for this language and the next
	void start();
	void stop(); // waits for the thread; the last lines are made final first
	// Run fn on the worker's thread, with its Captioner (nullptr while there is none).
	void post(std::function<void(nc::Captioner *)> fn);
	bool skipped_sound() const { return skipped_.load(); }

private:
	void run();
	void load(const std::string &language);
	void feed(const std::vector<float> &at16);
	void cut();

	ModelSource &models_;
	CaptionSink &sink_;
	InputBuffer &input_;
	ResamplerFactory resamplers_;
	std::function<double()> clock_;
	std::thread thread_;
	std::atomic<bool> skipped_{false};

	std::mutex m_;
	std::string language_ = "en";
	nc::WordFixes fixes_;
	bool fixes_changed_ = false;
	std::vector<std::function<void(nc::Captioner *)>> posted_;

	// the worker's thread only
	LoadedModels loaded_;
	std::unique_ptr<nc::Captioner> captioner_;
	nc::WordFixes active_fixes_; // the word fixes a new Captioner starts with
	std::string loaded_language_;
	uint64_t loaded_generation_ = (uint64_t)-1;
	std::unique_ptr<Resampler> resampler_;
	uint32_t resampler_rate_ = 0;
	std::vector<float> at16_;
	std::string passage_;
};
