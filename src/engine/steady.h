// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: text that a beam search may still change, held steady once it has been on screen a while
// (the desktop app's engine/steady.py). Greedy search never takes a token back; beam search (Chinese) gives its
// best guess so far, and a later syllable can rewrite words already shown. Words that change after they have
// been read are hard to follow, so the shown text is frozen up to the last whole word that has been on screen
// HOLD_S unchanged, and everything the Captioner made into lines; only the newer tail may change.
#pragma once

#include "engine/text.h"

#include <vector>

namespace nc {

// Where the shown text goes on in raw after kept, when raw no longer starts with kept (exposed for tests).
size_t realigned(const u32 &kept, const u32 &raw);

// shown = kept + raw[at:], where kept is the frozen start that never changes again and raw the
// recogniser's latest text. Time is the audio fed to the stream, in seconds.
class SteadyText {
public:
	static constexpr double HOLD_S = 0.5; // a word shown unchanged this long never changes again

	explicit SteadyText(double hold_s = HOLD_S) : hold_s_(hold_s) { reset(); }
	void reset();
	u32 text() const { return kept_ + raw_.substr(at_); }
	void hold(size_t n); // freeze the first n characters of the shown text
	u32 update(const u32 &raw, double now);

private:
	bool grows(const u32 &raw, size_t at) const;
	void freeze(double now);
	void keep(size_t k);

	double hold_s_;
	u32 raw_, kept_;
	size_t at_ = 0;
	std::vector<double> since_; // when each character of raw[at:] was first shown as it is now
	bool short_ = false;        // kept goes on past the end of raw (the recogniser took words out of it)
	bool open_ = false;         // kept ends inside a word the Captioner made into a line (it may go on)
};

} // namespace nc
