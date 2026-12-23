// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: what OBS is sending out (see live-outputs.h).
#include "outputs/live.h"

#include <obs-module.h>
#include <util/platform.h>
#ifdef HAVE_FRONTEND_API
#include <obs-frontend-api.h>
#endif

#include <atomic>
#include <mutex>
#include <set>

namespace live {

static std::atomic<bool> streaming_{false}, recording_{false}, virtualcam_{false};
static std::atomic<double> recording_at_{-1.0};
static std::mutex m;
static obs_weak_output_t *stream_output = nullptr;
static std::set<RecordingListener *> listeners;

static double now_s()
{
	return (double)os_gettime_ns() / 1e9;
}

#ifdef HAVE_FRONTEND_API
static void set_stream_output(obs_output_t *o)
{
	std::lock_guard<std::mutex> lock(m);
	obs_weak_output_release(stream_output);
	stream_output = o ? obs_output_get_weak_output(o) : nullptr;
}

static void on_event(enum obs_frontend_event event, void *)
{
	switch (event) {
	case OBS_FRONTEND_EVENT_STREAMING_STARTED: {
		obs_output_t *o = obs_frontend_get_streaming_output();
		set_stream_output(o);
		obs_output_release(o);
		streaming_ = true;
		break;
	}
	case OBS_FRONTEND_EVENT_STREAMING_STOPPED:
		streaming_ = false;
		set_stream_output(nullptr);
		break;
	case OBS_FRONTEND_EVENT_RECORDING_STARTED: {
		recording_ = true;
		double at = now_s();
		recording_at_ = at;
		std::lock_guard<std::mutex> lock(m);
		for (auto *l : listeners)
			l->recording_started(at);
		break;
	}
	case OBS_FRONTEND_EVENT_RECORDING_STOPPED: {
		recording_ = false;
		recording_at_ = -1.0;
		char *path = obs_frontend_get_last_recording();
		std::string p = path ? path : "";
		bfree(path);
		double at = now_s();
		std::lock_guard<std::mutex> lock(m);
		for (auto *l : listeners)
			l->recording_stopped(p, at);
		break;
	}
	case OBS_FRONTEND_EVENT_VIRTUALCAM_STARTED:
		virtualcam_ = true;
		break;
	case OBS_FRONTEND_EVENT_VIRTUALCAM_STOPPED:
		virtualcam_ = false;
		break;
	case OBS_FRONTEND_EVENT_EXIT:
		set_stream_output(nullptr);
		break;
	default:
		break;
	}
}
#endif

void start()
{
#ifdef HAVE_FRONTEND_API
	obs_frontend_add_event_callback(on_event, nullptr);
#endif
}

void stop()
{
#ifdef HAVE_FRONTEND_API
	obs_frontend_remove_event_callback(on_event, nullptr);
	set_stream_output(nullptr);
#endif
}

bool on_air()
{
	return streaming_ || recording_ || virtualcam_;
}

bool streaming()
{
	return streaming_;
}

void send_stream_caption(const std::string &text, double display_s)
{
	obs_output_t *o = nullptr;
	{
		std::lock_guard<std::mutex> lock(m);
		if (stream_output)
			o = obs_weak_output_get_output(stream_output);
	}
	if (!o)
		return;
	if (obs_output_active(o))
		obs_output_output_caption_text2(o, text.c_str(), display_s);
	obs_output_release(o);
}

void add_recording_listener(RecordingListener *l)
{
	std::lock_guard<std::mutex> lock(m);
	listeners.insert(l);
}

void remove_recording_listener(RecordingListener *l)
{
	std::lock_guard<std::mutex> lock(m);
	listeners.erase(l);
}

double recording_started_at()
{
	return recording_at_;
}

} // namespace live
