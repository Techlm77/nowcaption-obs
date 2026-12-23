// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the NowCaption filter's settings: the language (with its download), word fixes and the
// profanity filter, where else the captions go (a Text source, the stream, subtitle files), and the credits.
#pragma once

#include <obs.h>

#include <functional>
#include <string>

struct FilterSettings {
	std::string language = "en";
	std::string text_source; // a Text source's name, or ""
	int text_rows = 2, text_columns = 42;
	bool text_uppercase = false;
	double clear_after_s = 10; // the Text source and stream captions: no new words for this long: clear
	bool stream_captions = false;
	bool subtitle_files = true;
	std::string word_fixes;        // one fix a line (engine/word-fixes.h parse_word_fixes)
	std::string profanity = "off"; // "off", "mask", "hide" or "remove" (outputs/profanity.h)
};

FilterSettings read_filter_settings(obs_data_t *data);
void filter_defaults(obs_data_t *data);
// A new filter keeps the language it starts with (OBS's own language, when NowCaption has it).
void keep_filter_language(obs_data_t *data);
// status(): what the filter itself has to say (loading, a failure), for the status line.
obs_properties_t *filter_properties(obs_source_t *filter, std::function<std::string()> status);
