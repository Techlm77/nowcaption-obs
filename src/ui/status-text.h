// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the states of languages and filters, in the words the settings show (from the locale
// files, data/locale/*.ini).
#pragma once

#include "audio/caption-worker.h"
#include "packs/languages.h"

#include <string>

// "Downloading 45% (53 of 118 MB)", "Not downloaded yet...", the error, or "" when ready.
std::string language_status_text(const LanguageState &state, const std::string &title);
// "Loading the speech model...", "Download English...", or "" when captioning.
std::string worker_status_text(WorkerStatus status, const std::string &title);
