// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions shared between the NowCaption filter that hears them and the caption
// sources that show them. Each filter publishes a CaptionFeed under the UUID of the audio source it is on;
// a caption source reads the feed of the audio source it was set to show.
#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

struct CaptionSnapshot {
	std::string passage;  // the caption passage, UTF-8, words split at spaces (Chinese: one per character)
	uint64_t version = 0; // grows with every change
	double changed = 0;   // when the words last changed (seconds, os_gettime_ns)
	std::string status;   // why there are no captions (a language to download...), or ""
	std::string language;
	std::string source_name;
};

class CaptionFeed {
public:
	void set_passage(const std::string &passage, double now);
	void set_status(const std::string &status);
	void set_info(const std::string &language, const std::string &source_name);
	CaptionSnapshot snapshot();

private:
	std::mutex m_;
	CaptionSnapshot s_;
};

namespace feeds {
void publish(const std::string &source_uuid, const std::shared_ptr<CaptionFeed> &feed);
void withdraw(const std::string &source_uuid, const CaptionFeed *feed);
std::shared_ptr<CaptionFeed> find(const std::string &source_uuid);
} // namespace feeds
