// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the Captioner's overlap fix (the desktop app's Captioner.unstick, ported). Two people
// talking at once: the model follows the louder voice, and when that voice stops it can ignore the one still
// talking until the overlap leaves its memory of the last 5.6 s of sound, so captions stopped for 5 to 8 s.
// After STALL_S of sound as loud as the speech words came with and no new word, the last STALL_BACK_S of
// sound is decoded again on a fresh stream; if that finds words, captions go on from it. Only when words were
// coming, and at most once in STALL_EVERY_S: music and noise rarely give words that fast.
#include "engine/captioner.h"

#include <algorithm>
#include <cmath>

namespace nc {

static const size_t WARM = 15360; // int(WARMUP_S * RATE)

void Captioner::watch_reset()
{
	heard_text_.reset();
	no_word_ = stall_ = 0.0;
	stall_wait_ = STALL_S;
	recent_audio_.clear();
	recent_len_ = 0;
	energy_.clear();
	energy_sum_ = 0.0;
	energy_len_ = 0;
	words_ = 0;
	word_times_.clear();
}

void Captioner::watch(const float *samples, size_t n)
{
	recent_audio_.emplace_back(samples, samples + n);
	recent_len_ += n;
	while ((double)(recent_len_ - recent_audio_.front().size()) >= STALL_BACK_S * RATE) {
		recent_len_ -= recent_audio_.front().size();
		recent_audio_.pop_front();
	}
	double sum = 0.0; // np.dot of two float32 arrays: a float32 number
	for (size_t i = 0; i < n; i++)
		sum += (double)samples[i] * (double)samples[i];
	double e = (double)(float)sum;
	energy_.emplace_back(e, n);
	energy_sum_ += e;
	energy_len_ += n;
	while ((double)(energy_len_ - energy_.front().second) >= LOUD_S * RATE) {
		energy_sum_ -= energy_.front().first;
		energy_len_ -= energy_.front().second;
		energy_.pop_front();
	}
	double loud = energy_len_ ? std::sqrt(std::max(energy_sum_, 0.0) / (double)energy_len_) : 0.0;
	clock_s_ += (double)n / RATE;
	if (result_ != heard_text_) {
		heard_text_ = result_;
		no_word_ = stall_ = 0.0;
		stall_wait_ = STALL_S;
		if (loud != 0.0)
			level_ = level_ == 0.0 ? loud : 0.9 * level_ + 0.1 * loud;
		size_t words = result_ ? word_count(*result_) : 0;
		long add = std::min(std::max((long)words - (long)words_, 0L), (long)STALL_ARM_WORDS);
		for (long k = 0; k < add; k++)
			word_times_.push_back(clock_s_);
		words_ = words;
		while (!word_times_.empty() && word_times_.front() < clock_s_ - STALL_ARM_S)
			word_times_.pop_front();
		return;
	}
	no_word_ += (double)n / RATE;
	if (level_ != 0.0 && loud > std::max(STALL_FLOOR, STALL_LEVEL * level_))
		stall_ += (double)n / RATE;
	if (stall_ >= stall_wait_ && word_times_.size() >= STALL_ARM_WORDS && clock_s_ - last_unstick_ >= STALL_EVERY_S)
		unstick();
}

bool Captioner::unstick()
{
	std::vector<float> all;
	all.reserve(recent_len_);
	for (auto &x : recent_audio_)
		all.insert(all.end(), x.begin(), x.end());
	size_t keep = (size_t)(std::min(no_word_, STALL_BACK_S) * RATE);
	size_t from = (keep && keep < all.size()) ? all.size() - keep : 0; // all[-keep:] (all of it for 0)
	size_t back = all.size() - from;
	std::unique_ptr<Stream> fresh = rec_->create_stream();
	std::vector<float> warm(WARM + back, 0.0f);
	std::copy(all.begin() + (long)from, all.end(), warm.begin() + (long)WARM);
	rec_->accept(*fresh, warm.data(), warm.size());
	while (rec_->is_ready(*fresh))
		rec_->decode(*fresh);
	if (!has_words(rec_->result(*fresh))) {
		stall_ = 0.0;
		stall_wait_ = std::min(2 * stall_wait_, STALL_MAX_S);
		return false;
	}
	commit_partial();
	stream_ = std::move(fresh);
	done_ = 0;
	result_.reset();
	fed_ = WARMUP_S + (double)back / RATE;
	if (steady_)
		steady_->reset();
	read();
	watch_reset();
	heard_text_ = result_;
	words_ = result_ ? word_count(*result_) : 0;
	last_unstick_ = clock_s_;
	unstuck_++;
	return true;
}

} // namespace nc
