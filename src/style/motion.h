// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: how captions move, with the desktop app's timings (style.py, ui/caption_text.py): rows
// glide up a row in 200 ms instead of jumping, new words fade in over 120 ms (times the word speed), and the
// captions fade in and out in 200 and 150 ms. Pure maths, no OBS or Qt.
#pragma once

#include <string>
#include <vector>

namespace motion {

constexpr double GLIDE_S = 0.200;
constexpr double WORD_S = 0.120;
constexpr double FADE_IN_S = 0.200;
constexpr double FADE_OUT_S = 0.150;

double ease_out(double p); // cubic: quick at first, slowing to rest at 1

// How visible a word is (0 to 1) at now, that appeared at `appeared`; duration 0: at once.
double word_alpha(double appeared, double now, double duration_s);

// Rows gliding up: when the passage moves up by some rows, they glide there instead of jumping.
class Glide {
public:
	void moved(int rows, double now); // the passage moved up this many rows
	void reset() { rows_ = 0; }
	double remaining(double now) const; // rows still to glide up (0: at rest)
	bool active(double now) const { return remaining(now) > 0; }

private:
	double rows_ = 0, start_ = 0;
};

// How many rows the passage moved up, judged by the row that was on top (the desktop app's moved()):
// -1 when that row is gone (the rows wrapped otherwise, or the passage changed). rows are row keys (their
// words without marks), shown: how many rows are on screen.
int rows_moved(const std::vector<std::string> &before, const std::vector<std::string> &after, int shown);

} // namespace motion
