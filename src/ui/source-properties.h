// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a NowCaption caption source's settings: which audio source's captions it shows, and how
// they look (font, colours, outline, shadow, box, layout, motion), each source on its own.
#pragma once

#include "style/caption-style.h"

#include <obs.h>

#include <string>

struct SourceSettings {
	std::string audio_source; // the UUID of the audio source whose NowCaption filter it shows
	CaptionStyle style;
};

SourceSettings read_source_settings(obs_data_t *data);
void source_defaults(obs_data_t *data);
obs_properties_t *source_properties(obs_source_t *source);
