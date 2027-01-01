# Where to look when something goes wrong

For each problem a user might report: the code to look at, and what reproduces it. Paths such as `engine/` and `obs/`
are under `src/`; `data/`, `cmake/`, `tests/` and `CMakeLists.txt` are at the top of the repository. See also
[what each file does](ARCHITECTURE.md#folders-and-files) and [what each test covers](TESTING.md).

- [Words and timing](#words-and-timing)
- [How captions look](#how-captions-look)
- [Where captions go](#where-captions-go)
- [Languages and downloads](#languages-and-downloads)
- [Loading, crashes and CPU use](#loading-crashes-and-cpu-use)

## Words and timing

| A user reports... | Look at | Reproduce with |
|---|---|---|
| Wrong or missing words | `engine/captioner*.cpp`, `engine/tokens.cpp`, `packs/models.cpp` (decoding settings); compare with the desktop app | `nowcaption-cli wav FILE.wav`, `run-comparison.sh`, `test-captioner` |
| Punctuation or capitals odd (English) | `engine/captioner-lines.cpp` (`format`, `punctuated`, `grown`) | `replay_record.py` + `nowcaption-cli replay` |
| Captions stop after two people talk at once | `engine/captioner-watch.cpp` | `test-captioner`, the `overlap-en` replay |
| Captions lag or come in bursts | `audio/caption-worker.cpp` (blocks, silence), `audio/input-buffer.cpp` (skipped sound warning in the OBS log) | `test-caption-worker` |
| Captions of what was said while muted, or none when not muted | `obs/output-tap.cpp` (what OBS decides: the muted flag, the volume, on air or not, the filter on), `audio/output-gate.cpp`; a filter after NowCaption's that gives no sound on | `test-obs-filter`, `test-output-gate`, `obs-headless/run.sh` with `MUTE` |
| Last words never appear when a video ends | `audio/caption-worker.cpp` (silence fed after `QUIET_AFTER_S`) | `test-caption-worker` |

## How captions look

| A user reports... | Look at | Reproduce with |
|---|---|---|
| Font, colour, outline, shadow or box looks wrong | `style/render.cpp`, `style/caption-style.h`, `ui/source-properties.cpp` (settings → style) | `test-render` (look at its PNGs) |
| Rows wrap oddly, words fade or glide wrongly | `style/layout.cpp`, `style/motion.cpp`, `style/word-tracker.cpp` | `test-style` |
| Chinese or Japanese text jumps or has spaces | `engine/steady.cpp`, `engine/words.cpp` (`gap`, `tight`); the language's `tight` in `audio/caption-worker.cpp` (lines, subtitles), `obs/source.cpp` and `obs/filter.cpp` (rows) | `test-tokens-steady`, `test-text`, `test-style`, zh and ja replays |
| Japanese kanji look Chinese, or characters come from mixed fonts | `platform/platform.cpp` (`japanese_font_families`, `fallback_font_families`), `style/render.cpp` (`set_language`), `obs/source.cpp` (the feed's language) | `test-render` (its `japanese.png`) |
| Arabic or Persian words in the wrong order or against the wrong side | `style/bidi.cpp` (which passages read right to left, which words keep left to right), `style/render.cpp` (`sprite`) | `test-style`, `test-render` (its `persian-*.png`, `arabic*.png`) |
| Hindi shows boxes, or its vowel signs and joined letters come apart | caption source: `style/render.cpp` (`set_style`: NowCaption's Devanagari font first), `obs/plugin-main.cpp` (adds it), `data/fonts/`; a Text (FreeType 2) source cannot draw Hindi at all (`outputs/rtl-rows.h`, the filter's note) | `test-render` (its `hindi.png`), `obs-headless/run.sh` with `hi` |

## Where captions go

| A user reports... | Look at | Reproduce with |
|---|---|---|
| The caption source shows nothing | `obs/source.cpp` (feed lookup, sample text), `outputs/caption-feed.cpp`, the filter's status (`ui/status-text.cpp`) | `test-outputs`, `obs-headless/run.sh` |
| The Text source is not updated | `outputs/text-source.cpp`, `outputs/caption-rows.cpp` | `test-outputs`, `obs-headless/run.sh` |
| Arabic or Persian in a Text source: letters apart or back to front | `outputs/rtl-rows.cpp` (by the source's kind), `outputs/arabic-shaping.cpp` | `test-outputs`, `obs-headless/run.sh` with `TEXT_FONT` |
| Stream captions don't show on a platform | `outputs/stream-captions.cpp` (Latin only, 1 a second), `outputs/live.cpp` (streaming output); the platform must show captions sent in the video | a test stream to the platform |
| No .srt beside a recording | `outputs/srt.cpp`, `obs/filter.cpp` (`recording_stopped`), `outputs/live.cpp` | `test-outputs`, `obs-headless/run.sh` |

## Languages and downloads

| A user reports... | Look at | Reproduce with |
|---|---|---|
| A language won't download | `packs/download.cpp` (curl, redirects, TLS), `packs/languages.cpp` | `nowcaption-cli install LANG DIR`, `test-download.sh` |
| A language won't install ("damaged", "does not match its manifest") | `packs/install.cpp`, `packs/tar.cpp`, `packs/manifest.cpp` | `test-tar-install`, `nowcaption-cli install` |
| The language list is wrong or a new language is missing | `packs/catalogue.cpp`, `data/languages.json`, Check for new languages (`Languages::check_for_new`) | `test-catalogue` |
| Windows: a download fails with "the secure connection failed" | `packs/download.cpp` (Schannel; revocation lookups are best effort); a firewall that also blocks Windows' certificate service, or a missing root certificate | `tests/tools/test-download.sh` (Linux), a Windows PC |

## Loading, crashes and CPU use

| A user reports... | Look at | Reproduce with |
|---|---|---|
| OBS crashes when adding the filter or source | `obs/filter.cpp`, `obs/source.cpp` (create/destroy), `audio/caption-worker.cpp` (thread start/stop), `obs/plugin-main.cpp` | `obs-headless/run.sh`, OBS's crash log |
| OBS crashes or the model fails to load only when another plugin is installed | another ONNX Runtime: the plugin must hold its own (`cmake/common/sherpa-onnx.cmake` static, `CMakeLists.txt` symbol options); check its imports/exports have no onnxruntime or sherpa | `tests/obs-clash/run-linux.sh`, CI's Windows + LocalVocal job |
| Linux: "cannot enable executable stack", the plugin is not loaded | `CMakeLists.txt` (`-z noexecstack`); `readelf -lW nowcaption-obs.so \| grep GNU_STACK` must say RW | CI's Ubuntu 26.04 job |
| macOS: the plugin does not load (signing, quarantine) | `CMakeLists.txt`; a package downloaded with a browser is quarantined: Privacy & Security → Open Anyway | CI's macOS jobs (their downloads carry no quarantine) |
| Windows: a model "could not be loaded" in a folder with non-English characters | `platform/platform.cpp` (`narrow_path`, 8.3 names) | Windows only |
| High CPU | the model runs on 1 thread (`engine/sherpa.cpp`, `ModelFiles::threads`); drawing only when something changes (`obs/source.cpp`, `style/render.cpp` sprites) | `nowcaption-cli run` prints CPU seconds; `test-render` prints frame time |
