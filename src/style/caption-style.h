// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: how a caption source's captions look. The defaults are the NowCaption desktop app's
// caption box: white text on a dark box, 78% opaque, with rounded corners, 2 rows, new words fading in and
// rows gliding up. Each caption source has its own style, so scenes can look different. No OBS, no Qt here.
#pragma once

#include <cstdint>
#include <string>

struct Rgba {
	uint8_t r = 255, g = 255, b = 255, a = 255;
	bool operator==(const Rgba &o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
	bool operator!=(const Rgba &o) const { return !(*this == o); }
};

enum class Align { Left, Centre, Right };
enum class WordEffect { None, Fade };

// The desktop app's caption colours (style.py COLOURS), the usual easy-to-read choices.
struct ColourPreset {
	const char *key, *hex;
};
inline constexpr ColourPreset COLOUR_PRESETS[] = {
	{"white", "#ffffff"}, {"yellow", "#ffff00"},   {"lime", "#00ff00"},  {"cyan", "#00ffff"}, {"orange", "#ff9900"},
	{"pink", "#ff7ad9"},  {"lavender", "#c8a2ff"}, {"brown", "#d2a26e"}, {"red", "#ff5050"},
};

struct CaptionStyle {
	// text
	std::string font_family; // empty: the platform's default (platform.h)
	std::string font_style;  // "Bold Italic"..., as OBS's font picker names it
	int font_size = 48;      // pixels
	bool bold = false, italic = false, underline = false;
	Rgba text{255, 255, 255, 255};
	bool uppercase = false;
	int line_spacing = 100; // % of the font's line height
	Align align = Align::Centre;
	// outline and shadow
	int outline = 0; // pixels; 0: none
	Rgba outline_colour{0, 0, 0, 255};
	bool shadow = false;
	Rgba shadow_colour{0, 0, 0, 180};
	int shadow_x = 3, shadow_y = 3, shadow_blur = 4;
	// background box
	bool box = true;
	Rgba box_colour{0, 0, 0, 199}; // 78% opaque, the desktop app's default
	int pad_x = 22, pad_y = 12, radius = 14;
	bool box_fits_text = false; // the box as wide as the longest row, not the whole width
	// layout and motion
	int width = 1600; // pixels, the box's; rows wrap inside it
	int rows = 2;
	WordEffect effect = WordEffect::Fade;
	double effect_speed = 1.0; // the desktop app's word speeds: fast 0.6, normal 1, slow 1.75
	bool glide = true;         // rows glide up rather than jump
	double hide_after_s = 8;   // no new words for this long: the captions fade away (0: never)
	bool sample_text = true;   // show a sample while nothing is said and OBS is not streaming or recording
};

// "#rrggbb" to a colour (opaque); false if it is not one.
bool parse_hex_colour(const std::string &hex, Rgba &out);
