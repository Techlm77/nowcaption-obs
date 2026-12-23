#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""A test set from a language pack's own test clips: a test.jsonl of {id, audio, text} (audio: a 16 kHz mono
16-bit WAV file, relative to the .jsonl's folder), every clip in its order, written in NowCaption Web's
test/lang_clips.py form for tests/tools/reference.py and nowcaption-cli: OUT_DIR/SET/items.json with the same lead
and gaps as fleurs_set.py (seed 0, 2.0 to 2.1 s), and each clip linked as OUT_DIR/SET/NNN.wav.

    python3 -I jsonl_set.py TEST.jsonl OUT_DIR SET [N]
"""
import json
import random
import sys
import wave
from pathlib import Path


def main():
    jsonl, out, name = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
    n = int(sys.argv[4]) if len(sys.argv) > 4 else None
    clips = [json.loads(line) for line in jsonl.read_text(encoding='utf-8').splitlines() if line.strip()][:n]
    d = out / name
    d.mkdir(parents=True, exist_ok=True)
    rng = random.Random(0)
    lead = rng.randrange(0, 640)
    rows = []
    for k, c in enumerate(clips):
        src = (jsonl.parent / c['audio']).resolve()
        with wave.open(str(src)) as w:
            assert w.getframerate() == 16000 and w.getnchannels() == 1 and w.getsampwidth() == 2, src
            samples = w.getnframes()
        f = f'{k:03d}.wav'
        (d / f).unlink(missing_ok=True)
        (d / f).symlink_to(src)
        rows.append({'id': c['id'], 'ref': c['text'], 'file': f, 'samples': samples, 'gap': rng.uniform(2.0, 2.1)})
    (d / 'items.json').write_text(json.dumps({'set': name, 'lead': lead, 'items': rows}, ensure_ascii=False))
    print(name, len(rows), 'clips', round(sum(r['samples'] for r in rows) / 16000), 's')


if __name__ == '__main__':
    main()
