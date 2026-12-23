// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the default caption language from OBS's locale (see locale-language.h).
#include "packs/locale-language.h"

#include <algorithm>
#include <cctype>

namespace nc {

std::string speech_language_for(const std::string &obs_locale, const std::vector<std::string> &available)
{
	std::string code;
	for (char ch : obs_locale) {
		if (ch == '-' || ch == '_')
			break;
		if (!std::isalpha((unsigned char)ch))
			return "en";
		code += (char)std::tolower((unsigned char)ch);
	}
	if (code.size() < 2 || code.size() > 3)
		return "en";
	return std::find(available.begin(), available.end(), code) != available.end() ? code : "en";
}

} // namespace nc
