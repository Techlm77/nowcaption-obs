#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Compare the plugin's C++ engine with the desktop app's Python engine on the same clips: the error rate of
each against the clips' references, and how far the two are from each other.

    python3 tests/compare.py PY.json CPP.json [--json]

PY.json from tests/reference.py, CPP.json from `nowcaption-cli run`, on the same set. Each caption line goes
with the clip it started in (line times are the audio clock). Words are compared lowercased without
punctuation (the 1.2.5 check kit's form, nowcaption-beam-eval/scripts/score.py); Chinese by characters,
without punctuation; Japanese (references with kana) by characters as its pack's results count them
(japanese_text.py). Prints: word (or character) error rate of each against the references, the error rate
of the C++ captions against the Python ones, how many lines and caption updates are identical.
"""
import json
import re
import sys
import unicodedata
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from japanese_text import is_japanese, units as japanese_units  # noqa: E402

CJK = re.compile('[぀-ヿ㐀-䶿一-鿿豈-﫿\U00020000-\U0003134f]')


def words(text):
    text = unicodedata.normalize('NFC', text.lower()).replace('’', "'")
    return re.findall(r"\w+(?:'\w+)*", text)


def units(text, zh):
    if zh == 'ja':
        return japanese_units(text)
    if not zh:
        return words(text)
    out = []
    for w in words(text):  # Chinese characters one by one, other words whole
        out += CJK.findall(w) if CJK.search(w) else [w]
    return out


def edits(ref, hyp):
    """Levenshtein distance between two lists."""
    prev = list(range(len(hyp) + 1))
    for i, r in enumerate(ref, 1):
        cur = [i] + [0] * len(hyp)
        for j, h in enumerate(hyp, 1):
            cur[j] = min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (r != h))
        prev = cur
    return prev[-1]


def per_clip(res):
    clips = res['clips']
    texts = [[] for _ in clips]
    for ts, text in res['lines']:
        k = 0
        while k + 1 < len(clips) and clips[k + 1]['start'] <= ts:
            k += 1
        texts[k].append(text)
    return [' '.join(t) for t in texts]


def main():
    py, cpp = (json.load(open(p, encoding='utf-8')) for p in sys.argv[1:3])
    zh = any(CJK.search(c['ref']) for c in py['clips'][:5])
    if any(is_japanese(c['ref']) for c in py['clips'][:5]):
        zh = 'ja'
    refs = [c['ref'] for c in py['clips']]
    assert refs == [c['ref'] for c in cpp['clips']], 'not the same clips'
    hyp_py, hyp_cpp = per_clip(py), per_clip(cpp)
    n = sum(len(units(r, zh)) for r in refs)
    e_py = sum(edits(units(r, zh), units(h, zh)) for r, h in zip(refs, hyp_py))
    e_cpp = sum(edits(units(r, zh), units(h, zh)) for r, h in zip(refs, hyp_cpp))
    n_between = sum(len(units(h, zh)) for h in hyp_py)
    e_between = sum(edits(units(a, zh), units(b, zh)) for a, b in zip(hyp_py, hyp_cpp))
    same_clips = sum(a == b for a, b in zip(hyp_py, hyp_cpp))
    lines_py, lines_cpp = [t for _, t in py['lines']], [t for _, t in cpp['lines']]
    same_lines = sum(a == b for a, b in zip(lines_py, lines_cpp))
    pa, pc = py['passages'], cpp['passages']
    same_passages = sum(a == b for a, b in zip(pa, pc))
    out = {
        'measure': 'CER' if zh else 'WER', 'clips': len(refs), 'ref_units': n,
        'error_python': round(100 * e_py / n, 2) if n else None, 'error_cpp': round(100 * e_cpp / n, 2) if n else None,
        'cpp_vs_python': round(100 * e_between / max(1, n_between), 2),
        'clips_identical': same_clips, 'lines_python': len(lines_py), 'lines_cpp': len(lines_cpp),
        'lines_identical': same_lines, 'updates_python': len(pa), 'updates_cpp': len(pc),
        'updates_identical_in_order': same_passages, 'raw_identical': py['raw'] == cpp['raw'],
        'unstuck_python': py.get('unstuck'), 'unstuck_cpp': cpp.get('unstuck'),
        'cpu_s_python': round(py['cpu_s'], 1), 'cpu_s_cpp': round(cpp['cpu_s'], 1), 'audio_s': round(py['audio_s']),
    }
    if '--json' in sys.argv:
        print(json.dumps(out))
        return
    m = out['measure']
    print(f"{m} Python {out['error_python']}%  C++ {out['error_cpp']}%  | C++ vs Python {out['cpp_vs_python']}% "
          f"| clips identical {same_clips}/{len(refs)} | lines identical {same_lines}/{len(lines_py)} "
          f"(C++ {len(lines_cpp)}) | updates identical {same_passages}/{len(pa)} (C++ {len(pc)}) "
          f"| raw identical {out['raw_identical']} | unstuck {out['unstuck_python']}/{out['unstuck_cpp']} "
          f"| CPU {out['cpu_s_python']}/{out['cpu_s_cpp']} s for {out['audio_s']} s")
    if same_clips < len(refs):
        shown = 0
        for i, (a, b) in enumerate(zip(hyp_py, hyp_cpp)):
            if a != b and shown < 3:
                print(f'  clip {i}:\n    py : {a}\n    cpp: {b}')
                shown += 1


if __name__ == '__main__':
    main()
