// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the desktop app's engine/steady.py, ported (see steady.h).
#include "engine/steady.h"

#include <algorithm>
#include <unordered_map>
#include <utility>

namespace nc {

static const size_t TAIL_WORDS = 48; // the words at the end of the frozen text matched when it is rewritten
static const size_t SLACK = 400;     // characters either side of where they are looked for
static constexpr std::u32string_view MARKS = NC_CJK_CLOSE NC_CJK_OPEN U".,?!;:…\"'()[]¿¡«»“”‘’-";

static bool whole_at_end(const u32 &text)
{
	if (text.empty())
		return true;
	char32_t c = text.back();
	return in_set(CJK_CLOSE, c) || is_cjk(c);
}

static bool whole_before(const u32 &text, size_t at)
{
	return text[at] == U' ' || (in_set(CJK_CLOSE, text[at]) && at > 0 && is_cjk(text[at - 1]));
}

static size_t common_prefix(const u32 &a, size_t a0, const u32 &b, size_t b0)
{
	size_t i = 0;
	while (a0 + i < a.size() && b0 + i < b.size() && a[a0 + i] == b[b0 + i])
		i++;
	return i;
}

static u32 bare(const u32 &word)
{
	u32 s = strip_chars(word, MARKS);
	return s.empty() ? word : s;
}

struct Span {
	size_t a, b;
};

// \S+ runs of text[lo:end]
static std::vector<Span> word_spans(const u32 &text, size_t lo, size_t end)
{
	std::vector<Span> out;
	end = std::min(end, text.size());
	size_t i = lo;
	while (i < end) {
		while (i < end && is_space(text[i]))
			i++;
		size_t j = i;
		while (j < end && !is_space(text[j]))
			j++;
		if (j > i)
			out.push_back({i, j});
		i = j;
	}
	return out;
}

static bool alnum_str(const u32 &s)
{
	if (s.empty())
		return false;
	for (char32_t c : s)
		if (!is_alnum(c))
			return false;
	return true;
}

size_t realigned(const u32 &kept, const u32 &raw)
{
	std::vector<Span> tail = word_spans(kept, 0, kept.size());
	if (tail.size() > TAIL_WORDS + 1)
		tail.erase(tail.begin(), tail.end() - (TAIL_WORDS + 1));
	bool whole = tail.size() <= TAIL_WORDS; // kept's start must then be raw's start too
	if (!whole)
		tail.erase(tail.begin());
	std::vector<u32> pattern;
	for (auto &m : tail)
		pattern.push_back(bare(kept.substr(m.a, m.b - m.a)));
	size_t lo = 0;
	if (!whole) {
		size_t end = tail[0].a > SLACK ? tail[0].a - SLACK : 0;
		if (end > 0) {
			size_t p = raw.rfind(U' ', end - 1);
			lo = p == u32::npos ? 0 : p + 1;
		}
	}
	std::vector<Span> spans = word_spans(raw, lo, kept.size() + SLACK);
	std::unordered_map<u32, long> ids;
	std::vector<long> codes;
	for (auto &s : spans) {
		u32 w = bare(raw.substr(s.a, s.b - s.a));
		auto it = ids.find(w);
		long id;
		if (it == ids.end()) {
			id = (long)ids.size();
			ids.emplace(w, id);
		} else {
			id = it->second;
		}
		codes.push_back(id);
	}
	size_t n = spans.size();
	std::vector<long> row(n + 1), next(n + 1);
	for (size_t j = 0; j <= n; j++)
		row[j] = whole ? (long)j : 0;
	for (auto &w : pattern) {
		auto it = ids.find(w);
		long id = it == ids.end() ? -1 : it->second;
		next[0] = row[0] + 1;
		for (size_t j = 1; j <= n; j++)
			next[j] = std::min(row[j] + 1, row[j - 1] + (codes[j - 1] != id ? 1 : 0));
		for (size_t j = 1; j <= n; j++)
			next[j] = std::min(next[j], next[j - 1] + 1); // a run of insertions
		std::swap(row, next);
	}
	long last = -1;
	if (!pattern.empty()) {
		auto it = ids.find(pattern.back());
		last = it == ids.end() ? -1 : it->second;
	}
	auto ends = [&](size_t j) {
		return j ? spans[j - 1].b : lo;
	};
	size_t j = 0;
	bool first = true;
	long b0 = 0, b1 = 0;
	size_t b2 = 0;
	for (size_t k = 0; k <= n; k++) {
		long k0 = row[k], k1 = (k && codes[k - 1] == last) ? 0 : 1;
		size_t e = ends(k);
		size_t k2 = e > kept.size() ? e - kept.size() : kept.size() - e;
		if (first || k0 < b0 || (k0 == b0 && (k1 < b1 || (k1 == b1 && k2 < b2)))) {
			first = false;
			b0 = k0;
			b1 = k1;
			b2 = k2;
			j = k;
		}
	}
	if (!kept.empty() && kept.back() == U' ')
		return j < n ? spans[j].a : raw.size();
	if (!j)
		return lo ? lo - 1 : 0;
	size_t end = spans[j - 1].b;
	if (!kept.empty() && !in_set(MARKS, kept.back())) { // the marks after the matching word are shown after kept's
		u32 word = raw.substr(spans[j - 1].a, end - spans[j - 1].a);
		size_t stripped = rstrip_chars(word, MARKS).size();
		end -= std::min(word.size() - stripped, word.size() - 1);
	}
	return end;
}

void SteadyText::reset()
{
	raw_.clear();
	kept_.clear();
	at_ = 0;
	since_.clear();
	short_ = false;
	open_ = false;
}

void SteadyText::hold(size_t n)
{
	long k = std::min((long)n - (long)kept_.size(), (long)raw_.size() - (long)at_);
	if (k > 0) {
		keep((size_t)k);
		open_ = alnum_str(raw_.substr(at_ - 1, 2));
	}
}

u32 SteadyText::update(const u32 &raw, double now)
{
	freeze(now);
	size_t n = kept_.size(), at;
	if (raw.compare(0, n, kept_) == 0 && raw.size() >= n && !grows(raw, n)) {
		at = n; // as nearly always: no frozen word changed
		short_ = false;
	} else if (!short_ && raw.size() >= at_ && raw.compare(0, at_, raw_, 0, at_) == 0 && !grows(raw, at_)) {
		at = at_; // a rewrite of frozen words, unchanged since the last update
	} else {
		at = realigned(kept_, raw);
		short_ = at >= raw.size();
	}
	size_t same = common_prefix(raw_, at_, raw, at);
	since_.resize(std::min(same, since_.size()));
	long more = (long)raw.size() - (long)at - (long)same;
	for (long i = 0; i < more; i++)
		since_.push_back(now);
	raw_ = raw;
	at_ = at;
	return text();
}

bool SteadyText::grows(const u32 &raw, size_t at) const
{
	return !open_ && at < raw.size() && is_alnum(raw[at]) && !kept_.empty() && is_alnum(kept_.back());
}

void SteadyText::freeze(double now)
{
	size_t k = std::upper_bound(since_.begin(), since_.end(), now - hold_s_) - since_.begin();
	if (!k)
		return;
	u32 tail = raw_.substr(std::min(at_, raw_.size()));
	if (!(k == tail.size() && whole_at_end(tail))) {
		size_t j = tail.empty() ? 0 : std::min(k, tail.size() - 1);
		while (j > 0 && !whole_before(tail, j))
			j--;
		k = j;
	}
	if (k > 0) {
		keep(k);
		open_ = false;
	}
}

void SteadyText::keep(size_t k)
{
	kept_ += raw_.substr(at_, k);
	at_ += k;
	since_.erase(since_.begin(), since_.begin() + (long)std::min(k, since_.size()));
}

} // namespace nc
