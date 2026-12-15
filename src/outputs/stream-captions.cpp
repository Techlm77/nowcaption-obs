// NowCaption for OBS: captions sent in the stream itself (see stream-captions.h).
#include "outputs/stream-captions.h"

#include "outputs/live.h"

#include <set>

bool StreamCaptionsOutput::can_carry(const std::string &language)
{
	static const std::set<std::string> other = {"zh", "ru", "uk", "el"};
	return !other.count(language);
}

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
	live::send_stream_caption(one_line.empty() ? " " : one_line, INTERVAL_S);
}
