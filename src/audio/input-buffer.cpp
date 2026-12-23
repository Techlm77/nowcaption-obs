// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: sound handed from OBS's audio thread to a caption worker (see input-buffer.h).
#include "audio/input-buffer.h"

#include <chrono>
#include <cstring>

void InputBuffer::push(const float *const *planes, size_t channels, size_t frames, uint32_t rate, double now)
{
	if (!frames)
		return;
	{
		std::lock_guard<std::mutex> lock(m_);
		size_t at = pending_.size();
		pending_.resize(at + frames, 0.0f);
		float *out = pending_.data() + at;
		size_t used = 0;
		for (size_t c = 0; c < channels; c++) {
			if (!planes[c])
				continue;
			used++;
			for (size_t i = 0; i < frames; i++)
				out[i] += planes[c][i];
		}
		if (used > 1) // the mean of the channels, as a desktop's mono mix-down
			for (size_t i = 0; i < frames; i++)
				out[i] /= (float)used;
		if (rate != rate_ && at) { // OBS changed its sample rate: what waits is of the old rate
			pending_.erase(pending_.begin(), pending_.begin() + (long)at);
			dropped_ = true;
		}
		size_t limit = (size_t)(MAX_SECONDS * rate);
		if (pending_.size() > limit) {
			pending_.erase(pending_.begin(), pending_.end() - (long)limit);
			dropped_ = true;
		}
		rate_ = rate;
		last_push_ = now;
	}
	cv_.notify_one();
}

InputBuffer::Taken InputBuffer::take(int timeout_ms)
{
	std::unique_lock<std::mutex> lock(m_);
	cv_.wait_for(lock, std::chrono::milliseconds(timeout_ms), [this] { return stopped_ || !pending_.empty(); });
	Taken t;
	t.samples.swap(pending_);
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
