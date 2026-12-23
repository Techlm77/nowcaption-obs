// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: what OBS is sending out, from its front end's events: whether a stream, recording or
// the virtual camera is running (caption sources show their sample text only when nothing is), captions sent
// in the stream itself (for the platforms that show them), and recordings starting and stopping
// (for subtitle files beside them). The events come on OBS's UI thread; the rest may be called from any thread.
#pragma once

#include <string>

namespace live {

void start();
void stop();

bool on_air(); // streaming, recording or the virtual camera is on
bool streaming();

// Send caption text in the stream (if a stream is running), shown for display_s seconds or until the next.
void send_stream_caption(const std::string &text, double display_s);

class RecordingListener {
public:
	virtual ~RecordingListener() = default;
	virtual void recording_started(double at) = 0;                          // os time, seconds
	virtual void recording_stopped(const std::string &path, double at) = 0; // the file recorded
};
void add_recording_listener(RecordingListener *l);
void remove_recording_listener(RecordingListener *l);
double recording_started_at(); // < 0: not recording

} // namespace live
