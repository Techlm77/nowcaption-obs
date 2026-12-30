# How NowCaption for OBS is put together

Each folder under `src/` does one job behind small headers. Only `src/obs/`, `src/ui/`, `src/outputs/live`,
`src/outputs/text-source`, `src/outputs/stream-captions` and `src/audio/resampler-obs.cpp` use OBS; only
`src/style/render` and `src/style/blur` use Qt. Everything else builds and is tested without either
(`nowcaption-core`), so most bugs can be reproduced with one test program.

## Data flow

```mermaid
%%{init: {"flowchart": {"wrappingWidth": 280, "nodeSpacing": 28, "rankSpacing": 42}, "themeVariables": {"fontSize": "15px"}}}%%
flowchart TB
    filter["<b>NowCaption filter</b><br/>obs/filter.cpp<br/><i>on OBS's audio thread</i>"]
    languages[("<b>Languages</b><br/>packs/languages.cpp")]

    subgraph worker["Caption worker thread, one per filter: audio/caption-worker.cpp"]
        buffer["<b>InputBuffer</b><br/>audio/input-buffer.cpp"]
        resampler["<b>Resampler</b>, to 16 kHz<br/>audio/resampler-obs.cpp"]
        captioner["<b>Captioner</b><br/>engine/"]
        buffer --> resampler -->|40 ms blocks| captioner
    end

    filter -->|copy, mono| buffer
    languages -.->|models| captioner

    captioner -->|caption passage| feed
    captioner -->|caption passage| text
    captioner -->|caption passage| stream
    captioner -->|finished lines| srt

    feed["<b>CaptionFeed</b><br/>outputs/caption-feed.cpp"] --> source["<b>NowCaption Captions source</b><br/>obs/source.cpp"]
    text["<b>TextSourceOutput</b><br/>outputs/text-source.cpp"] --> textsrc["<b>A Text source</b><br/>GDI+ or FreeType 2"]
    stream["<b>StreamCaptionsOutput</b><br/>outputs/stream-captions.cpp"] --> cea["<b>Captions</b><br/>in the stream"]
    srt["<b>SrtCollector</b><br/>outputs/srt.cpp"] --> file["<b>.srt file</b><br/>beside the recording"]

    classDef obs fill:#3d1252,stroke:#7a1a9c,color:#ffffff
    classDef work fill:#4c1240,stroke:#a8155e,color:#ffffff
    classDef out fill:#5c0f24,stroke:#d01030,color:#ffffff
    classDef result fill:#2a2a2a,stroke:#d01030,color:#ffffff
    classDef store fill:#2a2a2a,stroke:#7a1a9c,color:#ffffff
    class filter obs
    class buffer,resampler,captioner work
    class feed,text,stream,srt out
    class source,textsrc,cea,file result
    class languages store
    style worker fill:transparent,stroke:#a8155e,stroke-dasharray:4 3
```

1. **Filter** (`obs/filter.cpp`): copies each audio packet as mono on OBS's audio thread and returns straight away.
2. **Worker** (`audio/`): buffers the audio, resamples it to 16 kHz in 40 ms blocks (feeding silence in real time when
   the source stops) and runs the **Captioner** (`engine/`).
3. **Caption passages** (`on_passage`) go to the outputs: NowCaption's own caption source (through
   `outputs/caption-feed`), a Text source, and captions sent in the stream (`outputs/live`, `outputs/stream-captions`).
4. **Finished lines** (`on_line`) go to the `.srt` writer (`outputs/srt`).
5. **Languages** (`packs/languages`): the catalogue and what is installed; downloads run on their own thread, and the
   worker loads its models through it (`audio/model-source.h`).

## Folders and files

| Path | What it does |
|---|---|
| `src/platform/platform.{h,cpp}` | Everything that differs by OS: opening files by UTF-8 path, short (8.3) paths for sherpa-onnx on Windows, the default font, the fonts for characters it lacks (Japanese ones for Japanese, Devanagari ones for Hindi, then Simplified Chinese). The only `#ifdef _WIN32` / `__APPLE__` code. |
| `src/util/files.*` | Read and atomically replace files by UTF-8 path. |
| `src/util/json.*` | A small strict JSON reader (catalogue, manifests, test clip lists). |
| `src/engine/text.*` | Python's string rules the port needs (split, strip, isalnum, case) on UTF-32 text, so character offsets match the desktop app. |
| `src/engine/word-fixes.*` | The user's word fixes (the app's `WordFixes`): what the model mishears, fixed before punctuation; the user's spelling after it; the fixes as the filter keeps them. |
| `src/engine/words.*` | Chinese and Japanese as one word per character (`spaced`) and back (`unspaced`; `tight`: Japanese puts no space around Latin words and digits); the small kana and ー no row starts with (`non_starter`); Hindi's script (`has_devanagari`): the desktop app's `words.py`. |
| `src/engine/tokens.*` | The recogniser's text from its tokens, dropping a word repeated on one frame (`tokens.py`). |
| `src/engine/steady.*` | Beam-search text held steady once shown for 0.5 s (`steady.py`). |
| `src/engine/recognizer.h`, `sherpa.cpp` | The speech model and punctuation model behind small interfaces; `sherpa.cpp` is the only file that calls sherpa-onnx. |
| `src/engine/captioner.{h,cpp}` | Audio → lines: warm-up, decoding, line ends at pauses, restart after digital silence (`captioner.py`). |
| `src/engine/captioner-lines.cpp` | Lines → the caption passage: punctuation of the live lines, frozen older lines, growing words. |
| `src/engine/captioner-watch.cpp` | The overlap fix (`unstick`): a fresh stream when the model stops hearing a voice. |
| `src/packs/catalogue.*` | The list of downloadable languages (`languages-5.json`), checked as the app checks it. |
| `src/packs/manifest.*` | A pack's `manifest.json`, installed packs, which are complete. |
| `src/packs/names.*` | Shared checks: plain file names, pack ids, SHA-256 strings. |
| `src/packs/models.*` | Each language's model files and decoding (English files and their SHA-256s, Chinese beam search and hot words). |
| `src/packs/sha256.*` | SHA-256. |
| `src/packs/download.*` | One https download with libcurl (https-only redirects, size limit, SHA-256 on the way). |
| `src/packs/tar.*` | Safe unpacking of a pack's tar.gz: one folder, plain regular files only. |
| `src/packs/install.*` | Download → check → unpack → check every file → rename into place; English from plain files. |
| `src/packs/languages.*` | The languages for the plugin: state of each, one download at a time, model loading (`ModelSource`). |
| `src/audio/input-buffer.*` | Sound from OBS's audio thread to the worker: mix-down, at most 10 s waiting. |
| `src/audio/resampler.h`, `resampler-obs.cpp` | To 16 kHz, with OBS's own resampler. |
| `src/audio/caption-worker.*` | The filter's thread: models, 40 ms blocks, silence when the source stops, `CaptionSink` callbacks. |
| `src/audio/model-source.h` | The interface the worker loads models through. |
| `src/outputs/caption-feed.*` | Captions shared from a filter to caption sources, by the audio source's UUID. |
| `src/outputs/caption-rows.*` | The passage as a few rows of text with clearing and pacing (for the Text source and stream captions). |
| `src/outputs/text-source.*` | Writes rows into a Text (GDI+ / FreeType 2) source by name. |
| `src/outputs/rtl-rows.*` | Right-to-left rows made ready for the kind of Text source: FreeType 2 gets joined letters in the order they are seen; GDI+ gets each row between right-to-left marks. Which kind cannot show a language at all (`text_source_cannot_show`: Hindi in FreeType 2, which shapes nothing). |
| `src/outputs/arabic-shaping.*`, `arabic-forms.h` | Arabic-script letters in their joined forms (Unicode's presentation forms, from `tests/tools/arabic_forms.py`), for FreeType 2. |
| `src/outputs/stream-captions.*` | Captions sent in the stream (OBS's caption track): one caption a second, Latin-script languages only; the passage is made ready for the track before it is cut into rows. |
| `src/outputs/caption-track.*`, `caption-track-letters.h` | Text for the caption track, which libcaption ends a row at a character it lacks: a Latin letter it lacks goes as the nearest it has (š as s, ő as o, ș as s; from `tests/tools/caption_track_letters.py`), æ as ae, – as -, and anything else it lacks is left out. Vietnamese goes with base letters only, every mark left out (mỗi as moi, đường as duong: `caption_track_base_letters`). |
| `src/outputs/profanity.*` | The profanity filter: whole words (Chinese: runs of characters) from `data/profanity/<language>.txt`, masked, hidden or removed. |
| `src/outputs/srt.*` | Subtitle cues from final lines; the file beside the recording. |
| `src/outputs/live.*` | OBS front-end events: streaming/recording/virtual camera on, the streaming output, recording start/stop. |
| `src/style/caption-style.*` | The style settings and their defaults (the desktop app's look). |
| `src/style/word-tracker.*` | Words followed from update to update (appear times for fades; hidden after a silence); rows by characters. |
| `src/style/layout.*` | Rows of at most a width, from a measuring function (`break_rows`, shared with a Text source's rows: no row starts with a small kana or ー). |
| `src/style/bidi.*`, `bidi-table.h` | A passage written right to left (Arabic, Persian, Hebrew): each row placed from the right, Latin words kept in their order (the app's rule); each character's direction from Unicode's data (`tests/tools/bidi_table.py`). |
| `src/style/motion.*` | Easing, word fade, rows gliding up (the app's timings). |
| `src/style/render.*`, `blur.*` | Qt drawing: box, words as cached sprites with outline and blurred shadow; the fonts for the captions' language (`set_language`): for Hindi NowCaption's own Devanagari font first (`add_own_font`, called when the plugin loads), rows as tall as its vowel signs need; for Vietnamese room above the first row when the font's capitals with two marks (Ỗ Ẫ Ễ) rise above it (`top_room`). |
| `src/ui/filter-properties.*` | The filter's settings in OBS (language, download, Text source, stream captions, subtitles). |
| `src/ui/source-properties.*` | The caption source's settings (captions from, font, colours, outline, shadow, box, layout, motion). |
| `src/ui/status-text.*` | States in the user's words (from `data/locale/en-US.ini`). |
| `src/obs/plugin-main.cpp` | Module load/unload, registration, the languages folder. |
| `src/obs/filter.cpp` | The audio filter: joins InputBuffer, CaptionWorker and the outputs. |
| `src/obs/source.cpp` | The caption source: reads its feed each frame, draws, uploads the texture. |
| `data/languages.json` | The catalogue that comes with the plugin (a copy of the app's). |
| `data/locale/en-US.ini` | Every string the user sees. |
| `data/profanity/` | The profanity filter's lists (LDNOOBW, CC-BY-4.0) and the entries it leaves out. |
| `data/fonts/` | NowCaption Sans Devanagari, the caption source's font for Hindi: the desktop app's file (Noto Sans Devanagari cut down, OFL-1.1; `OFL.txt` beside it). |
| `cmake/common/sherpa-onnx.cmake` | Downloads sherpa-onnx 2.0.1's prebuilt static libraries, ONNX Runtime included (pinned SHA-256), for each OS; they are linked into the plugin (`SHERPA_ONNX_STATIC=OFF`: the shared ones beside it). `CMakeLists.txt` keeps their symbols inside the plugin. |
| `third_party/sherpa-onnx/` | sherpa-onnx's C API header and licence. |

## Tests

| Test | Covers |
|---|---|
| `tests/unit/test-text.cpp` | `engine/text`, `engine/words` |
| `tests/unit/test-words.cpp` | `engine/word-fixes`, and word fixes in the Captioner (the app's word fixes tests) |
| `tests/unit/test-tokens-steady.cpp` | `engine/tokens`, `engine/steady` |
| `tests/unit/test-captioner.cpp` | `engine/captioner*` with a scripted recogniser (line ends, silence restart, late marks, overlap fix) |
| `tests/unit/test-json.cpp`, `test-sha256.cpp` | `util/json`, `packs/sha256` |
| `tests/unit/test-catalogue.cpp` | `packs/catalogue`, `manifest`, `names`, `models` |
| `tests/unit/test-tar-install.cpp` | `packs/tar`, `packs/install`: good packs, path traversal, links, devices, wrong SHA-256/size, cut-off archives |
| `tests/unit/test-caption-worker.cpp` | `audio/input-buffer`, `audio/caption-worker` with fake models |
| `tests/unit/test-outputs.cpp` | `outputs/caption-rows`, `rtl-rows`, `arabic-shaping`, `profanity`, `srt`, `caption-feed`, which languages stream captions carry and the letters they send |
| `tests/unit/test-style.cpp` | `style/word-tracker`, `layout`, `bidi`, `motion`, `caption-style` |
| `tests/unit/test-render.cpp` | `style/render` (Qt offscreen): pixels of several styles, Hindi's glyphs and shaping in NowCaption's Devanagari font, Arabic's joined letters, Vietnamese's upper marks on the top row and the marks under the bottom row, frame time; writes PNGs |
| `tests/tools/replay_record.py` + `nowcaption-cli replay` | The port against the desktop app's Python Captioner, call for call, on real models |
| `tests/tools/reference.py` + `nowcaption-cli run` + `compare.py` | Word error rate of both engines on the same clips (`run-comparison.sh` runs all of it) |
| `tests/tools/test-download.sh` | `packs/download` + `install` against a local http server with a real pack |
| `tests/obs-headless/run.sh` | The plugin in a real, sealed-off OBS: captions into a Text source, the caption source, a recording with its .srt |
| `tests/obs-windows/` (`stage.py`, `obsws.py`, `tour.py`) | The CI's Windows package in OBS on Windows (a test VM): config, an obs-websocket client over an SSH tunnel, every language in turn on screen |
| `tests/tools/fleurs_set.py` | Test sets from FLEURS' own files, for languages the app's older check kit has no clips of |
| `tests/obs-clash/run-linux.sh` (+ `fetch-localvocal-linux.sh`) | Another plugin with its own ONNX Runtime (LocalVocal's official build) loaded first in the sealed OBS, both filters on the same speech: both work, only LocalVocal's ONNX Runtime is mapped |
| `tests/obs-smoke/smoke.py` + `.github/workflows/obs-smoke.yaml` | After every CI build: the packages in the official OBS 33.0.3 on macOS (Apple, Intel), Windows (also beside LocalVocal) and Ubuntu 26.04, recording `tests/data/speech-en.flac`: log line, captions, the .srt's word error rate |

Run the unit tests: `cmake -B build -DBUILD_TESTS=ON && cmake --build build && ctest --test-dir build`.
The results of every check so far are in [TEST-RESULTS.md](TEST-RESULTS.md).

## Where to look

| A user reports... | Look at | Reproduce with |
|---|---|---|
| Wrong or missing words | `engine/captioner*.cpp`, `engine/tokens.cpp`, `packs/models.cpp` (decoding settings); compare with the desktop app | `nowcaption-cli wav FILE.wav`, `run-comparison.sh`, `test-captioner` |
| Punctuation or capitals odd (English) | `engine/captioner-lines.cpp` (`format`, `punctuated`, `grown`) | `replay_record.py` + `nowcaption-cli replay` |
| Chinese or Japanese text jumps or has spaces | `engine/steady.cpp`, `engine/words.cpp` (`gap`, `tight`); the language's `tight` in `audio/caption-worker.cpp` (lines, subtitles), `obs/source.cpp` and `obs/filter.cpp` (rows) | `test-tokens-steady`, `test-text`, `test-style`, zh and ja replays |
| Japanese kanji look Chinese, or characters come from mixed fonts | `platform/platform.cpp` (`japanese_font_families`, `fallback_font_families`), `style/render.cpp` (`set_language`), `obs/source.cpp` (the feed's language) | `test-render` (its `japanese.png`) |
| Captions stop after two people talk at once | `engine/captioner-watch.cpp` | `test-captioner`, the `overlap-en` replay |
| Captions lag or come in bursts | `audio/caption-worker.cpp` (blocks, silence), `audio/input-buffer.cpp` (skipped sound warning in the OBS log) | `test-caption-worker` |
| Last words never appear when a video ends | `audio/caption-worker.cpp` (silence fed after `QUIET_AFTER_S`) | `test-caption-worker` |
| A language won't download | `packs/download.cpp` (curl, redirects, TLS), `packs/languages.cpp` | `nowcaption-cli install LANG DIR`, `test-download.sh` |
| A language won't install ("damaged", "does not match its manifest") | `packs/install.cpp`, `packs/tar.cpp`, `packs/manifest.cpp` | `test-tar-install`, `nowcaption-cli install` |
| The language list is wrong or a new language is missing | `packs/catalogue.cpp`, `data/languages.json`, Check for new languages (`Languages::check_for_new`) | `test-catalogue` |
| Font, colour, outline, shadow or box looks wrong | `style/render.cpp`, `style/caption-style.h`, `ui/source-properties.cpp` (settings → style) | `test-render` (look at its PNGs) |
| Rows wrap oddly, words fade or glide wrongly | `style/layout.cpp`, `style/motion.cpp`, `style/word-tracker.cpp` | `test-style` |
| Arabic or Persian words in the wrong order or against the wrong side | `style/bidi.cpp` (which passages read right to left, which words keep left to right), `style/render.cpp` (`sprite`) | `test-style`, `test-render` (its `persian-*.png`, `arabic*.png`) |
| The caption source shows nothing | `obs/source.cpp` (feed lookup, sample text), `outputs/caption-feed.cpp`, the filter's status (`ui/status-text.cpp`) | `test-outputs`, `obs-headless/run.sh` |
| The Text source is not updated | `outputs/text-source.cpp`, `outputs/caption-rows.cpp` | `test-outputs`, `obs-headless/run.sh` |
| Arabic or Persian in a Text source: letters apart or back to front | `outputs/rtl-rows.cpp` (by the source's kind), `outputs/arabic-shaping.cpp` | `test-outputs`, `obs-headless/run.sh` with `TEXT_FONT` |
| Hindi shows boxes, or its vowel signs and joined letters come apart | caption source: `style/render.cpp` (`set_style`: NowCaption's Devanagari font first), `obs/plugin-main.cpp` (adds it), `data/fonts/`; a Text (FreeType 2) source cannot draw Hindi at all (`outputs/rtl-rows.h`, the filter's note) | `test-render` (its `hindi.png`), `obs-headless/run.sh` with `hi` |
| Stream captions don't show on a platform | `outputs/stream-captions.cpp` (Latin only, 1 a second), `outputs/live.cpp` (streaming output); the platform must show captions sent in the video | a test stream to the platform |
| No .srt beside a recording | `outputs/srt.cpp`, `obs/filter.cpp` (`recording_stopped`), `outputs/live.cpp` | `test-outputs`, `obs-headless/run.sh` |
| OBS crashes when adding the filter or source | `obs/filter.cpp`, `obs/source.cpp` (create/destroy), `audio/caption-worker.cpp` (thread start/stop), `obs/plugin-main.cpp` | `obs-headless/run.sh`, OBS's crash log |
| High CPU | the model runs on 1 thread (`engine/sherpa.cpp`, `ModelFiles::threads`); drawing only when something changes (`obs/source.cpp`, `style/render.cpp` sprites) | `nowcaption-cli run` prints CPU seconds; `test-render` prints frame time |
| Windows: a model "could not be loaded" in a folder with non-English characters | `platform/platform.cpp` (`narrow_path`, 8.3 names) | Windows only |
| OBS crashes or the model fails to load only when another plugin is installed | another ONNX Runtime: the plugin must hold its own (`cmake/common/sherpa-onnx.cmake` static, `CMakeLists.txt` symbol options); check its imports/exports have no onnxruntime or sherpa | `tests/obs-clash/run-linux.sh`, CI's Windows + LocalVocal job |
| Linux: "cannot enable executable stack", the plugin is not loaded | `CMakeLists.txt` (`-z noexecstack`); `readelf -lW nowcaption-obs.so \| grep GNU_STACK` must say RW | CI's Ubuntu 26.04 job |
| Windows: a download fails with "the secure connection failed" | `packs/download.cpp` (Schannel; revocation lookups are best effort); a firewall that also blocks Windows' certificate service, or a missing root certificate | `tests/tools/test-download.sh` (Linux), a Windows PC |
| macOS: the plugin does not load (signing, quarantine) | `CMakeLists.txt`; a package downloaded with a browser is quarantined: Privacy & Security → Open Anyway | CI's macOS jobs (their downloads carry no quarantine) |

## Conventions

- Comments say why, not what; each header starts with what its module is for.
- Names: files `kebab-case`, types `CamelCase`, functions and variables `snake_case`, members end in `_`.
- Text inside the engine is UTF-32 (`nc::u32`); UTF-8 at its edges.
- Strings the user sees are only in `data/locale/en-US.ini`.
- `CMAKE_EXPORT_COMPILE_COMMANDS` is on; `.clangd` points at the `ubuntu-x86_64` preset's build folder.
