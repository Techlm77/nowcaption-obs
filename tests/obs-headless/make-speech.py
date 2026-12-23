#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Speech for the headless OBS test: real recordings (16 kHz mono WAV, e.g. LibriSpeech's, CC-BY-4.0) one after
another with a pause between them, as a video with speech would play, and their references.

    python3 -I make-speech.py OUT.wav REFS.json CLIP.wav:"reference" [CLIP.wav:"reference" ...]
"""
import json
import sys
import wave

RATE = 16000


def main():
    out, refs = sys.argv[1], sys.argv[2]
    pause = b'\0\0' * int(1.5 * RATE)
    frames, texts = [pause], []
    for spec in sys.argv[3:]:
        path, _, ref = spec.partition(':')
        with wave.open(path) as w:
            assert (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (RATE, 1, 2), path
            frames += [w.readframes(w.getnframes()), pause]
        texts.append(ref)
    with wave.open(out, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b''.join(frames))
    with open(refs, 'w', encoding='utf-8') as f:
        json.dump(texts, f, ensure_ascii=False)
    print(f'{out}: {sum(len(x) for x in frames) / 2 / RATE:.1f} s, {len(texts)} clips')


if __name__ == '__main__':
    main()
