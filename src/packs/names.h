// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: checks of what a catalogue or a pack's manifest says. Only plain names pass: a pack's
// files must stay inside its folder, whatever a catalogue or an archive says.
#pragma once

#include "util/json.h"

#include <cstdint>
#include <string>

namespace nc {

bool valid_language(const std::string &s); // ^[a-z]{2,3}$
bool valid_sha256(const std::string &s);   // 64 lower-case hex digits
// nowcaption-<language>-v<N>
bool valid_pack_id(const std::string &id, std::string *language = nullptr, int *version = nullptr);
bool valid_file_name(const std::string &name);    // ^[A-Za-z0-9][A-Za-z0-9._-]{0,99}$
std::string text_of(const Json *v, size_t limit); // a short single-line string, or "" for anything else
bool json_uint(const Json *v, uint64_t &out);     // a whole number >= 0
double json_number(const Json *v);                // a number, or -1

} // namespace nc
