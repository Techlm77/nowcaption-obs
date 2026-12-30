// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: text made ready for the stream's caption track. OBS writes stream captions with libcaption,
// whose character map has ASCII and some Western European letters only, and a character it lacks is not only left
// out: the row ends there, and the rest of it never reaches viewers ("Chủ nhật ngày" arrives as "Ch", "Lietuvių
// šalis" as "Lietuvi", "tæt på" as "t"). So each Latin letter it lacks is sent as the nearest letter it has, keeping
// what marks it can (ủ as u, ệ as ê, ơ as o, đ as d, š as s: outputs/caption-track-letters.h), a few others as what
// they are written as (æ as ae, – as -, … as ...), and any other character it lacks (a Chinese character inside a
// line, an emoji) is left out, so the row goes on. Line breaks stay. Pure: no OBS.
//
// Vietnamese goes with base letters only, every mark left out (mỗi người as moi nguoi, đường as duong), the way
// Vietnamese is often typed without its marks. Keeping the few marks the track has would turn many words into
// other real words: mỗi ("each") would arrive as môi ("lips"), as the track has ô but not ỗ.
#pragma once

#include <string>

// Whether a language's captions go on the track with base letters only (Vietnamese).
inline bool caption_track_base_letters(const std::string &language)
{
	return language == "vi";
}

// base_letters: every Latin letter as its letter with no mark (é and ệ as e, đ as d), not the nearest the track has.
std::string for_caption_track(const std::string &text, bool base_letters = false);
