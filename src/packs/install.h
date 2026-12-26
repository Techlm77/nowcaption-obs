// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: downloading, checking and installing the languages. This is the only part of the plugin
// that goes online, and only when the user presses Download (or Check for new languages). Nothing is sent but
// the requests for the files; audio never leaves the computer.
//
// As the desktop app's installer.py: an address is always a fixed base plus a file name from the catalogue
// (checked against nowcaption-<language>-v<N>.tar.gz); a download is cut off at the size the catalogue gives.
// A pack is installed only if
//   1. the download's SHA-256 is the one in the catalogue;
//   2. the archive holds just one folder, named like the pack, with only plain regular files (tar.h);
//   3. every file is named in the pack's manifest (or is the manifest, or SHA256SUMS), and has the size and
//      SHA-256 the manifest gives;
// and then the folder is renamed into place in one step and the download deleted. Anything else leaves
// everything as it was, with the reason in plain words. Every function here blocks: run it on a thread.
#pragma once

#include "packs/catalogue.h"

#include <cstdint>
#include <functional>
#include <string>

namespace nc {

extern const char *PACKS_BASE_URL; // the NowCaption app's language-packs release
extern const char *CATALOGUE_FILE; // languages-5.json: see packs/catalogue.cpp

struct InstallCallbacks {
	std::function<void(const char *stage, double fraction)> progress; // stage: "download" or "install"
	std::function<bool()> cancelled;
	std::string user_agent = "NowCaption-OBS";
	bool allow_http = false; // tests only: a plain http address (a local test server)
};

bool fetch_catalogue(const std::string &base, std::string &data, const InstallCallbacks &cb, std::string *error);
bool install_pack(const Offer &offer, const std::string &models_dir, const std::string &base,
		  const InstallCallbacks &cb, std::string *error);
bool install_english(const std::string &models_dir, const std::string &base, const InstallCallbacks &cb,
		     std::string *error);
// Unpack and check an archive already downloaded and checked against offer (install_pack's second half).
bool unpack_pack(const Offer &offer, const std::string &archive, const std::string &models_dir,
		 const InstallCallbacks &cb, std::string *error);
// Delete what an interrupted install left in models_dir. Only while no install is running.
void clean_leftovers(const std::string &models_dir);
std::string megabytes(uint64_t n); // "118 MB"

} // namespace nc
