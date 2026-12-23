// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: captions shared between filters and caption sources (see caption-feed.h).
#include "outputs/caption-feed.h"

#include <map>

void CaptionFeed::set_passage(const std::string &passage, double now)
{
	std::lock_guard<std::mutex> lock(m_);
	if (passage == s_.passage)
		return;
	s_.passage = passage;
	s_.version++;
	s_.changed = now;
}

void CaptionFeed::set_status(const std::string &status)
{
	std::lock_guard<std::mutex> lock(m_);
	if (status == s_.status)
		return;
	s_.status = status;
	s_.version++;
}

void CaptionFeed::set_info(const std::string &language, const std::string &source_name)
{
	std::lock_guard<std::mutex> lock(m_);
	s_.language = language;
	s_.source_name = source_name;
}

CaptionSnapshot CaptionFeed::snapshot()
{
	std::lock_guard<std::mutex> lock(m_);
	return s_;
}

namespace feeds {

static std::mutex m;
static std::map<std::string, std::weak_ptr<CaptionFeed>> all;

void publish(const std::string &source_uuid, const std::shared_ptr<CaptionFeed> &feed)
{
	std::lock_guard<std::mutex> lock(m);
	auto it = all.find(source_uuid);
	if (it != all.end() && !it->second.expired() && it->second.lock() != feed)
		return; // the first NowCaption filter on a source is the one shown
	all[source_uuid] = feed;
}

void withdraw(const std::string &source_uuid, const CaptionFeed *feed)
{
	std::lock_guard<std::mutex> lock(m);
	auto it = all.find(source_uuid);
	if (it != all.end()) {
		auto f = it->second.lock();
		if (!f || f.get() == feed)
			all.erase(it);
	}
}

std::shared_ptr<CaptionFeed> find(const std::string &source_uuid)
{
	std::lock_guard<std::mutex> lock(m);
	auto it = all.find(source_uuid);
	return it == all.end() ? nullptr : it->second.lock();
}

} // namespace feeds
