#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Writes src/style/bidi-table.h: every character's direction as style/bidi.cpp needs it, from Python's own
Unicode data (unicodedata.bidirectional, as the desktop app reads it): L (left to right), R (Unicode's R and AL:
right to left), EN and AN (digits), ET (a percent sign and the other marks that read with European digits); every
other class is Other and is left out. Characters not assigned yet go with the range before them, which keeps the
table short.

    python3 -I tests/tools/bidi_table.py > src/style/bidi-table.h
"""
import sys
import unicodedata

CLASSES = {'L': 'L', 'R': 'R', 'AL': 'R', 'EN': 'EN', 'AN': 'AN', 'ET': 'ET'}


def main():
    ranges, prev, start = [], None, 0
    for c in range(0x110000):
        ch = chr(c)
        k = prev if unicodedata.category(ch) == 'Cn' else CLASSES.get(unicodedata.bidirectional(ch), 'Other')
        if k != prev:
            if prev not in (None, 'Other'):
                ranges.append((start, c - 1, prev))
            start, prev = c, k
    if prev not in (None, 'Other'):
        ranges.append((start, 0x10FFFF, prev))
    out = sys.stdout
    out.write('// SPDX-License-Identifier: GPL-2.0-or-later\n')
    out.write('// NowCaption for OBS: each character\'s direction, for style/bidi.cpp: ranges of code points, in\n'
              f'// order, from Unicode {unicodedata.unidata_version} (tests/tools/bidi_table.py writes this file).\n'
              '#pragma once\n\n// clang-format off\n'
              'static const struct {\n\tchar32_t first, last;\n\tbidi::Class cls;\n} BIDI_RANGES[] = {\n')
    for i in range(0, len(ranges), 3):
        row = ' '.join(f'{{0x{a:04X}, 0x{b:04X}, bidi::Class::{k}}},' for a, b, k in ranges[i:i + 3])
        out.write(f'\t{row}\n')
    out.write('};\n// clang-format on\n')


if __name__ == '__main__':
    main()
