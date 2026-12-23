// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: states in the words the settings show (see status-text.h).
#include "ui/status-text.h"

#include "packs/install.h"

#include <obs-module.h>

#include <cstdio>

std::string language_status_text(const LanguageState &s, const std::string &title)
{
	char buf[512];
	switch (s.kind) {
	case LanguageState::Downloading:
		snprintf(buf, sizeof(buf), obs_module_text("Status.Downloading"), title.c_str(),
			 (int)(s.fraction * 100), nc::megabytes((uint64_t)(s.fraction * (double)s.bytes)).c_str(),
			 nc::megabytes(s.bytes).c_str());
		return buf;
	case LanguageState::Installing:
		snprintf(buf, sizeof(buf), obs_module_text("Status.Installing"), title.c_str(),
			 (int)(s.fraction * 100));
		return buf;
	case LanguageState::Failed:
		return s.error;
	case LanguageState::NotDownloaded:
		snprintf(buf, sizeof(buf), obs_module_text("Status.NotDownloaded"), title.c_str(),
			 nc::megabytes(s.bytes).c_str());
		return buf;
	default:
		return "";
	}
}

std::string worker_status_text(WorkerStatus status, const std::string &title)
{
	char buf[512];
	switch (status) {
	case WorkerStatus::NeedsDownload:
		snprintf(buf, sizeof(buf), obs_module_text("Status.NeedsDownload"), title.c_str());
		return buf;
	case WorkerStatus::Loading:
		return obs_module_text("Status.Loading");
	case WorkerStatus::LoadFailed:
		return obs_module_text("Status.LoadFailed");
	default:
		return "";
	}
}
