// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions sent in the stream itself, on OBS's caption track, for the
// platforms that show them to viewers. OBS shows each caption it is given for its time and then the next, so a
// new one goes at most every INTERVAL_S, with the newest words in two rows of 32 characters (the caption track's row).
// The caption track can only carry Latin letters, so languages written otherwise are not sent; a Latin letter it lacks
// is sent as the nearest letter it has (Vietnamese: as its base letter), as a character it lacks would end the row
// (outputs/caption-track.h). The passage is made ready for the track before it is cut into rows, so each row is as
// long as what is sent (æ goes as ae, two characters).
#pragma once

#include "outputs/caption-rows.h"
#include "outputs/caption-track.h"

#include <optional>
#include <set>
#include <string>

class StreamCaptionsOutput {
public:
	static constexpr double INTERVAL_S = 1.0;
	static bool can_carry(const std::string &language); // written in Latin letters

	void configure(bool enabled, const std::string &language, double clear_after_s);
	void passage(const std::string &passage, double changed)
	{
		rows_.passage(for_caption_track(passage, base_letters_), changed);
	}
	// The caption to send now, if one is due: its rows as one line (OBS cuts it into rows of 32 itself).
	std::optional<std::string> due(double now);
	void tick(double now); // the caption worker's thread: sends what is due while streaming

private:
	CaptionRows rows_;
	bool enabled_ = false, base_letters_ = false;
};

inline void StreamCaptionsOutput::configure(bool enabled, const std::string &language, double clear_after_s)
{
	enabled_ = enabled && can_carry(language);
	base_letters_ = caption_track_base_letters(language);
	CaptionRows::Options o;
	o.rows = 2;
	o.columns = 32;
	o.clear_after_s = clear_after_s;
	o.min_interval_s = INTERVAL_S;
	rows_.set_options(o);
}

inline std::optional<std::string> StreamCaptionsOutput::due(double now)
{
	auto text = rows_.due(now);
	if (!text)
		return std::nullopt;
	std::string one_line = *text;
	for (auto &c : one_line)
		if (c == '\n')
			c = ' '; // OBS cuts the text into its 32-column rows itself
	return one_line.empty() ? " " : one_line;
}

// The languages written in Latin letters, by name: any other is not sent (Chinese, Greek, Cyrillic, Persian, Arabic,
// and any language a newer list of languages adds).
inline bool StreamCaptionsOutput::can_carry(const std::string &language)
{
	static const std::set<std::string> latin = {"en", "cs", "da", "de", "es", "fi", "fr", "hr", "hu", "id",
						    "it", "lt", "nl", "pl", "pt", "ro", "sk", "sv", "tr", "vi"};
	return latin.count(language) > 0;
}
