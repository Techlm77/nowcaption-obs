// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: subtitle files beside recordings (see srt.h).
#include "outputs/srt.h"

#include "engine/text.h"
#include "util/files.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <system_error>

using namespace nc;

static const double LEAD_S = 0.5; // a line shows about this long after it was spoken
static const double MIN_S = 1.0, MAX_S = 7.0;
static const double READ_COLUMNS_S = 15.0; // columns a second as people read (the last cue)

static std::string srt_time(double s)
{
	long ms = std::lround(std::max(0.0, s) * 1000);
	char buf[32];
	snprintf(buf, sizeof(buf), "%02ld:%02ld:%02ld,%03ld", ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000);
	return buf;
}

std::string format_srt(const std::vector<TimedLine> &lines, double started, double stopped)
{
	std::string out;
	int n = 0;
	for (size_t i = 0; i < lines.size(); i++) {
		if (!has_words(from_utf8(lines[i].text)))
			continue;
		double start = lines[i].start - LEAD_S - started;
		double read = std::max(MIN_S, (double)from_utf8(lines[i].text).size() / READ_COLUMNS_S);
		double end = i + 1 < lines.size() ? lines[i + 1].start - LEAD_S - started : start + read;
		end = std::min(std::max(end, start + MIN_S), start + MAX_S);
		if (end <= 0 || start > stopped - started)
			continue;
		out += std::to_string(++n) + "\n" + srt_time(start) + " --> " + srt_time(end) + "\n" + lines[i].text +
		       "\n\n";
	}
	return out;
}

std::string srt_path(const std::string &recording, const std::string &language, const std::string &source_name)
{
	fs::path rec = upath(recording);
	fs::path out = rec.parent_path() / upath(ustr(rec.stem()) + "." + language + ".srt");
	std::error_code ec;
	if (fs::exists(out, ec)) { // another NowCaption filter wrote one for this recording
		std::string name = source_name;
		for (auto &c : name)
			if (!isalnum((unsigned char)c))
				c = '-';
		out = rec.parent_path() / upath(ustr(rec.stem()) + "." + language + "." + name + ".srt");
	}
	return ustr(out);
}

void SrtCollector::started(double at)
{
	std::lock_guard<std::mutex> lock(m_);
	started_ = at;
	lines_.clear();
}

void SrtCollector::line(double start, const std::string &text)
{
	std::lock_guard<std::mutex> lock(m_);
	if (started_ >= 0 && start + MAX_S >= started_)
		lines_.push_back({start, text});
}

std::vector<TimedLine> SrtCollector::stopped(double *started_at)
{
	std::lock_guard<std::mutex> lock(m_);
	*started_at = started_;
	started_ = -1;
	std::vector<TimedLine> out;
	out.swap(lines_);
	return out;
}
