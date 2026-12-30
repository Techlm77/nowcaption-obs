// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions sent in the stream itself, on OBS's caption track, for the
// platforms that show them to viewers. OBS shows each caption it is given for its time and then the next, so a
// new one goes at most every INTERVAL_S, with the newest words in two rows of 32 characters (the caption track's row).
// The caption track can only carry Latin letters, so languages written otherwise are not sent; a Latin letter it lacks
// is sent as the nearest letter it has, as a character it lacks would end the row (outputs/caption-track.h).
#pragma once

#include "outputs/caption-rows.h"

#include <set>
#include <string>

class StreamCaptionsOutput {
public:
	static constexpr double INTERVAL_S = 1.0;
	static bool can_carry(const std::string &language); // written in Latin letters

	void configure(bool enabled, const std::string &language, double clear_after_s);
	void passage(const std::string &passage, double changed) { rows_.passage(passage, changed); }
	void tick(double now); // the caption worker's thread

private:
	CaptionRows rows_;
	bool enabled_ = false;
};

// The languages written in Latin letters, by name: any other is not sent (Chinese, Greek, Cyrillic, Persian, Arabic,
// and any language a newer list of languages adds).
inline bool StreamCaptionsOutput::can_carry(const std::string &language)
{
	static const std::set<std::string> latin = {"en", "cs", "da", "de", "es", "fi", "fr", "hr", "hu", "id",
						    "it", "lt", "nl", "pl", "pt", "ro", "sk", "sv", "tr", "vi"};
	return latin.count(language) > 0;
}
