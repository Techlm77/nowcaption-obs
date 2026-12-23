// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the recogniser's text from its tokens (the desktop app's engine/tokens.py).
//
// sherpa-onnx's greedy search lets the model emit up to 10 tokens on one 80 ms frame; once a word is in its
// context a few times in a row, it can emit that word again and again on one frame ("yes" said six times came
// out 47 times). No one can say a word again in no time at all, so a word identical to the word before it that
// starts on the frame where that word ended is dropped. The last word is held back while it may still grow into
// such a copy, so the text only grows, as the Captioner needs.
#pragma once

#include "engine/text.h"

#include <vector>

namespace nc {

// tokens with their frame times in seconds (without one time per token, the tokens are only joined)
u32 join_tokens(const std::vector<u32> &tokens, const std::vector<float> &times);

} // namespace nc
