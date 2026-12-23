// SPDX-License-Identifier: GPL-2.0-or-later
// NowCaption for OBS: the unit tests' few checks. Each test program prints what failed and exits non-zero.
#pragma once

#include <cstdio>
#include <string>

inline int &check_failures()
{
	static int n = 0;
	return n;
}
inline int &check_passes()
{
	static int n = 0;
	return n;
}

#define CHECK(cond)                                                                   \
	do {                                                                          \
		if (cond) {                                                           \
			check_passes()++;                                             \
		} else {                                                              \
			check_failures()++;                                           \
			fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
		}                                                                     \
	} while (0)

inline void check_eq(const std::string &got, const std::string &want, const char *file, int line)
{
	if (got == want) {
		check_passes()++;
	} else {
		check_failures()++;
		fprintf(stderr, "FAIL %s:%d:\n  got  [%s]\n  want [%s]\n", file, line, got.c_str(), want.c_str());
	}
}
#define CHECK_EQ(got, want) check_eq((got), (want), __FILE__, __LINE__)

inline int check_report(const char *name)
{
	printf("%s: %d passed, %d failed\n", name, check_passes(), check_failures());
	return check_failures() ? 1 : 0;
}
