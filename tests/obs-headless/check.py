#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Scores a headless OBS run (run.sh): the plugin loaded and captioned, the Text source shows captions, the
subtitle file beside the recording has the speech's words (word error rate against the references), the
recording and screenshots exist. Prints a summary; exits non-zero if something is missing.

    python3 -I check.py OUT_DIR REFS.json [LANGUAGE]
Chinese and Japanese are scored by characters (Japanese as its pack's results count them: tools/japanese_text.py).
"""
import json
import re
import sys
import unicodedata
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'tools'))
from japanese_text import units as japanese_units  # noqa: E402


CJK = re.compile('[぀-ヿ㐀-䶿一-鿿豈-﫿]')


def words(text):
    text = unicodedata.normalize('NFC', text.lower()).replace('’', "'")
    out = []
    for w in re.findall(r"\w+(?:'\w+)*", text):
        out += CJK.findall(w) if CJK.search(w) else [w]
    return out


def edits(ref, hyp):
    prev = list(range(len(hyp) + 1))
    for i, r in enumerate(ref, 1):
        cur = [i] + [0] * len(hyp)
        for j, h in enumerate(hyp, 1):
            cur[j] = min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (r != h))
        prev = cur
    return prev[-1]


def main():
    out, refs = Path(sys.argv[1]), json.loads(Path(sys.argv[2]).read_text())
    language = sys.argv[3] if len(sys.argv) > 3 else 'en'
    names = {'en': 'English', 'zh': 'Chinese', 'es': 'Spanish', 'de': 'German', 'fr': 'French', 'fa': 'Persian',
             'ja': 'Japanese', 'hi': 'Hindi', 'ar': 'Arabic', 'id': 'Indonesian', 'bg': 'Bulgarian',
             'lt': 'Lithuanian', 'vi': 'Vietnamese'}
    count = japanese_units if language == 'ja' else words
    log = (out / 'obs-log.txt').read_text(errors='replace') if (out / 'obs-log.txt').exists() else ''
    ok = True

    def check(cond, what):
        nonlocal ok
        print(('PASS ' if cond else 'FAIL ') + what)
        ok = ok and cond

    check('[nowcaption] NowCaption for OBS' in log, 'the plugin loaded in OBS')
    check(f"captioning in {names.get(language, language)}" in log, f'the filter loaded the {language} model')
    check('Failed to load' not in log or 'nowcaption' not in ''.join(l for l in log.splitlines() if 'Failed to load' in l),
          'no NowCaption module failed to load')
    # the scene's Text source is a Text (FreeType 2) one, which cannot draw Hindi: the filter's settings say so
    notes = (out / 'filter-notes.txt').read_text().split() if (out / 'filter-notes.txt').exists() else []
    hindi = language == 'hi'
    check(('text_note=1' if hindi else 'text_note=0') in notes,
          'the filter\'s settings say the Text (FreeType 2) source cannot show Hindi' if hindi
          else 'no note that the Text (FreeType 2) source cannot show the language')
    text = (out / 'text-source.txt').read_text() if (out / 'text-source.txt').exists() else ''
    check(len(words(text)) >= 3, f'the Text source shows captions: {text!r}')
    srts = sorted(out.glob('*.srt'))
    check(bool(srts), f'a subtitle file beside the recording: {[s.name for s in srts]}')
    if srts:
        srt = srts[0].read_text()
        cues = [c for c in srt.strip().split('\n\n') if c.strip()]
        hyp = count(' '.join(' '.join(c.split('\n')[2:]) for c in cues))
        ref = count(' '.join(refs))
        wer = 100 * edits(ref, hyp) / max(1, len(ref))
        unit = 'character' if language in ('zh', 'ja') else 'word'
        print(f'     {len(cues)} cues; {unit} error rate against the references {wer:.1f}% ({len(ref)} {unit}s)')
        check(wer < 25, 'the subtitles have the speech\'s words')
    check((out / 'recording.mkv').exists(), 'the recording')
    shots = sorted(out.glob('Screenshot*.png'))
    check(len(shots) >= 1, f'screenshots of the program output: {len(shots)}')
    check((out / 'frame.png').exists(), 'a frame of the recording')
    errors = [l for l in log.splitlines() if 'nowcaption' in l.lower() and ('error' in l.lower() or 'warning' in l.lower())]
    for l in errors[:5]:
        print('     log:', l)
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
