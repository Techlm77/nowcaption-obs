// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: files by UTF-8 path (see files.h).
#include "util/files.h"

#include "platform/platform.h"

#include <system_error>

namespace nc {

FILE *open_file(const std::string &utf8_path, const char *mode)
{
	return platform::open_file(utf8_path, mode);
}

bool read_file(const std::string &utf8_path, std::string &out, size_t max)
{
	FILE *f = open_file(utf8_path, "rb");
	if (!f)
		return false;
	out.clear();
	char buf[65536];
	size_t n;
	bool ok = true;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
		if (out.size() + n > max) {
			ok = false;
			break;
		}
		out.append(buf, n);
	}
	if (ferror(f))
		ok = false;
	fclose(f);
	return ok;
}

bool write_file_replace(const std::string &utf8_path, const std::string &data)
{
	std::string part = utf8_path + ".part";
	FILE *f = open_file(part, "wb");
	if (!f)
		return false;
	bool ok = fwrite(data.data(), 1, data.size(), f) == data.size();
	ok = (fclose(f) == 0) && ok;
	std::error_code ec;
	if (ok)
		fs::rename(upath(part), upath(utf8_path), ec);
	if (!ok || ec) {
		fs::remove(upath(part), ec);
		return false;
	}
	return true;
}

} // namespace nc
