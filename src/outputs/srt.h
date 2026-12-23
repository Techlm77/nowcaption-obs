// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a subtitle file (.srt) beside each recording, made from the caption lines heard while it
// recorded. A cue per line, from when it was first shown (half a second after it was spoken, so a cue starts
// that much earlier) until the next one starts: at least 1 s and at most 7 s on screen, the last for as long
// as it takes to read. These are the desktop app's subtitle rules (engine/subtitles.py), simplified: a long
// line stays one cue. No OBS in here.
#pragma once

#include <mutex>
#include <string>
#include <vector>

struct TimedLine {
	double start; // seconds, the same clock as the recording's start
	std::string text;
};

// The SubRip text for lines, with times from `started`; lines after `stopped` are left out.
std::string format_srt(const std::vector<TimedLine> &lines, double started, double stopped);
// The file beside a recording: video.mkv -> video.<language>.srt (with the source's name too, if taken).
std::string srt_path(const std::string &recording, const std::string &language, const std::string &source_name);

// Collects the lines of one recording, from any thread.
class SrtCollector {
public:
	void started(double at);
	void line(double start, const std::string &text); // ignored while not recording
	// The lines of the recording that stopped (and stops collecting). started_at: when it started.
	std::vector<TimedLine> stopped(double *started_at);

private:
	std::mutex m_;
	double started_ = -1;
	std::vector<TimedLine> lines_;
};
