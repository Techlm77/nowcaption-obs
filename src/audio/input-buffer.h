// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: sound handed from OBS's audio thread to a caption worker. The audio thread only mixes
// it down to one channel and appends it here (it must never wait for anything slow); the worker takes all
// that is waiting. At most MAX_SECONDS wait: if the computer falls that far behind, the oldest is dropped.
#pragma once

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

// The mean of the channels, added at the end of out. planes: one float array per channel (null for a channel that
// is not there), frames each.
void mix_down(const float *const *planes, size_t channels, size_t frames, std::vector<float> &out);

class InputBuffer {
public:
	static constexpr double MAX_SECONDS = 10.0;

	// Sound from OBS, mixed down (planes as for mix_down).
	void push(const float *const *planes, size_t channels, size_t frames, uint32_t rate, double now);
	// The sound ends here for now (the source was muted): what is pushed after this does not follow on from it.
	void cut();

	struct Taken {
		std::vector<float> samples; // mono
		uint32_t rate = 0;
		double last_push = 0; // when sound last came (seconds); 0: never
		bool dropped = false; // some sound was dropped since the last take
		bool cut = false;     // the sound ends after these samples (they may be none)
		bool stopped = false;
	};
	// What is waiting, at most up to the next cut, after waiting up to timeout_ms for something to come.
	Taken take(int timeout_ms);
	void stop();

private:
	void drop_oldest(size_t n); // with m_ held

	std::mutex m_;
	std::condition_variable cv_;
	std::vector<float> pending_;
	std::vector<size_t> cuts_; // where in pending_, in order
	uint32_t rate_ = 48000;
	double last_push_ = 0;
	bool dropped_ = false, stopped_ = false;
};
