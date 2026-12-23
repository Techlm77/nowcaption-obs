// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: an installed language pack, as its manifest.json describes it. Every language but
// English is a pack: a folder nowcaption-<language>-v<N>/ with the model's files and a manifest naming each
// with its size and SHA-256. A pack counts as installed only when every file is there at that size (the
// SHA-256s are checked once, at install). The checks are the desktop app's packs.py.
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace nc {

struct PackFile {
	std::string name, sha256;
	uint64_t bytes = 0;
};

struct Source {
	std::string use, name, licence;
};

struct Pack {
	std::string id, language, name, folder, writes, licence, hotwords;
	int version = 0;
	double hotwords_score = -1; // -1: the pack gives none
	std::vector<PackFile> files;
	std::vector<Source> sources;
	// The model writes its own capitals or punctuation, so its words are shown as written.
	bool cased() const;
};

bool parse_manifest(const std::string &data, const std::string &folder_name, Pack &out, std::string *error);
// The pack in folder, or nothing if it is not complete (a file missing or of another size).
std::optional<Pack> read_pack(const std::string &folder);
// The newest complete pack of each language in models_dir.
std::map<std::string, Pack> installed_packs(const std::string &models_dir);

} // namespace nc
