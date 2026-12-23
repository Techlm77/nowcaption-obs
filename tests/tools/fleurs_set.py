#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""A test set from FLEURS' own files (google/fleurs on Hugging Face: data/<code>/test.tsv and audio/test.tar.gz,
CC-BY-4.0), for languages the desktop app's older check kit has no clips of (Croatian, Slovak). It picks N
different sentences of the test split, one recording each, with random.Random(0), and writes them in NowCaption
Web's test/lang_clips.py form: OUT_DIR/SET/NNN.wav (16 kHz mono 16-bit, as FLEURS has them) and items.json with the
same lead and gaps (seed 0, 2.0 to 2.1 s). FLEURS' recordings are 32-bit float at 16 kHz: they become 16-bit as the
desktop app's evaluation scripts read them (rounded, clipped). Needs NumPy and soundfile.

    PYTHON -I fleurs_set.py TEST.tsv TEST.tar.gz|AUDIO_DIR OUT_DIR SET [N]

AUDIO_DIR: the test recordings already unpacked, in place of the archive.
"""
import io
import json
import random
import sys
import tarfile
import wave
from pathlib import Path

import numpy as np
import soundfile as sf


def main():
    tsv, archive, out, name = sys.argv[1], sys.argv[2], Path(sys.argv[3]), sys.argv[4]
    n = int(sys.argv[5]) if len(sys.argv) > 5 else 40
    by_sentence = {}
    for line in Path(tsv).read_text(encoding='utf-8').splitlines():
        parts = line.split('\t')
        by_sentence.setdefault(parts[0], (parts[1], parts[2]))  # sentence id -> (file, raw transcription)
    ids = sorted(by_sentence, key=int)
    picked = random.Random(0).sample(ids, min(n, len(ids)))
    want = {by_sentence[i][0]: i for i in picked}
    audio = {}
    if Path(archive).is_dir():
        for base in want:
            audio[base] = (Path(archive) / base).read_bytes()
    else:
        with tarfile.open(archive, 'r:gz') as tar:
            for m in tar:
                base = m.name.rsplit('/', 1)[-1]
                if m.isfile() and base in want:
                    audio[base] = tar.extractfile(m).read()
    d = out / name
    d.mkdir(parents=True, exist_ok=True)
    rng = random.Random(0)
    lead = rng.randrange(0, 640)
    rows = []
    for k, i in enumerate(picked):
        file, ref = by_sentence[i]
        x, rate = sf.read(io.BytesIO(audio[file]), dtype='float32')
        assert rate == 16000 and x.ndim == 1, file
        frames = np.clip(np.round(x * 32768), -32768, 32767).astype(np.int16).tobytes()
        f = f'{k:03d}.wav'
        with wave.open(str(d / f), 'wb') as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(16000)
            w.writeframes(frames)
        rows.append({'id': int(i), 'ref': ref, 'file': f, 'samples': len(frames) // 2, 'gap': rng.uniform(2.0, 2.1)})
    (d / 'items.json').write_text(json.dumps({'set': name, 'lead': lead, 'items': rows}, ensure_ascii=False))
    print(name, len(rows), 'clips', round(sum(r['samples'] for r in rows) / 16000), 's')


if __name__ == '__main__':
    main()
