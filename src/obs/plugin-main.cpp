// SPDX-License-Identifier: GPL-2.0-or-later
/*
NowCaption for OBS: live captions for streams and videos, from NowCaption's own speech models.
Copyright (C) 2026 Techlm77

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "obs/plugin.h"

#include "engine/recognizer.h"
#include "outputs/live.h"
#include "packs/download.h"
#include "packs/install.h"
#include "packs/languages.h"
#include "style/render.h"

#include <util/platform.h>

#include <mutex>
#include <set>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("nowcaption-obs", "en-US")

MODULE_EXPORT const char *obs_module_name(void)
{
	return "NowCaption";
}

MODULE_EXPORT const char *obs_module_description(void)
{
	return obs_module_text("Module.Description");
}

static std::mutex filters_m;
static std::set<obs_source_t *> filters;

void filters_add(obs_source_t *filter)
{
	std::lock_guard<std::mutex> lock(filters_m);
	filters.insert(filter);
}

void filters_remove(obs_source_t *filter)
{
	std::lock_guard<std::mutex> lock(filters_m);
	filters.erase(filter);
}

void filters_refresh_properties()
{
	std::lock_guard<std::mutex> lock(filters_m);
	for (auto *f : filters)
		obs_source_update_properties(f);
}

double now_seconds()
{
	return (double)os_gettime_ns() / 1e9;
}

std::string T(const char *key)
{
	return obs_module_text(key);
}

static std::string module_path(char *p)
{
	std::string s = p ? p : "";
	bfree(p);
	return s;
}

bool obs_module_load(void)
{
	// An OBS older than the one the plugin was built against: OBS 32 and newer refuse the plugin before this runs
	// (when its major.minor is newer than theirs), but older OBS load it and then turn its filter and source away
	// ("Tried to register obs_source_info with size ..."), so the log said "loaded" and the filter was just missing.
	// Only the major version is compared: OBS 31.0 runs a plugin built against 31.1 (same structures).
	if ((int)(obs_get_version() >> 24) < LIBOBS_API_MAJOR_VER) {
		blog(LOG_ERROR,
		     "[nowcaption] NowCaption for OBS %s needs OBS %d or newer, and this is OBS %s: not loaded",
		     PLUGIN_VERSION_STRING, LIBOBS_API_MAJOR_VER, obs_get_version_string());
		return false;
	}
	nc::http_global_init();
	std::string models = module_path(obs_module_config_path("models"));
	std::string fetched = module_path(obs_module_config_path(nc::CATALOGUE_FILE));
	std::string builtin = module_path(obs_module_file("languages.json"));
	os_mkdirs(models.c_str());
	Languages::get().start(models, builtin, fetched, std::string("NowCaption-OBS/") + PLUGIN_VERSION_STRING);
	Languages::get().set_listener(filters_refresh_properties);
	Languages::get().set_logger([](const std::string &what, bool ok, const std::string &error) {
		blog(ok ? LOG_INFO : LOG_WARNING, "[nowcaption] %s: %s", what.c_str(),
		     ok ? "installed" : error.c_str());
	});
	nc::clean_leftovers(models);
	// NowCaption's own Devanagari font, which caption sources put first for Hindi (style/render.h): added for this
	// OBS only, nothing is installed on the system
	std::string font = module_path(obs_module_file(DEVANAGARI_FONT_FILE));
	if (font.empty() || add_own_font(font).empty())
		blog(LOG_WARNING,
		     "[nowcaption] could not add NowCaption's Devanagari font (%s): Hindi uses the system's fonts",
		     font.empty() ? DEVANAGARI_FONT_FILE : font.c_str());
	live::start();
	obs_register_source(&nowcaption_filter_info);
	obs_register_source(&nowcaption_source_info);
	blog(LOG_INFO, "[nowcaption] NowCaption for OBS %s loaded (sherpa-onnx %s); languages in %s",
	     PLUGIN_VERSION_STRING, nc::sherpa_version().c_str(), models.c_str());
	return true;
}

void obs_module_unload(void)
{
	Languages::get().set_listener(nullptr);
	Languages::get().stop();
	live::stop();
	nc::http_global_cleanup();
	blog(LOG_INFO, "[nowcaption] unloaded");
}
