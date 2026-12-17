// NowCaption for OBS: Chinese and Japanese text as words (the desktop app's words.py). They put no spaces between
// words, and the engine handles text as words split at spaces, so inside it each Chinese character is a word
// of its own: spaced() puts a space wherever one such word ends and the next begins, and joined()/unspaced()
// take those spaces out again for what people read. Full-width marks stay with the character next to them.
#pragma once

#include "engine/text.h"

#include <vector>

namespace nc {

u32 spaced(const u32 &text);
bool has_cjk(const u32 &text);
u32 gap(const u32 &a, const u32 &b);
u32 joined(const std::vector<u32> &words);
u32 unspaced(const u32 &text);
std::vector<u32> units(const u32 &text);

} // namespace nc
