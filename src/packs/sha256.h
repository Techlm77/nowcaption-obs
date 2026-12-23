// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: SHA-256 (FIPS 180-4), to check downloads and installed files.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace nc {

class Sha256 {
public:
	Sha256();
	void update(const void *data, size_t n);
	std::string hex(); // finishes; call once

private:
	void block(const uint8_t *p);
	uint32_t h_[8];
	uint8_t buf_[64];
	size_t used_ = 0;
	uint64_t bytes_ = 0;
};

// The file's SHA-256 in hex, or "" if it cannot be read or cancelled() says stop (asked between pieces);
// progress(bytes) after each piece.
std::string sha256_file(const std::string &path, const std::function<bool()> &cancelled = nullptr,
			const std::function<void(uint64_t)> &progress = nullptr);

} // namespace nc
