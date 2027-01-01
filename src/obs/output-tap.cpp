// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: whether OBS puts out the sound of the source a filter is on (see output-tap.h).
#include "obs/output-tap.h"

void OutputTap::captured(void *param, obs_source_t *source, const struct audio_data *, bool muted)
{
	OutputTap *tap = (OutputTap *)param;
	tap->decided_(!muted && obs_source_enabled(tap->filter_));
	UNUSED_PARAMETER(source);
}

void OutputTap::follow(obs_source_t *source)
{
	{
		std::lock_guard<std::mutex> lock(m_);
		if (source == source_)
			return;
	}
	leave();
	if (!source)
		return;
	std::lock_guard<std::mutex> lock(m_);
	source_ = source;
	weak_ = obs_source_get_weak_source(source);
	obs_source_add_audio_capture_callback(source, captured, this);
}

void OutputTap::leave()
{
	obs_source_t *source;
	{
		std::lock_guard<std::mutex> lock(m_);
		// A source that is being destroyed cannot be had any more, and has emptied its list of callbacks itself.
		source = weak_ ? obs_weak_source_get_source(weak_) : nullptr;
		if (source) // OBS holds the list while it calls them: once ours is out of it, it is not running
			obs_source_remove_audio_capture_callback(source, captured, this);
		obs_weak_source_release(weak_);
		weak_ = nullptr;
		source_ = nullptr;
	}
	obs_source_release(source); // not under the lock: it may be the last reference
}
