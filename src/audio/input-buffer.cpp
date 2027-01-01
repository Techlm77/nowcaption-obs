// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: sound handed from OBS's audio thread to a caption worker (see input-buffer.h).
#include "audio/input-buffer.h"

#include <chrono>
#include <cstring>

void mix_down(const float *const *planes, size_t channels, size_t frames, std::vector<float> &out)
{
	size_t at = out.size();
	out.resize(at + frames, 0.0f);
	float *mono = out.data() + at;
	size_t used = 0;
	for (size_t c = 0; c < channels; c++) {
		if (!planes[c])
			continue;
		used++;
		for (size_t i = 0; i < frames; i++)
			mono[i] += planes[c][i];
	}
	if (used > 1) // the mean of the channels, as a desktop's mono mix-down
		for (size_t i = 0; i < frames; i++)
			mono[i] /= (float)used;
}

void InputBuffer::push(const float *const *planes, size_t channels, size_t frames, uint32_t rate, double now)
{
	if (!frames)
		return;
	{
		std::lock_guard<std::mutex> lock(m_);
		size_t at = pending_.size();
		mix_down(planes, channels, frames, pending_);
		if (rate != rate_ && at) // OBS changed its sample rate: what waits is of the old rate
			drop_oldest(at);
		size_t limit = (size_t)(MAX_SECONDS * rate);
		if (pending_.size() > limit)
			drop_oldest(pending_.size() - limit);
		rate_ = rate;
		last_push_ = now;
	}
	cv_.notify_one();
}

void InputBuffer::drop_oldest(size_t n)
{
	pending_.erase(pending_.begin(), pending_.begin() + (long)n);
	for (size_t &at : cuts_) // a cut stays a cut: the worker has heard sound from before it
		at = at > n ? at - n : 0;
	dropped_ = true;
}

void InputBuffer::cut()
{
	{
		std::lock_guard<std::mutex> lock(m_);
		if (!cuts_.empty() && cuts_.back() == pending_.size())
			return;
		cuts_.push_back(pending_.size());
	}
	cv_.notify_one();
}

InputBuffer::Taken InputBuffer::take(int timeout_ms)
{
	std::unique_lock<std::mutex> lock(m_);
	cv_.wait_for(lock, std::chrono::milliseconds(timeout_ms),
		     [this] { return stopped_ || !pending_.empty() || !cuts_.empty(); });
	Taken t;
	if (cuts_.empty()) {
		t.samples.swap(pending_);
	} else {
		size_t n = cuts_.front();
		t.cut = true;
		t.samples.assign(pending_.begin(), pending_.begin() + (long)n);
		pending_.erase(pending_.begin(), pending_.begin() + (long)n);
		cuts_.erase(cuts_.begin());
		for (size_t &at : cuts_)
			at -= n;
	}
	t.rate = rate_;
	t.last_push = last_push_;
	t.dropped = dropped_;
	t.stopped = stopped_;
	dropped_ = false;
	return t;
}

void InputBuffer::stop()
{
	{
		std::lock_guard<std::mutex> lock(m_);
		stopped_ = true;
	}
	cv_.notify_all();
}
