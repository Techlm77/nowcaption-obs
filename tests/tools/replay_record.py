#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""A recording of the desktop app's Captioner at work, to check the plugin's port of it apart from the speech
engine (`nowcaption-cli replay`). The real models decode the clips, fed as tests/reference.py feeds them, and
every call the Captioner makes to them is written down in order: each stream made, the audio accepted (its
length and a fingerprint of its samples), every is_ready answer, every decode, every result with its text,
every reset, and every punctuation call with its answer. The replay then gives the C++ Captioner the same
audio and a recogniser that answers from the recording: a faithful port makes the same calls in the same
order and shows the same caption passages and lines, character for character.

    PYTHON -I tests/replay_record.py SET_DIR LANGUAGE OUT.json [--pack FOLDER] [--words WORDS.json]
Writes OUT.json and OUT.pcm (the audio fed, 16-bit).
"""
import json
import os
import sys
import tempfile
import wave
from pathlib import Path

import numpy as np

BLOCK = 640
RATE = 16000


def fingerprint(samples):
    v = np.asarray(samples, np.float64) * 32768
    n = np.rint(v).astype(np.int64)
    assert np.array_equal(n, v), 'a sample that is not 16-bit'
    return int(np.dot(n, np.arange(len(n), dtype=np.int64) % 65521 + 1))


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
    base = Path(tempfile.mkdtemp(prefix='nc-obs-replay-'))
    for k in ('XDG_CONFIG_HOME', 'XDG_DATA_HOME', 'XDG_CACHE_HOME', 'XDG_STATE_HOME'):
        os.environ[k] = str(base / k.lower())
    sys.path.insert(0, os.environ.get('NOWCAPTION_SRC', str(Path.home() / 'Documents/NowCaption-1.2.7/src')))
    from nowcaption import engine, words
    from nowcaption.engine import captioner as captioner_module

    clock = {'t': 0.0}

    class AudioClock:
        @staticmethod
        def time():
            return clock['t']

    captioner_module.time = AudioClock
    if pack_folder:
        pack = engine.packs.read_pack(Path(pack_folder))
        real, punct = engine.models.load_models(pack=pack)
        cased = pack.cased
    else:
        real, punct = engine.models.load_models()
        cased = False
    log = []

    class Stream:
        def __init__(self, s, sid):
            self.s, self.id = s, sid

        def accept_waveform(self, rate, samples):
            log.append(['accept', self.id, len(samples), fingerprint(samples)])
            self.s.accept_waveform(rate, samples)

    class Recorder:
        rewrites = bool(getattr(real, 'rewrites', False))

        def __init__(self):
            self.made = 0

        def create_stream(self):
            s = Stream(real.create_stream(), self.made)
            self.made += 1
            log.append(['create', s.id])
            return s

        def is_ready(self, s):
            ready = bool(real.is_ready(s.s))
            log.append(['ready', s.id, ready])
            return ready

        def decode_stream(self, s):
            log.append(['decode', s.id])
            real.decode_stream(s.s)

        def get_result(self, s):
            text = real.get_result(s.s)
            log.append(['result', s.id, text])
            return text

        def reset(self, s):
            log.append(['reset', s.id])
            real.reset(s.s)

    class Punct:
        def add_punctuation_with_case(self, text):
            out = punct.add_punctuation_with_case(text)
            log.append(['punct', text, out])
            return out

    passages, lines = [], []
    fixes = words.WordFixes(words.load_words(words_file)) if words_file else words.WordFixes()
    # Japanese runs Latin words on (words.tight, the app's worker passes it; older apps have neither)
    tight = {'tight': bool(pack_folder) and words.tight(language)} if hasattr(words, 'tight') else {}
    cap = engine.Captioner(Recorder(), Punct() if punct else None, on_update=passages.append, cased=cased,
                           fixes=fixes,
                           store=engine.TranscriptStore(tempfile.mkdtemp(prefix='nc-store-', dir=base)), **tight)
    meta = json.loads((set_dir / 'items.json').read_text())
    pieces = [np.zeros(meta.get('lead', 0), np.int16)]
    for it in meta['items']:
        with wave.open(str(set_dir / it['file'])) as w:
            pieces.append(np.frombuffer(w.readframes(w.getnframes()), np.int16))
        pieces.append(np.zeros(int(round(it['gap'] * RATE)), np.int16))
    audio = np.concatenate(pieces)
    fed = 0
    for i in range(0, len(audio), BLOCK):
        b = audio[i:i + BLOCK]
        clock['t'] = fed / RATE
        cap.feed(b.tobytes())
        fed += len(b)
    clock['t'] = fed / RATE
    cap.finish()
    lines = [[round(ts, 6), text] for ts, text in cap.timed_lines()]
    out_path.with_suffix('.pcm').write_bytes(audio.astype('<i2').tobytes())
    out_path.write_text(json.dumps({'language': language, 'cased': cased, 'tight': tight.get('tight', False),
                                    'rewrites': Recorder.rewrites,
                                    'words': [list(f) for f in fixes.fixes],
                                    'punctuation': punct is not None, 'unstuck': cap.unstuck, 'log': log,
                                    'passages': passages, 'lines': lines}, ensure_ascii=False))
    print(f'{language}: {len(log)} calls, {len(passages)} updates, {len(lines)} lines, unstuck {cap.unstuck}')


if __name__ == '__main__':
    main()
