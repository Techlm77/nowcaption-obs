// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions sent in the stream itself (see stream-captions.h).
#include "outputs/stream-captions.h"

#include "outputs/caption-track.h"
#include "outputs/live.h"

void StreamCaptionsOutput::configure(bool enabled, const std::string &language, double clear_after_s)
{
	enabled_ = enabled && can_carry(language);
	CaptionRows::Options o;
	o.rows = 2;
	o.columns = 32;
	o.clear_after_s = clear_after_s;
	o.min_interval_s = INTERVAL_S;
	rows_.set_options(o);
}

void StreamCaptionsOutput::tick(double now)
{
	if (!enabled_ || !live::streaming())
		return;
	auto text = rows_.due(now);
	if (!text)
		return;
	std::string one_line = *text;
	for (auto &c : one_line)
		if (c == '\n')
			c = ' '; // OBS cuts the text into its 32-column rows itself
	// letters the caption track lacks as the nearest it has (ủ as u): a character it lacks would end the row there
	live::send_stream_caption(one_line.empty() ? " " : for_caption_track(one_line), INTERVAL_S);
}
