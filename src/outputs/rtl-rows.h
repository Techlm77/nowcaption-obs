// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: rows of captions written right to left (Persian) made ready for the kind of Text source they
// go to. A passage reads right to left by style/bidi's rule (more right-to-left letters than left-to-right ones).
//   - Text (FreeType 2) (Linux, macOS) draws each character as it is, left to right: it neither joins
//     Arabic-script letters nor lays text out right to left (OBS's own text source, a known issue). So the letters
//     are joined here (outputs/arabic-shaping), and each row is written in the order it is seen, left to right: its
//     words placed as the caption source places them (style/bidi: the row's first word at its right end, a run of
//     Latin words and its number kept in order), each right-to-left word's letters reversed with its brackets
//     mirrored, its digits kept in order.
//   - Text (GDI+) (Windows) joins letters and reads a row of Persian words from the right itself, but its rows
//     go from the left, so a mark at a row's start or end goes to the wrong side ("۱۴۰۳،" with its comma on the
//     right): each row starts and ends with a right-to-left mark (U+200F), which GDI+ draws as nothing. (Only a
//     right-to-left embedding, U+202B, would also put Latin words in a row in reading order, but GDI+ draws it as a
//     thin box in Arial, its default font, and Tahoma. The Persian pack writes no Latin words.) The source's own
//     alignment is left as the user set it.
// Any other source, and any passage that does not read right to left, gets the rows as they are. Pure: no OBS.
#pragma once

#include <string>

enum class TextSourceKind { FreeType2, GdiPlus, Other };

// rows: the rows as written for every other source (outputs/caption-rows), joined by newlines.
std::string rows_for_text_source(const std::string &rows, TextSourceKind kind);
