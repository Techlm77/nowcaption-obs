#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Writes src/outputs/arabic-forms.h: each Arabic-script letter's joined forms (isolated, final, initial, medial),
and lam with alef as one, from Unicode's compatibility decompositions of the Arabic presentation forms (U+FB50 to
U+FDFF and U+FE70 to U+FEFF, Python's unicodedata), for outputs/arabic-shaping.cpp. A letter with an initial or
medial form joins on both sides; one with only a final form joins the letter before it only. Also the marks
(Mn, Me) that letters join across.

    python3 -I tests/tools/arabic_forms.py > src/outputs/arabic-forms.h
"""
import sys
import unicodedata

TAGS = ('<isolated>', '<final>', '<initial>', '<medial>')
ALEFS = (0x0622, 0x0623, 0x0625, 0x0627)  # with lam, always one ligature


def main():
    forms, lam_alef = {}, {}
    for cp in [*range(0xFB50, 0xFE00), *range(0xFE70, 0xFF00)]:
        d = unicodedata.decomposition(chr(cp)).split()
        if not d or d[0] not in TAGS:
            continue
        tag, chars = d[0], [int(x, 16) for x in d[1:]]
        if len(chars) == 1:
            assert tag not in forms.setdefault(chars[0], {}), (hex(cp), tag)
            forms[chars[0]][tag] = cp
        elif len(chars) == 2 and chars[0] == 0x0644 and chars[1] in ALEFS:
            lam_alef.setdefault(chars[1], {})[tag] = cp
    out = sys.stdout
    out.write('// SPDX-License-Identifier: GPL-2.0-or-later\n')
    out.write('// NowCaption for OBS: Arabic-script letters\' joined forms, for outputs/arabic-shaping.cpp, from Unicode '
              f'{unicodedata.unidata_version}\'s\n// compatibility decompositions (tests/tools/arabic_forms.py writes '
              'this file). 0: no such form.\n#pragma once\n\n// clang-format off\n'
              '// forms: alone, ending a run of joined letters, starting one, inside one\n'
              'static const struct {\n\tchar32_t letter, isolated, last, first, middle;\n} ARABIC_FORMS[] = {\n')
    for letter in sorted(forms):
        f = forms[letter]
        vals = ', '.join(f'0x{f[t]:04X}' if t in f else '0' for t in TAGS)
        out.write(f'\t{{0x{letter:04X}, {vals}}},\n')
    out.write('};\n// lam (U+0644) and an alef as one: alone, ending a run\nstatic const struct {\n\tchar32_t alef, isolated, last;\n'
              '} LAM_ALEF[] = {\n')
    for alef in ALEFS:
        f = lam_alef[alef]
        out.write(f'\t{{0x{alef:04X}, 0x{f["<isolated>"]:04X}, 0x{f["<final>"]:04X}}},\n')
    out.write('};\n// marks that letters join across (Mn, Me in U+0600 to U+08FF): first, last\nstatic const struct {\n'
              '\tchar32_t first, last;\n} ARABIC_MARKS_RANGES[] = {\n')
    start = None
    for c in range(0x0600, 0x0901):
        mark = c < 0x0900 and unicodedata.category(chr(c)) in ('Mn', 'Me')
        if mark and start is None:
            start = c
        elif not mark and start is not None:
            out.write(f'\t{{0x{start:04X}, 0x{c - 1:04X}}},\n')
            start = None
    out.write('};\n// clang-format on\n')


if __name__ == '__main__':
    main()
