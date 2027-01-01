# Tests

What each test covers. The results of every check so far are in [TEST-RESULTS.md](TEST-RESULTS.md); for the files
behind a module's name, see [ARCHITECTURE.md](ARCHITECTURE.md#folders-and-files).

## Unit tests

The programs in `tests/unit/`, built and run with:

```sh
cmake -B build -DBUILD_TESTS=ON && cmake --build build && ctest --test-dir build
```

| Test | Covers |
|---|---|
| `test-text.cpp` | `engine/text`, `engine/words` |
| `test-words.cpp` | `engine/word-fixes`, and word fixes in the Captioner (the app's word fixes tests) |
| `test-tokens-steady.cpp` | `engine/tokens`, `engine/steady` |
| `test-captioner.cpp` | `engine/captioner*` with a scripted recogniser (line ends, silence restart, late marks, overlap fix, the source muted) |
| `test-json.cpp`, `test-sha256.cpp` | `util/json`, `packs/sha256` |
| `test-catalogue.cpp` | `packs/catalogue`, `manifest`, `names`, `models` |
| `test-tar-install.cpp` | `packs/tar`, `packs/install`: good packs, path traversal, links, devices, wrong SHA-256/size, cut-off archives |
| `test-output-gate.cpp` | `audio/output-gate`, and the cuts of `audio/input-buffer`: only what OBS puts out, bit for bit |
| `test-caption-worker.cpp` | `audio/input-buffer`, `audio/caption-worker` with fake models |
| `test-outputs.cpp` | `outputs/caption-rows`, `rtl-rows`, `arabic-shaping`, `profanity`, `srt`, `caption-feed`, which languages stream captions carry and the letters they send |
| `test-style.cpp` | `style/word-tracker`, `layout`, `bidi`, `motion`, `caption-style` |
| `test-render.cpp` | `style/render` (Qt offscreen); writes PNGs (see below) |

`test-render.cpp` checks the pixels of several styles, Hindi's glyphs and shaping in NowCaption's Devanagari font,
Arabic's joined letters, Vietnamese's upper marks on the top row and the marks under the bottom row, and the frame
time.

## On OBS's own library

| Test | Covers |
|---|---|
| `tests/obs-filter/test-obs-filter.cpp` | `obs/filter.cpp`, `obs/output-tap` and `audio/` on a source of the real libobs, with a made-up speech model: nothing captioned while the source is muted or turned down to zero, push-to-mute is held, push-to-talk is not pressed, the source is off or not on air, or the filter is off; captioned while it is on air in another canvas only, not in a preview or a view; the line ends where it was silenced; the filter moved to another source, or swapped by OBS's undo |

`ctest` runs it as `obs-filter` when the plugin is built too (`BUILD_PLUGIN`, on by default), and so does CI's Ubuntu
build, with the OBS the plugin is built against (31.1.1). It needs no OBS window and no sound devices. On Linux it needs
`xvfb-run`, for OBS's hotkeys: without it CMake warns, and the test fails instead of being left out.

`test-obs-filter speech SPEECH.wav MODELS_DIR OUT.txt` runs the filter with the real English model on a recording and
writes down every block of sound the model was given, so two builds of the plugin can be compared byte for byte.

## Translations

`ctest` runs this check too, as `locales`, when Python 3 is installed. To run it on its own:

```sh
python3 tests/tools/check_locales.py
```

| Test | Covers |
|---|---|
| `tests/tools/check_locales.py` | The interface translations (`data/locale/*.ini`: the same keys and placeholders as `en-US.ini`, read the way OBS reads them) and the translated guides (`docs/guide/`) |

## Against the desktop app

| Test | Covers |
|---|---|
| `tests/tools/replay_record.py` + `nowcaption-cli replay` | The port against the desktop app's Python Captioner, call for call, on real models |
| `tests/tools/reference.py` + `nowcaption-cli run` + `compare.py` | Word error rate of both engines on the same clips (`run-comparison.sh` runs all of it) |
| `tests/tools/fleurs_set.py` | Test sets from FLEURS' own files, for languages the app's older check kit has no clips of |

## Downloads

| Test | Covers |
|---|---|
| `tests/tools/test-download.sh` | `packs/download` + `install` against a local http server with a real pack |

## In a real OBS

| Test | Covers |
|---|---|
| `tests/obs-headless/run.sh` | The plugin in a real, sealed-off OBS: captions into a Text source, the caption source, a recording with its .srt; with `MUTE` and `MUTED_REFS`, the speech silenced in every way OBS has, not on air, or on air in a second canvas only (its own, or Aitum Vertical's with `FIRST_PLUGIN`) |
| `tests/obs-windows/` (`stage.py`, `obsws.py`, `tour.py`) | The CI's Windows package in OBS on Windows (a test VM): config, an obs-websocket client over an SSH tunnel, every language in turn on screen |
| `tests/obs-clash/run-linux.sh` (+ `fetch-localvocal-linux.sh`) | Another plugin with its own ONNX Runtime (LocalVocal's official build) loaded first in the sealed OBS, both filters on the same speech: both work, only LocalVocal's ONNX Runtime is mapped |
| `tests/obs-smoke/smoke.py` + `.github/workflows/obs-smoke.yaml` | After every CI build: the packages in the official OBS 33.0.3 on macOS (Apple, Intel), Windows (also beside LocalVocal) and Ubuntu 26.04, recording `tests/data/speech-en.flac`: log line, captions, the .srt's word error rate |
