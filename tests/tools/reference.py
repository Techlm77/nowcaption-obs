#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""The desktop app's own engine on a set of test clips, fed exactly as tests/nowcaption-cli feeds the
plugin's C++ engine, so the two can be compared (tests/compare.py).

The clips are played as one continuous recording: `lead` samples of digital silence, then each clip
followed by its gap of digital silence (as the app hears a video with pauses between clips), all in 40 ms
blocks of 16-bit samples. The Captioner's clock (the start time of each line) is the audio clock, so each
caption line can be put with the clip it was heard in. Writes JSON: every caption passage shown, every
line (start time and text, as shown), the raw text, and the clips with their references.

    PYTHON -I tests/reference.py SET_DIR LANGUAGE OUT.json [--pack FOLDER] [--words WORDS.json]

SET_DIR: a folder with items.json ({lead, items: [{id, ref, file, samples, gap}]}) and the clips as
16 kHz mono 16-bit WAV files (NowCaption Web's test/lang_clips.py writes such sets).
LANGUAGE: en (NowCaption's English model and the punctuation model, from $NOWCAPTION_MODELS) or a pack's
language with --pack FOLDER.
$NOWCAPTION_SRC: the desktop app's src folder (default ~/Documents/NowCaption-1.2.7/src); its
requirements (NumPy, sherpa-onnx 2.0.1) must be importable.
"""
import json
import os
import sys
import tempfile
import time
import wave
from pathlib import Path

import numpy as np

BLOCK = 640
RATE = 16000


def main():
    args = sys.argv[1:]
    pack_folder = None
    if '--pack' in args:
        k = args.index('--pack')
        pack_folder = args[k + 1]
        del args[k:k + 2]
    words_file = None
    if '--words' in args:
        k = args.index('--words')
        words_file = args[k + 1]
        del args[k:k + 2]
    set_dir, language, out_path = Path(args[0]), args[1], Path(args[2])
    base = Path(tempfile.mkdtemp(prefix='nc-obs-ref-'))
    for k in ('XDG_CONFIG_HOME', 'XDG_DATA_HOME', 'XDG_CACHE_HOME', 'XDG_STATE_HOME'):
        os.environ[k] = str(base / k.lower())  # nothing touches the user's NowCaption settings or history
    sys.path.insert(0, os.environ.get('NOWCAPTION_SRC', str(Path.home() / 'Documents/NowCaption-1.2.7/src')))
    from nowcaption import engine, words
    from nowcaption.engine import captioner as captioner_module

    clock = {'t': 0.0}

    class AudioClock:  # the Captioner's time.time(): the audio fed so far
        @staticmethod
        def time():
            return clock['t']

    captioner_module.time = AudioClock

    if pack_folder:
        pack = engine.packs.read_pack(Path(pack_folder))
        assert pack is not None, pack_folder
        rec, punct = engine.models.load_models(pack=pack)
        cased = pack.cased
    else:
        rec, punct = engine.models.load_models()
        cased = False
    passages = []
    fixes = words.WordFixes(words.load_words(words_file)) if words_file else words.WordFixes()
    # Japanese runs Latin words on (words.tight, the app's worker passes it; older apps have neither)
    tight = {'tight': bool(pack_folder) and words.tight(language)} if hasattr(words, 'tight') else {}
    cap = engine.Captioner(rec, punct, on_update=passages.append, keep_raw=True, cased=cased, fixes=fixes,
                           store=engine.TranscriptStore(tempfile.mkdtemp(prefix='nc-store-', dir=base)), **tight)

    meta = json.loads((set_dir / 'items.json').read_text())
    pieces, clips, at = [np.zeros(meta.get('lead', 0), np.int16)], [], meta.get('lead', 0)
    for it in meta['items']:
        with wave.open(str(set_dir / it['file'])) as w:
            assert w.getframerate() == RATE and w.getnchannels() == 1 and w.getsampwidth() == 2
            x = np.frombuffer(w.readframes(w.getnframes()), np.int16)
        clips.append({'id': it['id'], 'ref': it['ref'], 'start': at / RATE})
        gap = np.zeros(int(round(it['gap'] * RATE)), np.int16)
        pieces += [x, gap]
        at += len(x) + len(gap)
    audio = np.concatenate(pieces)
    t0 = time.process_time()
    fed = 0
    for i in range(0, len(audio), BLOCK):
        b = audio[i:i + BLOCK]
        clock['t'] = fed / RATE
        cap.feed(b.tobytes())
        fed += len(b)
    clock['t'] = fed / RATE
    cap.finish()
    cpu = time.process_time() - t0
    lines = [[round(ts, 4), text] for ts, text in cap.timed_lines()]
    out = {'engine': 'NowCaption desktop app (Python), sherpa-onnx ' + getattr(engine.models, '__name__', ''),
           'language': language, 'cased': cased, 'audio_s': len(audio) / RATE, 'cpu_s': cpu,
           'unstuck': cap.unstuck, 'passages': passages, 'lines': lines, 'raw': cap.raw_text(), 'clips': clips}
    out_path.write_text(json.dumps(out, ensure_ascii=False, indent=0))
    print(f'{language}: {len(clips)} clips, {len(audio) / RATE:.0f} s of audio, {len(lines)} lines, '
          f'{len(passages)} updates, CPU {cpu:.1f} s')


if __name__ == '__main__':
    main()
