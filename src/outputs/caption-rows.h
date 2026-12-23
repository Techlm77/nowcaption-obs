// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the caption passage as a few rows of plain text, for the outputs that take text: a Text
// source, and the captions sent in the stream. It decides what to show and when: the newest rows of the words
// still visible, cleared after a silence, sent no more often than the output can take. No OBS in here.
#pragma once

#include "style/word-tracker.h"

#include <optional>
#include <string>

class CaptionRows {
public:
	struct Options {
		int rows = 2;
		int columns = 42; // characters a row
		bool uppercase = false;
		bool tight = false;          // no space around a Latin word (Japanese, engine/words.h tight())
		double clear_after_s = 10;   // no new words for this long: show nothing (0: never)
		double min_interval_s = 0.1; // at most one change this often
	};
	void set_options(const Options &o) { options_ = o; }
	void passage(const std::string &passage, double changed);
	// The text to show now, if it differs from what was last given and min_interval_s has passed.
	std::optional<std::string> due(double now);

private:
	Options options_;
	WordTracker words_;
	std::string passage_, sent_;
	double changed_ = 0, last_sent_ = -1e9;
	bool dirty_ = false, sent_once_ = false;
};
