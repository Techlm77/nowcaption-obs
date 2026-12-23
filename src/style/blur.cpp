// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: a soft drop shadow (see blur.h).
#include "style/blur.h"

#include <QImage>

#include <algorithm>
#include <cstdint>
#include <vector>

// One pass of a running-sum box blur along a line of n pixels, step apart.
static void blur_line(uint8_t *data, int n, int step, int r, std::vector<int> &tmp)
{
	tmp.resize((size_t)n * 4);
	int window = 2 * r + 1;
	for (int c = 0; c < 4; c++) {
		int sum = 0;
		for (int i = -r; i <= r; i++)
			sum += data[std::clamp(i, 0, n - 1) * step + c];
		for (int i = 0; i < n; i++) {
			tmp[(size_t)i * 4 + c] = sum / window;
			int add = std::min(i + r + 1, n - 1), drop = std::max(i - r, 0);
			sum += data[add * step + c] - data[drop * step + c];
		}
	}
	for (int i = 0; i < n; i++)
		for (int c = 0; c < 4; c++)
			data[i * step + c] = (uint8_t)tmp[(size_t)i * 4 + c];
}

void box_blur(QImage &image, int radius)
{
	if (radius <= 0 || image.isNull())
		return;
	int r = std::max(1, radius / 2);
	int w = image.width(), h = image.height();
	std::vector<int> tmp;
	for (int pass = 0; pass < 3; pass++) {
		for (int y = 0; y < h; y++)
			blur_line(image.scanLine(y), w, 4, r, tmp);
		uint8_t *bits = image.bits();
		int stride = (int)image.bytesPerLine();
		for (int x = 0; x < w; x++)
			blur_line(bits + x * 4, h, stride, r, tmp);
	}
}
