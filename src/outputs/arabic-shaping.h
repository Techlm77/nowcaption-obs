// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: Arabic-script letters (Arabic, Persian) in their joined forms, for a Text source that draws each
// character as it is and joins nothing (OBS's Text (FreeType 2) source). Each letter becomes the form Unicode's Arabic
// presentation forms give it where it stands: alone, ending a run of joined letters, starting one or inside one (a
// letter that joins on both sides joins the next; one that joins only the letter before it, such as alef, ends the run;
// marks are joined across; a zero-width non-joiner or anything else breaks it). Lam before alef becomes their ligature.
// The text stays in reading order. Pure: no OBS, no Qt.
#pragma once

#include <string>

namespace arabic {

std::u32string shape(const std::u32string &text);
bool is_mark(char32_t c); // a mark that letters join across (Mn, Me in U+0600 to U+08FF)

} // namespace arabic
