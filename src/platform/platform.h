// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: everything that differs between Windows, macOS and Linux, in one place.
#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace platform {

// fopen for a UTF-8 path (Windows opens files by wide path).
FILE *open_file(const std::string &utf8_path, const char *mode);

// A path that a library taking narrow char paths can open. Windows reads those in the ANSI code page,
// so a folder with other characters in its name (a user name, say) becomes its 8.3 short form there.
std::string narrow_path(const std::string &utf8_path);

// The font captions use until one is chosen: one every system has.
const char *default_font_family();

// Fonts for Chinese characters that the chosen font lacks, in the order to try: the system's own Simplified
// Chinese fonts. Without them, each character could come from whichever font the system finds first, a
// Japanese or Traditional Chinese one for some and another for the next (seen on Windows 11).
std::vector<std::string> chinese_font_families();

// The system's own Japanese fonts, in the order to try: Japanese and Chinese share most of their characters (kanji),
// but draw many of them differently, so Japanese captions take them from a Japanese font.
std::vector<std::string> japanese_font_families();

// The system's own Devanagari fonts (Hindi's script), in the order to try. They come after NowCaption's own
// Devanagari font (style/render.h), so they are only used if it could not be added: Debian, openSUSE and other
// systems install no Devanagari font at all.
std::vector<std::string> devanagari_font_families();

// The fonts to try, in order, for the characters the chosen font lacks, in captions of a language ("ja", "zh"...):
// Japanese fonts first for Japanese, Devanagari ones for Hindi, then the Simplified Chinese ones (for every language,
// as before, and for a Japanese caption on a system without a Japanese font).
std::vector<std::string> fallback_font_families(const std::string &language);

} // namespace platform
