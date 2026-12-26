// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: what differs between Windows, macOS and Linux (see platform.h).
#include "platform/platform.h"

#include <cstring>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace platform {

#ifdef _WIN32
static std::wstring wide(const std::string &utf8)
{
	int n = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
	std::wstring w(n > 0 ? (size_t)n : 1, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, w.data(), n);
	if (!w.empty() && w.back() == L'\0')
		w.pop_back();
	return w;
}
#endif

FILE *open_file(const std::string &utf8_path, const char *mode)
{
#ifdef _WIN32
	std::wstring wmode(mode, mode + strlen(mode));
	return _wfopen(wide(utf8_path).c_str(), wmode.c_str());
#else
	return fopen(utf8_path.c_str(), mode);
#endif
}

std::string narrow_path(const std::string &utf8_path)
{
#ifdef _WIN32
	bool ascii = true;
	for (unsigned char c : utf8_path)
		ascii = ascii && c < 0x80;
	if (ascii)
		return utf8_path;
	std::wstring w = wide(utf8_path);
	DWORD len = GetShortPathNameW(w.c_str(), nullptr, 0);
	if (!len)
		return utf8_path;
	std::wstring shortp((size_t)len, L'\0');
	len = GetShortPathNameW(w.c_str(), shortp.data(), len);
	shortp.resize(len);
	int m = WideCharToMultiByte(CP_ACP, 0, shortp.c_str(), -1, nullptr, 0, nullptr, nullptr);
	std::string out(m > 0 ? (size_t)m : 1, '\0');
	WideCharToMultiByte(CP_ACP, 0, shortp.c_str(), -1, out.data(), m, nullptr, nullptr);
	if (!out.empty() && out.back() == '\0')
		out.pop_back();
	return out;
#else
	return utf8_path;
#endif
}

const char *default_font_family()
{
#if defined(_WIN32)
	return "Segoe UI";
#elif defined(__APPLE__)
	return "Helvetica Neue";
#else
	return "Sans Serif";
#endif
}

std::vector<std::string> chinese_font_families()
{
#if defined(_WIN32)
	return {"Microsoft YaHei UI", "Microsoft YaHei", "DengXian", "SimHei"};
#elif defined(__APPLE__)
	return {"PingFang SC", "Hiragino Sans GB", "Heiti SC"};
#else
	return {"Noto Sans CJK SC", "Source Han Sans SC", "Noto Sans SC", "WenQuanYi Micro Hei", "Droid Sans Fallback"};
#endif
}

std::vector<std::string> japanese_font_families()
{
#if defined(_WIN32)
	return {"Yu Gothic UI", "Yu Gothic", "Meiryo", "MS Gothic"};
#elif defined(__APPLE__)
	return {"Hiragino Sans", "Hiragino Kaku Gothic ProN"};
#else
	return {"Noto Sans CJK JP", "Source Han Sans JP", "Noto Sans JP", "IPAGothic", "TakaoGothic", "VL Gothic"};
#endif
}

std::vector<std::string> devanagari_font_families()
{
#if defined(_WIN32)
	return {"Nirmala UI"};
#elif defined(__APPLE__)
	return {"Kohinoor Devanagari", "Devanagari Sangam MN"};
#else
	return {"Noto Sans Devanagari", "Lohit Devanagari", "FreeSans", "Droid Sans Devanagari"};
#endif
}

std::vector<std::string> fallback_font_families(const std::string &language)
{
	std::vector<std::string> out;
	if (language == "ja")
		out = japanese_font_families();
	else if (language == "hi")
		out = devanagari_font_families();
	for (std::string &f : chinese_font_families())
		out.push_back(std::move(f));
	return out;
}

} // namespace platform
