// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the list of languages that can be downloaded (languages-5.json, "the catalogue"): each
// language's newest pack, its file, size and SHA-256. A copy comes with the plugin (data/languages.json); the
// live one is fetched only when the user asks. Only a file name is ever taken from a catalogue, never an
// address. The checks are the desktop app's catalogue.py.
#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace nc {

struct Offer {
	std::string id, language, name, native, file, sha256, licence;
	int version = 0;
	uint64_t bytes = 0, unpacked_bytes = 0;
	double wer_youtube = -1, cer_youtube = -1;
};

struct Catalogue {
	std::string updated;
	std::map<std::string, Offer> offers; // by language code: the newest of each
};

// false and *error set if data is not a catalogue this plugin can read; a single bad entry is left out.
bool parse_catalogue(const std::string &data, Catalogue &out, std::string *error);
std::string language_title(const std::string &name, const std::string &native); // "French (Français)"

} // namespace nc
