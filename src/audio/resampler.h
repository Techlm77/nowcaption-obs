// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: mono sound at OBS's rate made into 16 kHz, the rate NowCaption's models hear.
// resampler-obs.cpp does it with OBS's own resampler; tests give the worker their own.
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

class Resampler {
public:
	virtual ~Resampler() = default;
	// Appends the 16 kHz sound for these samples to out.
	virtual void process(const float *samples, size_t n, std::vector<float> &out) = 0;
};

using ResamplerFactory = std::function<std::unique_ptr<Resampler>(uint32_t from_rate)>;

std::unique_ptr<Resampler> make_obs_resampler(uint32_t from_rate);
