// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: sound handed from OBS's audio thread to a caption worker. The audio thread only mixes
// it down to one channel and appends it here (it must never wait for anything slow); the worker takes all
// that is waiting. At most MAX_SECONDS wait: if the computer falls that far behind, the oldest is dropped.
#pragma once

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <vector>

class InputBuffer {
public:
	static constexpr double MAX_SECONDS = 10.0;

	// planes: one float array per channel (null for a channel that is not there), frames each.
	void push(const float *const *planes, size_t channels, size_t frames, uint32_t rate, double now);

	struct Taken {
		std::vector<float> samples; // mono
		uint32_t rate = 0;
		double last_push = 0; // when sound last came (seconds); 0: never
		bool dropped = false; // some sound was dropped since the last take
		bool stopped = false;
	};
	// What is waiting, after waiting up to timeout_ms for something to come.
	Taken take(int timeout_ms);
	void stop();

private:
	std::mutex m_;
	std::condition_variable cv_;
	std::vector<float> pending_;
	uint32_t rate_ = 48000;
	double last_push_ = 0;
	bool dropped_ = false, stopped_ = false;
};
