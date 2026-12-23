// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: what the plugin's parts share.
#pragma once

#include <obs-module.h>

#include <string>

#define NOWCAPTION_FILTER_ID "nowcaption_filter"
#define NOWCAPTION_SOURCE_ID "nowcaption_captions"

extern struct obs_source_info nowcaption_filter_info;
extern struct obs_source_info nowcaption_source_info;

// Every NowCaption filter, so their settings can be redrawn when a download moves on.
void filters_add(obs_source_t *filter);
void filters_remove(obs_source_t *filter);
void filters_refresh_properties();

double now_seconds();           // os_gettime_ns in seconds
std::string T(const char *key); // obs_module_text as a string
