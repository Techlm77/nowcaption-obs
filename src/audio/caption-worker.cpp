// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the thread a NowCaption filter captions on (see caption-worker.h).
#include "audio/caption-worker.h"

#include "engine/words.h"

#include <algorithm>
#include <cmath>

using namespace nc;

static const size_t BLOCK = 640; // 40 ms at 16 kHz: the blocks the desktop app feeds

CaptionWorker::CaptionWorker(ModelSource &models, CaptionSink &sink, InputBuffer &input, ResamplerFactory resamplers,
			     std::function<double()> clock)
	: models_(models),
	  sink_(sink),
	  input_(input),
	  resamplers_(std::move(resamplers)),
	  clock_(std::move(clock))
{
}

CaptionWorker::~CaptionWorker()
{
	stop();
}

void CaptionWorker::set_language(const std::string &language)
{
	std::lock_guard<std::mutex> lock(m_);
	language_ = language.empty() ? "en" : language;
}

void CaptionWorker::set_fixes(const nc::WordFixes &fixes)
{
	std::lock_guard<std::mutex> lock(m_);
	if (fixes != fixes_) {
		fixes_ = fixes;
		fixes_changed_ = true;
	}
}

void CaptionWorker::start()
{
	thread_ = std::thread(&CaptionWorker::run, this);
}

void CaptionWorker::stop()
{
	input_.stop();
	if (thread_.joinable())
		thread_.join();
}

void CaptionWorker::post(std::function<void(Captioner *)> fn)
{
	std::lock_guard<std::mutex> lock(m_);
	posted_.push_back(std::move(fn));
}

void CaptionWorker::load(const std::string &language)
{
	loaded_generation_ = models_.generation();
	if (captioner_)
		captioner_->finish(); // the old language's last lines are final (a subtitle file keeps them)
	captioner_.reset();
	loaded_ = LoadedModels();
	loaded_language_ = language;
	passage_.clear();
	sink_.on_passage("", clock_());
	if (!models_.installed(language)) {
		sink_.on_status(WorkerStatus::NeedsDownload, language);
		return;
	}
	sink_.on_status(WorkerStatus::Loading, language);
	std::string err;
	if (!models_.load(language, loaded_, &err)) {
		sink_.on_status(WorkerStatus::LoadFailed, language);
		return;
	}
	captioner_ = std::make_unique<Captioner>(
		loaded_.recognizer.get(), loaded_.punctuation.get(), loaded_.cased,
		[this](const u32 &passage) {
			std::string p = to_utf8(passage);
			if (p != passage_) {
				passage_ = p;
				sink_.on_passage(p, clock_());
			}
		},
		[this](double start, const u32 &text) { sink_.on_line(start, to_utf8(text)); }, clock_, false,
		tight(language)); // Japanese: lines with no space around a Latin word
	captioner_->set_fixes(active_fixes_);
	sink_.on_status(WorkerStatus::Ready, language);
}

// 16 kHz sound in 40 ms blocks of 16-bit samples, as the desktop app captures it (its digital silence is
// exact zeros: so is OBS's, after the rounding here).
void CaptionWorker::feed(const std::vector<float> &at16)
{
	at16_.insert(at16_.end(), at16.begin(), at16.end());
	size_t used = 0;
	int16_t block[BLOCK];
	while (at16_.size() - used >= BLOCK) {
		for (size_t i = 0; i < BLOCK; i++) {
			float v = std::round(at16_[used + i] * 32768.0f);
			block[i] = (int16_t)std::max(-32768.0f, std::min(32767.0f, v));
		}
		used += BLOCK;
		if (captioner_)
			captioner_->feed(block, BLOCK);
	}
	at16_.erase(at16_.begin(), at16_.begin() + (long)used);
}

// The sound was cut off here. What is left of a block goes in with silence behind it, and nothing of this sound
// stays in the block, the resampler or the Captioner's stream.
void CaptionWorker::cut()
{
	if (!at16_.empty())
		feed(std::vector<float>(BLOCK - at16_.size(), 0.0f));
	resampler_.reset();
	if (captioner_)
		captioner_->cut();
}

void CaptionWorker::run()
{
	double silence_fed = 0, last_tick = clock_();
	std::vector<float> at16;
	while (true) {
		std::string language;
		std::vector<std::function<void(Captioner *)>> posted;
		bool fixes_changed = false;
		{
			std::lock_guard<std::mutex> lock(m_);
			language = language_;
			posted.swap(posted_);
			if (fixes_changed_) {
				active_fixes_ = fixes_;
				fixes_changed = true;
				fixes_changed_ = false;
			}
		}
		if (language != loaded_language_ || (!captioner_ && models_.generation() != loaded_generation_))
			load(language);
		else if (fixes_changed && captioner_)
			captioner_->set_fixes(active_fixes_);
		for (auto &fn : posted)
			fn(captioner_.get());

		InputBuffer::Taken t = input_.take(40);
		if (t.stopped)
			break;
		if (t.dropped)
			skipped_ = true;
		double now = clock_();
		at16.clear();
		if (!t.samples.empty()) {
			if (!resampler_ || resampler_rate_ != t.rate) {
				resampler_ = resamplers_(t.rate);
				resampler_rate_ = t.rate;
			}
			if (resampler_)
				resampler_->process(t.samples.data(), t.samples.size(), at16);
			silence_fed = 0;
		} else if (captioner_ && t.last_push > 0 && now - t.last_push > QUIET_AFTER_S &&
			   silence_fed < SILENCE_FEED_S) {
			double add = std::min(now - last_tick, 1.0); // silence in real time
			at16.assign((size_t)(add * 16000), 0.0f);
			silence_fed += add;
		}
		last_tick = now;
		feed(at16);
		if (t.cut) {
			cut();
			silence_fed = SILENCE_FEED_S; // no words are left to flush: wait for sound
		}
		sink_.on_tick(clock_());
	}
	if (captioner_)
		captioner_->finish();
	std::vector<std::function<void(Captioner *)>> posted;
	{
		std::lock_guard<std::mutex> lock(m_);
		posted.swap(posted_);
	}
	for (auto &fn : posted)
		fn(captioner_.get());
}
