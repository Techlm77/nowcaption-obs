# Test data

`speech-en.flac` (46.4 s, 16 kHz mono) is two utterances from LibriSpeech dev-clean, speaker 1272
(1272-128104-0002 and 1272-128104-0004), with 1.5 s of silence before, between and after them.
`speech-en.json` holds what is said in each. LibriSpeech is CC-BY-4.0: https://www.openslr.org/12
(V. Panayotov, G. Chen, D. Povey and S. Khudanpur, "LibriSpeech: an ASR corpus based on public domain audio
books", ICASSP 2015). Made with `tests/obs-headless/make-speech.py`, then encoded as FLAC.

The OBS smoke test (`tests/obs-smoke/smoke.py`, run by `.github/workflows/obs-smoke.yaml`) plays it in OBS.
