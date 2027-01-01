// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: only the sound OBS puts out is captioned. OBS gives a filter its source's sound even while
// the source is muted or turned down to nothing, push-to-talk is not pressed or the source is off, and decides about
// each packet only after the filters have had it. So a packet waits here until OBS has decided: then it goes on to
// the InputBuffer, or is forgotten. Where OBS stops putting the sound out, the InputBuffer gets a cut, so the caption
// line ends there and what comes after is heard afresh. No OBS in here: obs/output-tap.h tells it what OBS decided.
#pragma once

#include "audio/input-buffer.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

class OutputGate {
public:
	// A filter after NowCaption's can hold sound back for a moment (noise suppression: a packet; a delay: up to
	// half a second), and OBS decides only when some comes out of it: what waits for that, at most.
	static constexpr double MAX_WAIT_S = 1.0;

	explicit OutputGate(InputBuffer &out) : out_(out) {}

	// A packet of the source's sound (planes as for InputBuffer::push).
	void heard(const float *const *planes, size_t channels, size_t frames, uint32_t rate);
	// OBS's decision on what was heard since the last one: whether it puts it out.
	void decided(bool output, double now);

private:
	InputBuffer &out_;
	std::mutex m_;
	std::vector<float> waiting_; // mono
	uint32_t rate_ = 0;
	bool open_ = false; // OBS put the last packet out
};
