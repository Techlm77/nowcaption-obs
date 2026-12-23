// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the Captioner's lines made into the caption passage (the desktop app's
// engine/captioner.py, ported line by line). The newest LIVE_LINES finished lines and the words being spoken
// are punctuated together, so phrases split at pauses still read as sentences; older lines keep the
// punctuation they were shown with, so text on screen never jumps.
#include "engine/captioner.h"

#include "engine/words.h"

#include <algorithm>

namespace nc {

// Sentence case for all-lower or all-upper text; mixed case is kept.
static u32 tidy(const u32 &input)
{
	u32 text = strip(input);
	if (text.empty() || (!is_upper(text) && !is_lower(text)))
		return text;
	text = lower(text);
	for (size_t k = 0; k < text.size(); k++) // re.sub(r"\bi\b", "I", ...)
		if (text[k] == U'i' && (k == 0 || !is_word(text[k - 1])) &&
		    (k + 1 == text.size() || !is_word(text[k + 1])))
			text[k] = U'I';
	text[0] = to_upper(text[0]);
	return text;
}

u32 Captioner::format(const u32 &input)
{
	u32 text = strip(input);
	if (cased_)
		return spell(text);
	if (punct_ && !text.empty() && (is_lower(text) || is_upper(text))) {
		std::string out;
		if (punct_->add(to_utf8(lower(text)), out))
			return spell(rstrip_chars(from_utf8(out), U",;"));
		punct_ = nullptr; // keep captioning without punctuation rather than stop
		punct_failed_ = true;
	}
	return spell(tidy(text));
}

u32 Captioner::spell(const u32 &text) const
{
	return fixes_ ? join(fixes_.spelled(split(text))) : text;
}

u32 Captioner::heard(const u32 &raw) const
{
	return fixes_ ? fixes_.heard(raw) : raw;
}

void Captioner::set_fixes(const WordFixes &fixes)
{
	fixes_ = fixes;
	live_input_.reset(); // punctuate the live passage again, now with the new list
	if (on_update_ && (has_words(partial_) || count() > settled_))
		on_update_(caption_text());
}

void Captioner::commit_partial()
{
	u32 raw = strip(partial_);
	if (!raw.empty())
		add_line(raw);
	partial_.clear();
	partial_since_.reset();
}

void Captioner::add_line(const u32 &raw)
{
	if (keep_raw_)
		raw_.push_back(raw);
	recent_.push_back({partial_since_ ? *partial_since_ : now(), heard(raw)});
	if (count() - settled_ > DISPLAY_LINES + LIVE_LINES)
		settle_lines(LIVE_LINES); // nothing is showing captions: memory stays bounded all the same
}

void Captioner::settle_lines(size_t live)
{
	while (count() - settled_ > live) {
		Line line = recent_[settled_ - first_];
		u32 text = settle(line);
		if (on_line_)
			on_line_(line.ts, unspaced(text, tight_));
		shown_.push_back(text);
		settled_++;
		live_input_.reset();
	}
	if (shown_.size() > DISPLAY_LINES)
		shown_.erase(shown_.begin(), shown_.end() - (long)DISPLAY_LINES);
	size_t keep = std::max(first_, settled_ ? settled_ - 1 : 0); // the newest settled line is context
	recent_.erase(recent_.begin(), recent_.begin() + (long)(keep - first_));
	first_ = keep;
}

u32 Captioner::settle(const Line &line)
{
	size_t n = word_count(line.raw);
	if (live_.size() >= n) {
		u32 text = join(live_, 0, n);
		live_.erase(live_.begin(), live_.begin() + (long)n);
		return text;
	}
	live_.clear();
	return format(line.raw);
}

void Captioner::end_line(const u32 &marks)
{
	long at = (long)count() - 1 - (long)first_;
	if (at < (long)settled_ - (long)first_)
		return;
	recent_[(size_t)at].raw += marks;
	if (keep_raw_ && !raw_.empty())
		raw_.back() += marks;
}

u32 Captioner::caption_text(bool growing)
{
	if (!live_exact_ && live_input_ && count() - settled_ > LIVE_LINES) {
		live_ = punctuated(live_input_->first, live_input_->second); // lines freeze fully punctuated
		live_exact_ = true;
	}
	settle_lines(LIVE_LINES);
	std::vector<u32> context;
	if (settled_ > first_)
		context = split(recent_[settled_ - first_ - 1].raw);
	std::vector<u32> words;
	for (size_t i = settled_ - first_; i < recent_.size(); i++)
		for (auto &w : split(recent_[i].raw))
			words.push_back(w);
	for (auto &w : split(heard(strip(partial_))))
		words.push_back(w);
	Key key{context, words};
	bool same = live_input_ && key == *live_input_;
	if (!same || !(growing || live_exact_)) {
		std::optional<std::vector<u32>> out;
		if (growing && !same)
			out = grown(key);
		live_exact_ = !out;
		live_ = out ? *out : punctuated(key.first, key.second);
		live_input_ = std::move(key);
	}
	long oldest = (long)count() - (long)DISPLAY_LINES;
	long start = std::max(0L, oldest - ((long)settled_ - (long)shown_.size()));
	std::vector<u32> parts;
	for (size_t i = (size_t)start; i < shown_.size(); i++)
		if (!shown_[i].empty())
			parts.push_back(shown_[i]);
	parts.insert(parts.end(), live_.begin(), live_.end());
	return join(parts);
}

std::vector<u32> Captioner::punctuated(const std::vector<u32> &context, const std::vector<u32> &words)
{
	if (words.empty())
		return {};
	std::vector<u32> all(context);
	all.insert(all.end(), words.begin(), words.end());
	std::vector<u32> out = split(format(join(all)));
	if (out.size() == context.size() + words.size())
		return std::vector<u32>(out.begin() + (long)context.size(), out.end());
	return split(format(join(words)));
}

static u32 capitalised(const u32 &w)
{
	if (w.empty())
		return w;
	u32 out(w);
	out[0] = to_upper(out[0]);
	return out;
}

std::optional<std::vector<u32>> Captioner::grown(const Key &key)
{
	if (!live_input_ || key.second.empty())
		return std::nullopt;
	const Key &old = *live_input_;
	if (old.first != key.first || old.second.size() != key.second.size() ||
	    !std::equal(old.second.begin(), old.second.end() - 1, key.second.begin()))
		return std::nullopt;
	const u32 &before = old.second.back(), &after = key.second.back();
	u32 shown = live_.size() == old.second.size() ? live_.back() : U"";
	u32 core = rstrip_chars(shown, U".,?!");
	if (after.compare(0, before.size(), before) != 0 || lower(core) != before)
		return std::nullopt;
	u32 word;
	if (core == before)
		word = after;
	else if (core == capitalised(before) && before != U"i") // "I" may grow into "it"
		word = capitalised(after);
	else
		return std::nullopt;
	std::vector<u32> out(live_.begin(), live_.end() - 1);
	out.push_back(word + shown.substr(core.size()));
	return fixes_ ? fixes_.spelled(out) : out; // it may have grown into a listed word
}

std::vector<std::pair<double, u32>> Captioner::pending_lines()
{
	std::vector<Line> pending(recent_.begin() + (long)(settled_ - first_), recent_.end());
	if (has_words(partial_))
		pending.push_back({partial_since_ ? *partial_since_ : now(), heard(strip(partial_))});
	std::vector<std::pair<double, u32>> out;
	size_t offset = 0;
	for (size_t i = 0; i < pending.size(); i++) {
		size_t end = i + 1 == pending.size() ? live_.size() : offset + word_count(pending[i].raw);
		out.emplace_back(pending[i].ts, unspaced(join(live_, offset, end), tight_));
		offset = end;
	}
	return out;
}

u32 Captioner::raw_text() const
{
	std::vector<u32> all(raw_);
	all.push_back(strip(partial_));
	return unspaced(strip(join(all)), tight_);
}

} // namespace nc
