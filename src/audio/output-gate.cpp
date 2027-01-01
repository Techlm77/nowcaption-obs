// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: only the sound OBS puts out is captioned (see output-gate.h).
#include "audio/output-gate.h"

void OutputGate::heard(const float *const *planes, size_t channels, size_t frames, uint32_t rate)
{
	std::lock_guard<std::mutex> lock(m_);
	// While the source is muted only the newest packet waits: nothing said before the unmute may slip through with it.
	if (!open_ || rate != rate_)
		waiting_.clear();
	rate_ = rate;
	mix_down(planes, channels, frames, waiting_);
	size_t limit = (size_t)(MAX_WAIT_S * rate);
	if (waiting_.size() > limit)
		waiting_.erase(waiting_.begin(), waiting_.end() - (long)limit);
}

void OutputGate::decided(bool output, double now)
{
	std::lock_guard<std::mutex> lock(m_);
	if (output) {
		const float *mono = waiting_.data();
		out_.push(&mono, 1, waiting_.size(), rate_, now);
	} else if (open_) {
		out_.cut();
	}
	waiting_.clear();
	open_ = output;
}
