// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: text made ready for the stream's caption track. OBS writes stream captions with libcaption,
// whose character map has ASCII and some Western European letters only, and a character it lacks is not only left
// out: the row ends there, and the rest of it never reaches viewers ("Chủ nhật ngày" arrives as "Ch", "Lietuvių
// šalis" as "Lietuvi", "tæt på" as "t"). So each Latin letter it lacks is sent as the nearest letter it has, keeping
// what marks it can (ủ as u, ệ as ê, ơ as o, đ as d, š as s: outputs/caption-track-letters.h), a few others as what
// they are written as (æ as ae, – as -, … as ...), and any other character it lacks (a Chinese character inside a
// line, an emoji) is left out, so the row goes on. Pure: no OBS.
#pragma once

#include <string>

std::string for_caption_track(const std::string &text);
