// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the caption passage as a few rows of plain text (see caption-rows.h).
#include "outputs/caption-rows.h"

#include <algorithm>

void CaptionRows::passage(const std::string &passage, double changed)
{
	passage_ = passage;
	changed_ = changed;
	dirty_ = true;
}

std::optional<std::string> CaptionRows::due(double now)
{
	if (now - last_sent_ < options_.min_interval_s)
		return std::nullopt;
	words_.set_tight(options_.tight);
	if (dirty_) {
		words_.update(passage_, changed_);
		dirty_ = false;
	}
	if (options_.clear_after_s > 0 && now - changed_ >= options_.clear_after_s && words_.any_visible())
		words_.hide_all();
	std::string text = wrap_chars(words_.words(), std::max(8, options_.columns), std::max(1, options_.rows),
				      options_.uppercase);
	if (sent_once_ && text == sent_)
		return std::nullopt;
	sent_ = text;
	sent_once_ = true;
	last_sent_ = now;
	return text;
}
