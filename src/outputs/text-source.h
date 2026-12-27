// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions written into an existing Text source (Text (GDI+) on Windows, Text (FreeType 2)
// elsewhere), chosen by name, for streamers who already have a text style they like. Rows written right to left
// (Arabic, Persian) are made ready for the kind of source (outputs/rtl-rows.h).
#pragma once

#include "outputs/caption-rows.h"
#include "outputs/rtl-rows.h"

#include <obs.h>

#include <string>

class TextSourceOutput {
public:
	~TextSourceOutput();
	void configure(const std::string &source_name, const CaptionRows::Options &options);
	void passage(const std::string &passage, double changed) { rows_.passage(passage, changed); }
	void tick(double now); // the caption worker's thread

	static bool is_text_source(obs_source_t *source);
	static TextSourceKind kind_of(obs_source_t *source); // Text (FreeType 2), Text (GDI+) or anything else

private:
	obs_source_t *target();
	CaptionRows rows_;
	std::string name_, found_name_;
	obs_weak_source_t *weak_ = nullptr;
};
