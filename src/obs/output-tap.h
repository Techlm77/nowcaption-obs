// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: whether OBS puts out the sound of the source a filter is on. OBS runs a source's filters
// first and decides afterwards (obs_source_output_audio: the mute button, push-to-mute and push-to-talk with their
// delays); it tells the source's audio capture callbacks, for each packet, on the same thread. The push-to-talk key
// cannot be asked for in any other way. A source turned down to nothing, or not on air, is not put out either.
#pragma once

#include <obs.h>

#include <functional>
#include <mutex>
#include <utility>

class OutputTap {
public:
	using Decided = std::function<void(bool output)>;

	// decided(): on OBS's audio thread for each packet, after the filters have had it: whether OBS puts it out.
	OutputTap(obs_source_t *filter, Decided decided) : filter_(filter), decided_(std::move(decided)) {}
	~OutputTap() { leave(); }
	OutputTap(const OutputTap &) = delete;
	OutputTap &operator=(const OutputTap &) = delete;

	// The source the filter is on. Called from filter_audio with every packet: OBS does not always say that a filter
	// was added to a source (undoing a paste of filters swaps them without a word), and a packet has its source.
	void follow(obs_source_t *source);
	// The filter was taken off its source, or is going. No decided() comes after this.
	void leave();

private:
	static void captured(void *param, obs_source_t *source, const struct audio_data *audio, bool muted);

	obs_source_t *filter_;
	Decided decided_;
	std::mutex m_;
	obs_source_t *source_ = nullptr; // only compared, never used: the source may be gone
	obs_weak_source_t *weak_ = nullptr;
};
