// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: Chinese and Japanese text as words (the desktop app's words.py). They put no spaces between
// words, and the engine handles text as words split at spaces, so inside it each Chinese character is a word
// of its own: spaced() puts a space wherever one such word ends and the next begins, and joined()/unspaced()
// take those spaces out again for what people read. Full-width marks stay with the character next to them.
#pragma once

#include "engine/text.h"

#include <string>
#include <vector>

namespace nc {

u32 spaced(const u32 &text);
bool has_cjk(const u32 &text);
// Whether text has a Devanagari letter or sign in it (Hindi's script). Hindi is written with spaces between words,
// so it is split into words as English is.
bool has_devanagari(const u32 &text);
// Languages written with no space either side of Latin letters and digits: Japanese runs them on with its own
// characters ("10月1日", "Tシャツ", "OKです"), where Chinese keeps one ("看 YouTube 视频"). words.py TIGHT.
bool tight(const std::string &language);
// What goes between two words as people read them: nothing where Chinese runs on, a space between a Chinese
// character and a Latin letter or digit unless tight (Japanese), and a space between other words.
u32 gap(const u32 &a, const u32 &b, bool tight = false);
u32 joined(const std::vector<u32> &words, bool tight = false); // units(joined(words)) gives the words back
u32 unspaced(const u32 &text, bool tight = false);             // line breaks kept
std::vector<u32> units(const u32 &text);
// A small kana or ー: Japanese never starts a line with one ("strict" line breaking, as the desktop app's rows and
// NowCaption Web's line-break: strict do), so a row breaks before the character in front of it instead.
bool non_starter(char32_t c);

} // namespace nc
