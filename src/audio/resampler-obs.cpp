// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: resampling to 16 kHz with OBS's own resampler (libobs' audio_resampler).
#include "audio/resampler.h"

#include <media-io/audio-resampler.h>

namespace {

class ObsResampler : public Resampler {
public:
	explicit ObsResampler(uint32_t from_rate)
	{
		struct resample_info src = {from_rate, AUDIO_FORMAT_FLOAT, SPEAKERS_MONO};
		struct resample_info dst = {16000, AUDIO_FORMAT_FLOAT, SPEAKERS_MONO};
		r_ = audio_resampler_create(&dst, &src);
	}
	~ObsResampler() override { audio_resampler_destroy(r_); }

	void process(const float *samples, size_t n, std::vector<float> &out) override
	{
		if (!r_ || !n)
			return;
		uint8_t *data[MAX_AV_PLANES] = {nullptr};
		uint32_t frames = 0;
		uint64_t offset = 0;
		const uint8_t *in[MAX_AV_PLANES] = {(const uint8_t *)samples};
		if (audio_resampler_resample(r_, data, &frames, &offset, in, (uint32_t)n))
			out.insert(out.end(), (const float *)data[0], (const float *)data[0] + frames);
	}

	bool ok() const { return r_ != nullptr; }

private:
	audio_resampler_t *r_ = nullptr;
};

} // namespace

std::unique_ptr<Resampler> make_obs_resampler(uint32_t from_rate)
{
	auto r = std::make_unique<ObsResampler>(from_rate);
	if (!r->ok())
		return nullptr;
	return r;
}
