// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: how captions move (see motion.h).
#include "style/motion.h"

#include <algorithm>

namespace motion {

double ease_out(double p)
{
	p = std::clamp(p, 0.0, 1.0);
	return 1 - (1 - p) * (1 - p) * (1 - p);
}

double word_alpha(double appeared, double now, double duration_s)
{
	if (duration_s <= 0)
		return 1.0;
	return std::clamp((now - appeared) / duration_s, 0.0, 1.0);
}

void Glide::moved(int rows, double now)
{
	rows_ = remaining(now) + rows;
	start_ = now;
}

double Glide::remaining(double now) const
{
	if (rows_ <= 0)
		return 0;
	double p = (now - start_) / GLIDE_S;
	if (p >= 1)
		return 0;
	return rows_ * (1 - ease_out(p));
}

int rows_moved(const std::vector<std::string> &before, const std::vector<std::string> &after, int shown)
{
	if (before.empty() || after.empty())
		return 0;
	const std::string &top = before[(size_t)std::max(0, (int)before.size() - shown)];
	int rest = std::max(0, (int)after.size() - shown); // the top row once the passage is at rest
	for (int moved = 0; moved <= std::min(rest, shown); moved++)
		if (after[(size_t)(rest - moved)] == top)
			return moved;
	return -1;
}

} // namespace motion
