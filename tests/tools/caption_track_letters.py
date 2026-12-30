#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Writes src/outputs/caption-track-letters.h, for outputs/caption-track.cpp: the characters the stream's caption track
can carry, and for each Latin letter it cannot, the nearest letter it can. OBS writes stream captions with libcaption
(its deps/libcaption, whose character map is TRACK_SET below), which leaves out any character not in its set, and
ends the row there: the rest of the row never reaches viewers ("Chủ nhật ngày" arrives as "Ch", "Lietuvių šalis" as
"Lietuvi"). A letter keeps as many of its marks as the set has a letter for (Unicode's canonical decomposition,
Python's unicodedata: ệ as ê, ủ as u, ơ as o, š as s), and a few letters without a decomposition take their base
letter (đ as d, ł as l, ı as i). Letters in U+00C0 to U+024F and U+1E00 to U+1EFF.

    python3 -I tests/tools/caption_track_letters.py > src/outputs/caption-track-letters.h
"""
import itertools
import sys
import unicodedata

# libcaption's character map: ASCII's printable characters, all of them, and these
TRACK_SET = set(map(chr, range(0x20, 0x7F))) | set(
    '¡¢£¤¥¦©«®°»½¿ÀÁÂÃÄÅÇÈÉÊËÌÍÎÏÑÒÓÔÕÖØÙÚÛÜßàáâãäåçèéêëìíîïñòóôõö÷øùúûü—‘’“”•℠™┌┐└┘█♪')
BASE = {'đ': 'd', 'Đ': 'D', 'ł': 'l', 'Ł': 'L', 'ı': 'i', 'ħ': 'h', 'Ħ': 'H', 'ŧ': 't', 'Ŧ': 'T', 'ƀ': 'b',
        'Ɨ': 'I', 'ɨ': 'i', 'Ƶ': 'Z', 'ƶ': 'z', 'ȥ': 'z', 'Ȥ': 'Z'}


def nearest(c):
    if c in BASE:
        return BASE[c]
    d = unicodedata.normalize('NFD', c)
    base, marks = d[0], d[1:]
    if not marks or base not in TRACK_SET:
        return None
    for n in range(len(marks) - 1, -1, -1):  # as many marks as can stay, in their order
        for keep in itertools.combinations(marks, n):
            t = unicodedata.normalize('NFC', base + ''.join(keep))
            if len(t) == 1 and t in TRACK_SET:
                return t
    return None


def main():
    pairs = []
    for cp in [*range(0x00C0, 0x0250), *range(0x1E00, 0x1F00)]:
        c = chr(cp)
        if c in TRACK_SET or not unicodedata.category(c).startswith('L'):
            continue
        n = nearest(c)
        if n is not None:
            pairs.append((cp, ord(n)))
    out = sys.stdout
    out.write('// SPDX-License-Identifier: GPL-2.0-or-later\n')
    out.write('// NowCaption for OBS: the characters the stream\'s caption track (as OBS\'s libcaption writes it) has, '
              'and for each\n// Latin letter it lacks the nearest it has, for outputs/caption-track.cpp, from '
              f'Unicode {unicodedata.unidata_version}\'s canonical\n// decompositions '
              '(tests/tools/caption_track_letters.py writes this file).\n#pragma once\n\n// clang-format off\n'
              'static const struct {\n\tchar32_t letter, sent;\n} CAPTION_TRACK_LETTERS[] = {\n')
    for cp, n in pairs:
        out.write(f'\t{{0x{cp:04X}, 0x{n:04X}}}, // {chr(cp)} {chr(n)}\n')
    out.write('};\n// the characters beyond ASCII\'s printable ones (which it has, all of them) that the track has\n'
              'static const char32_t CAPTION_TRACK_SET[] = {\n')
    extra = sorted(ord(c) for c in TRACK_SET if ord(c) >= 0x7F)
    for k in range(0, len(extra), 10):
        out.write('\t' + ' '.join(f'0x{c:04X},' for c in extra[k:k + 10]) + '\n')
    out.write('};\n// clang-format on\n')


if __name__ == '__main__':
    main()
