// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: which language to caption by default, from the language OBS shows its own words in
// (OBS starts in the system's language), so a Spanish or Chinese user isn't greeted with English.
#pragma once

#include <string>
#include <vector>

namespace nc {

// obs_locale: OBS's locale, such as "es-ES", "zh-CN", "pt-BR" or "en-GB". available: the language codes
// NowCaption offers ("en", "es", "zh"...). Returns the locale's language when NowCaption offers it, else "en".
std::string speech_language_for(const std::string &obs_locale, const std::vector<std::string> &available);

} // namespace nc
