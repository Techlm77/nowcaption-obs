// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the Captioner from audio to lines: the stream, its warm-up, decoding, line ends at
// pauses, and the restarts after digital silence (the desktop app's engine/captioner.py, ported line by line;
// see captioner.h). captioner-lines.cpp makes the lines into the caption passage; captioner-watch.cpp is the
// overlap fix.
#include "engine/captioner.h"

#include "engine/words.h"

#include <algorithm>
#include <cmath>

namespace nc {

static const size_t WARM = 15360;  // int(WARMUP_S * RATE)
static const size_t FLUSH = 12800; // int(0.8 * RATE)
static constexpr std::u32string_view LATE_SET = U".?!,;:…»)" NC_CJK_CLOSE NC_ARABIC_MARKS NC_DEVANAGARI_MARKS;
static constexpr std::u32string_view PHRASE_SET = U".,?!;:…" NC_CJK_CLOSE NC_ARABIC_MARKS NC_DEVANAGARI_MARKS;
static constexpr std::u32string_view OPENER_BEFORE = U"¿¡(«\"“";

// LATE_MARKS.match(s): whitespace, then marks that end at whitespace or the end of s.
static bool late_marks(const u32 &s, u32 &marks, size_t &end)
{
	size_t i = 0, n = s.size();
	while (i < n && is_space(s[i]))
		i++;
	size_t j = i;
	while (j < n && in_set(LATE_SET, s[j]))
		j++;
	if (j == i || (j < n && !is_space(s[j])))
		return false;
	marks = s.substr(i, j - i);
	end = j;
	return true;
}

// OPENERS.sub(r' \1', s): a space before ¿ and ¡ written straight after a word or mark.
static u32 openers(const u32 &s)
{
	u32 out;
	out.reserve(s.size() + 4);
	for (size_t i = 0; i < s.size(); i++) {
		if (i > 0 && (s[i] == U'¿' || s[i] == U'¡') && !is_space(s[i - 1]) && !in_set(OPENER_BEFORE, s[i - 1]))
			out.push_back(U' ');
		out.push_back(s[i]);
	}
	return out;
}

// Where a running line longer than MAX_LINE ends (0: not yet, it is one word still growing).
static size_t line_cut(const u32 &text)
{
	const size_t max_line = Captioner::MAX_LINE;
	size_t cut = 0;
	size_t p = text.substr(0, max_line).rfind(U' ');
	if (p != u32::npos) {
		cut = p + 1;
	} else {
		size_t q = text.find(U' ');
		cut = q == u32::npos ? 0 : q + 1;
	}
	if (cut && has_cjk(text)) {
		size_t endpos = std::min(text.size(), max_line + 1), last = 0;
		for (size_t i = max_line / 2; i + 2 <= endpos; i++)
			if (in_set(PHRASE_SET, text[i]) && text[i + 1] == U' ')
				last = i + 2;
		if (last)
			cut = last;
	}
	return cut;
}

Captioner::Captioner(Recognizer *rec, Punctuation *punct, bool cased, UpdateFn on_update, LineFn on_line, ClockFn clock,
		     bool keep_raw, bool tight)
	: rec_(rec),
	  punct_(punct),
	  cased_(cased),
	  on_update_(std::move(on_update)),
	  on_line_(std::move(on_line)),
	  clock_(std::move(clock)),
	  keep_raw_(keep_raw),
	  tight_(tight)
{
	stream_ = rec_->create_stream();
	if (rec_->rewrites())
		steady_ = std::make_unique<SteadyText>();
	watch_reset();
}

void Captioner::feed(const int16_t *pcm, size_t n)
{
	bool any = false;
	for (size_t i = 0; i < n && !any; i++)
		any = pcm[i] != 0;
	if (!any) {
		silent_for_ += (double)n / RATE;
		if (silent_for_ < SILENCE_FLUSH_S) {
			std::vector<float> zeros(n, 0.0f);
			decode(zeros.data(), n);
			return;
		}
		flush(); // push the model's lookahead through once, then stay idle
		return;
	}
	silent_for_ = 0.0;
	flushed_ = false;
	std::vector<float> x(n);
	for (size_t i = 0; i < n; i++)
		x[i] = (float)pcm[i] / 32768.0f;
	decode(x.data(), n);
}

void Captioner::flush()
{
	if (flushed_)
		return;
	flushed_ = true;
	std::vector<float> zeros(FLUSH, 0.0f);
	decode(zeros.data(), zeros.size(), true);
	if (silent_for_ >= SILENCE_FLUSH_S && result_ && !result_->empty() && !has_words(partial_))
		restart_after_silence();
}

void Captioner::restart_after_silence()
{
	restart(!steady_);
}

void Captioner::cut()
{
	flush(); // the model's lookahead: the last words come out and end their line
	partial_.clear();
	partial_since_.reset();
	quiet_ = 0.0;
	silent_for_ = 0.0;
	if (primed_ && fed_ > WARMUP_S) // the stream has heard something since it was made and warmed up
		restart(true);
}

void Captioner::clear()
{
	recent_.clear();
	first_ = settled_ = 0;
	shown_.clear();
	live_.clear();
	live_input_.reset();
	live_exact_ = true;
	raw_.clear();
	done_ = 0;
	partial_.clear();
	quiet_ = 0.0;
	partial_since_.reset();
	silent_for_ = 0.0;
	flushed_ = true;
	if (on_update_)
		on_update_(U"");
	stream_ = rec_->create_stream();
	primed_ = false;
	result_.reset();
	fed_ = 0.0;
	if (steady_)
		steady_->reset();
	watch_reset();
}

void Captioner::finish()
{
	commit_partial();
	caption_text();
	settle_lines(0);
}

void Captioner::read()
{
	u32 r = rec_->result(*stream_);
	if (cased_)
		r = spaced(openers(r));
	if (steady_)
		r = steady_->update(r, fed_);
	result_ = std::move(r);
}

void Captioner::decode(const float *samples, size_t n, bool force)
{
	if (!primed_) { // silence in front of the stream's first block: see WARMUP_S
		primed_ = true;
		std::vector<float> warm(WARM + n, 0.0f);
		std::copy(samples, samples + n, warm.begin() + (long)WARM);
		rec_->accept(*stream_, warm.data(), warm.size());
		fed_ += WARMUP_S;
	} else {
		rec_->accept(*stream_, samples, n);
	}
	fed_ += (double)n / RATE;
	bool ran = false;
	while (rec_->is_ready(*stream_)) {
		rec_->decode(*stream_);
		ran = true;
	}
	if (ran || !result_)
		read();
	if (!force)
		watch(samples, n);
	const u32 text = *result_;
	u32 fresh = done_ < text.size() ? text.substr(done_) : U"";
	bool committed = false;
	u32 marks;
	size_t late_end = 0;
	if (cased_ && late_marks(fresh, marks, late_end)) { // the end of the newest finished line's sentence
		if (count() > settled_)
			end_line(marks);
		done_ += late_end;
		fresh = done_ < text.size() ? text.substr(done_) : U"";
		if (steady_)
			steady_->hold(done_);
	}
	quiet_ = fresh != partial_ ? 0.0 : quiet_ + (double)n / RATE;
	if (has_words(fresh) && (force || quiet_ >= PAUSE_S || fresh.size() > MAX_LINE)) {
		size_t cut = fresh.size();
		if (!force && fresh.size() > MAX_LINE)
			cut = line_cut(fresh);
		if (cut) {
			u32 raw = strip(fresh.substr(0, cut));
			if (!raw.empty())
				add_line(raw);
			done_ += cut;
			fresh = fresh.substr(cut);
			committed = true;
			if (steady_) // a finished line never changes
				steady_->hold(done_);
			size_t limit = steady_ ? BEAM_RESET_CHARS : STREAM_RESET_CHARS;
			if (text.size() > limit && !has_words(fresh)) // bound the stream's text at a natural break
				restart(false);
		}
	}
	if (committed || fresh != partial_) {
		if (!has_words(fresh))
			partial_since_.reset();
		else if (committed || !has_words(partial_))
			partial_since_ = now();
		partial_ = fresh;
		if (on_update_)
			on_update_(caption_text(!committed));
	}
}

void Captioner::restart(bool new_stream)
{
	if (new_stream)
		stream_ = rec_->create_stream();
	else
		rec_->reset(*stream_);
	done_ = 0;
	result_.reset();
	watch_reset();
	if (steady_)
		steady_->reset();
	if (new_stream || steady_) {
		std::vector<float> zeros(WARM, 0.0f);
		rec_->accept(*stream_, zeros.data(), zeros.size());
		fed_ = WARMUP_S;
		while (rec_->is_ready(*stream_))
			rec_->decode(*stream_);
	}
}

} // namespace nc
