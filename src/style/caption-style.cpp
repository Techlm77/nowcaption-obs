// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: how a caption source's captions look (see caption-style.h).
#include "style/caption-style.h"

bool parse_hex_colour(const std::string &hex, Rgba &out)
{
	if (hex.size() != 7 || hex[0] != '#')
		return false;
	unsigned v[3];
	for (int i = 0; i < 3; i++) {
		unsigned n = 0;
		for (int k = 0; k < 2; k++) {
			char c = hex[(size_t)(1 + 2 * i + k)];
			n <<= 4;
			if (c >= '0' && c <= '9')
				n |= (unsigned)(c - '0');
			else if (c >= 'a' && c <= 'f')
				n |= (unsigned)(c - 'a' + 10);
			else if (c >= 'A' && c <= 'F')
				n |= (unsigned)(c - 'A' + 10);
			else
				return false;
		}
		v[i] = n;
	}
	out = Rgba{(uint8_t)v[0], (uint8_t)v[1], (uint8_t)v[2], 255};
	return true;
}
