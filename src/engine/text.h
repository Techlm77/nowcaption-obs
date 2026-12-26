// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the pieces of Python's string handling the engine needs (split, strip, isspace,
// isalnum, lower/upper, islower/isupper). The desktop app counts text in characters and the Captioner keeps
// character offsets into the recogniser's text, so the engine works on UTF-32 strings (one char32_t per
// character) and converts to UTF-8 only at its edges: offsets then match the app's exactly.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace nc {

using u32 = std::u32string;

u32 from_utf8(std::string_view s); // invalid bytes become U+FFFD
std::string to_utf8(std::u32string_view s);

bool is_space(char32_t c); // Python's str.isspace() for one character
bool is_alnum(char32_t c); // Python's str.isalnum() for one character (letters and digits of any script)
bool is_word(char32_t c);  // Python's \w: alnum or underscore
bool is_cjk(char32_t c);   // kana and Han
// Devanagari (Hindi's script), with its Vedic Extensions and Devanagari Extended blocks (words.py DEVANAGARI)
bool is_devanagari(char32_t c);
char32_t to_lower(char32_t c);
char32_t to_upper(char32_t c);

// Full-width marks (words.py). Literals, and the sets made from them compile-time constants: a set built at
// start-up from another file's string can be built before that string exists (static initialisation order).
#define NC_CJK_OPEN U"（［｛〈《「『【〔〖〘〚〝"
#define NC_CJK_CLOSE U"、。，．！？：；）］｝〉》」』】〕〗〙〛〞〟"
inline constexpr std::u32string_view CJK_OPEN = NC_CJK_OPEN;
inline constexpr std::u32string_view CJK_CLOSE = NC_CJK_CLOSE;
// Persian (and Arabic) comma, semicolon and question mark: they end a clause or sentence as , ; ? do (words.py).
#define NC_ARABIC_MARKS U"،؛؟"
// Hindi's full stop (the danda) and the double danda: they end a sentence as . does (words.py DEVANAGARI_MARKS).
#define NC_DEVANAGARI_MARKS U"।॥"
inline bool in_set(std::u32string_view set, char32_t c)
{
	return set.find(c) != std::u32string_view::npos;
}

u32 strip(const u32 &s);
u32 rstrip_chars(const u32 &s, std::u32string_view chars);
u32 strip_chars(const u32 &s, std::u32string_view chars);
std::vector<u32> split(const u32 &s); // Python's str.split()
size_t word_count(const u32 &s);
u32 join(const std::vector<u32> &words, size_t from = 0, size_t to = (size_t)-1); // ' '.join
bool has_words(const u32 &s);                                                     // s.strip() is not empty
u32 lower(const u32 &s);
u32 upper(const u32 &s);
bool is_lower(const u32 &s); // Python's str.islower()
bool is_upper(const u32 &s); // Python's str.isupper()

} // namespace nc
