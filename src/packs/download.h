// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: one https download with libcurl, into a file or memory, cut off at a size limit, its
// SHA-256 worked out on the way. Redirects are followed to https addresses only (GitHub and Hugging Face send
// downloads on to another one). Blocks: run it on a thread of its own.
#pragma once

#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>

namespace nc {

struct DownloadOptions {
	std::string user_agent = "NowCaption-OBS";
	bool allow_http = false;                     // tests only: a plain http address (a local test server)
	std::function<bool()> cancelled;             // asked as it goes
	std::function<void(uint64_t done)> progress; // bytes so far
};

enum class DownloadError { None, NotHttps, Failed, TooLarge, WriteFailed, Cancelled };

struct DownloadResult {
	DownloadError error = DownloadError::None;
	std::string why; // for Failed: what went wrong, in plain words ("it was not found")
	uint64_t bytes = 0;
	std::string sha256; // of the bytes received
};

// Into file (if not null) or memory; more than limit bytes is TooLarge.
DownloadResult http_download(const std::string &url, FILE *file, std::string *memory, uint64_t limit,
			     const DownloadOptions &options);

void http_global_init();
void http_global_cleanup();

} // namespace nc
