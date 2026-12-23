// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: unpacking a language pack's archive (tar, gzip-compressed or not) safely. The archive
// must hold just one folder with only regular files in it, each with a plain name: no links, devices, other
// folders or paths elsewhere (the desktop app's installer.members). Anything else stops the unpacking, so a
// file is never written outside the folder given.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>

namespace nc {

enum class TarError { None, Damaged, Unexpected, TooLarge, WriteFailed, Cancelled };

struct TarResult {
	TarError error = TarError::None;
	std::string detail;                    // for Unexpected: the entry's name
	std::map<std::string, uint64_t> files; // what was unpacked: name -> bytes
};

// Unpack archive's folder `folder` into dest_dir/folder (which must exist), at most max_total bytes in all.
TarResult unpack_tar(const std::string &archive, const std::string &folder, const std::string &dest_dir,
		     uint64_t max_total, const std::function<bool()> &cancelled,
		     const std::function<void(uint64_t done)> &progress);

} // namespace nc
