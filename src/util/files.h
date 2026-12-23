// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: files by UTF-8 path on every platform.
#pragma once

#include <cstdio>
#include <filesystem>
#include <string>

namespace nc {

namespace fs = std::filesystem;

inline fs::path upath(const std::string &utf8)
{
	return fs::u8path(utf8);
}

inline std::string ustr(const fs::path &p)
{
	return p.u8string();
}

FILE *open_file(const std::string &utf8_path, const char *mode);
// The file's bytes, at most max (false if it cannot be read or is larger).
bool read_file(const std::string &utf8_path, std::string &out, size_t max);
// Write data beside path, then put it in path's place in one step, so a reader never sees half a file.
bool write_file_replace(const std::string &utf8_path, const std::string &data);

} // namespace nc
