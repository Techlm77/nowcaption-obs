# How NowCaption for OBS is put together

A map of the code for contributors: how sound becomes captions, what each file does, and the conventions to follow.

- [Data flow](#data-flow)
- [Folders and files](#folders-and-files)
- [Tests](TESTING.md): what each test covers, and how to run them
- [Where to look](DEBUGGING.md): the code and the test for each kind of problem
- [Conventions](#conventions)

Each folder under `src/` does one job behind small headers. Most of it needs neither OBS nor Qt:

| Needs | Only these |
|---|---|
| OBS | `src/obs/`, `src/ui/`, `src/outputs/live`, `src/outputs/text-source`, `src/outputs/stream-captions`, `src/audio/resampler-obs.cpp` |
| Qt | `src/style/render`, `src/style/blur` |

Everything else builds and is tested without either (`nowcaption-core`), so most bugs can be reproduced with one test
program.

## Data flow

```mermaid
%%{init: {"flowchart": {"wrappingWidth": 280, "nodeSpacing": 28, "rankSpacing": 42}, "themeVariables": {"fontSize": "15px"}}}%%
flowchart TB
    filter["<b>NowCaption filter</b><br/>obs/filter.cpp<br/><i>on OBS's audio thread</i>"]
    gate["<b>OutputGate</b><br/>audio/output-gate.cpp<br/><i>waits for OBS's decision</i>"]
    languages[("<b>Languages</b><br/>packs/languages.cpp")]

    subgraph worker["Caption worker thread, one per filter: audio/caption-worker.cpp"]
        buffer["<b>InputBuffer</b><br/>audio/input-buffer.cpp"]
        resampler["<b>Resampler</b>, to 16 kHz<br/>audio/resampler-obs.cpp"]
        captioner["<b>Captioner</b><br/>engine/"]
        buffer --> resampler -->|40 ms blocks| captioner
    end

    filter -->|copy, mono| gate
    gate -->|only what OBS puts out| buffer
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
    class filter,gate obs
    class buffer,resampler,captioner work
    class feed,text,stream,srt out
    class source,textsrc,cea,file result
    class languages store
    style worker fill:transparent,stroke:#a8155e,stroke-dasharray:4 3
```

1. **Filter** (`obs/filter.cpp`): copies each audio packet as mono on OBS's audio thread and returns straight away. OBS
   decides only after its filters whether it puts a packet out (mute, volume, push-to-talk and so on), so the copy waits in the
   `OutputGate` until `obs/output-tap` hears the decision, moments later on the same thread. A packet that is not put
   out is forgotten, and the sound is cut there: the caption line ends, and a new stream hears what comes next.
2. **Worker** (`audio/`): buffers the audio, resamples it to 16 kHz in 40 ms blocks (feeding silence in real time when
   the source stops) and runs the **Captioner** (`engine/`).
3. **Caption passages** (`on_passage`) go to the outputs: NowCaption's own caption source (through
   `outputs/caption-feed`), a Text source, and captions sent in the stream (`outputs/live`, `outputs/stream-captions`).
4. **Finished lines** (`on_line`) go to the `.srt` writer (`outputs/srt`).
5. **Languages** (`packs/languages`): the catalogue and what is installed; downloads run on their own thread, and the
   worker loads its models through it (`audio/model-source.h`).

## Folders and files

### `src/platform/`: what differs by system

`platform.{h,cpp}` holds everything that differs by OS, and the only `#ifdef _WIN32` / `__APPLE__` code:

- opening files by UTF-8 path, and short (8.3) paths for sherpa-onnx on Windows
- the default font
- the fonts for characters it lacks: Japanese ones for Japanese, Devanagari ones for Hindi, then Simplified Chinese

### `src/util/`: small helpers

| File | What it does |
|---|---|
| `files.*` | Read and atomically replace files by UTF-8 path. |
| `json.*` | A small strict JSON reader (catalogue, manifests, test clip lists). |

### `src/engine/`: sound to caption text

A port of the desktop app's engine; the `.py` names are the app's modules.

| File | What it does |
|---|---|
| `text.*` | Python's string rules the port needs (split, strip, isalnum, case) on UTF-32 text, so character offsets match the desktop app. |
| `word-fixes.*` | The user's word fixes (the app's `WordFixes`): what the model mishears, fixed before punctuation; the user's spelling after it; the fixes as the filter keeps them. |
| `words.*` | Chinese and Japanese as one word per character, and Hindi's script: the desktop app's `words.py` (see below). |
| `tokens.*` | The recogniser's text from its tokens, dropping a word repeated on one frame (`tokens.py`). |
| `steady.*` | Beam-search text held steady once shown for 0.5 s (`steady.py`). |
| `recognizer.h`, `sherpa.cpp` | The speech model and punctuation model behind small interfaces; `sherpa.cpp` is the only file that calls sherpa-onnx. |
| `captioner.{h,cpp}` | Audio → lines: warm-up, decoding, line ends at pauses, restart after digital silence (`captioner.py`). |
| `captioner-lines.cpp` | Lines → the caption passage: punctuation of the live lines, frozen older lines, growing words. |
| `captioner-watch.cpp` | The overlap fix (`unstick`): a fresh stream when the model stops hearing a voice. |

In `words.*`:

- `spaced` makes Chinese and Japanese one word per character, and `unspaced` puts them back.
- `tight`: Japanese puts no space around Latin words and digits.
- `non_starter`: the small kana and ー no row starts with.
- `has_devanagari`: Hindi's script.

### `src/packs/`: languages and downloads

| File | What it does |
|---|---|
| `catalogue.*` | The list of downloadable languages (`languages-5.json`), checked as the app checks it. |
| `manifest.*` | A pack's `manifest.json`, installed packs, which are complete. |
| `names.*` | Shared checks: plain file names, pack ids, SHA-256 strings. |
| `models.*` | Each language's model files and decoding (English files and their SHA-256s, Chinese beam search and hot words). |
| `sha256.*` | SHA-256. |
| `download.*` | One https download with libcurl (https-only redirects, size limit, SHA-256 on the way). |
| `tar.*` | Safe unpacking of a pack's tar.gz: one folder, plain regular files only. |
| `install.*` | Download → check → unpack → check every file → rename into place; English from plain files. |
| `languages.*` | The languages for the plugin: state of each, one download at a time, model loading (`ModelSource`). |

### `src/audio/`: from OBS's audio thread to the engine

| File | What it does |
|---|---|
| `output-gate.*` | Only the sound OBS puts out goes on: each packet waits for OBS's decision. |
| `input-buffer.*` | Sound from OBS's audio thread to the worker: mix-down, at most 10 s waiting, cuts where the source was muted. |
| `resampler.h`, `resampler-obs.cpp` | To 16 kHz, with OBS's own resampler. |
| `caption-worker.*` | The filter's thread: models, 40 ms blocks, silence when the source stops, `CaptionSink` callbacks. |
| `model-source.h` | The interface the worker loads models through. |

### `src/outputs/`: where captions go

| File | What it does |
|---|---|
| `caption-feed.*` | Captions shared from a filter to caption sources, by the audio source's UUID. |
| `caption-rows.*` | The passage as a few rows of text with clearing and pacing (for the Text source and stream captions). |
| `text-source.*` | Writes rows into a Text (GDI+ / FreeType 2) source by name. |
| `rtl-rows.*` | Right-to-left rows made ready for the kind of Text source (see below). |
| `arabic-shaping.*`, `arabic-forms.h` | Arabic-script letters in their joined forms (Unicode's presentation forms, from `tests/tools/arabic_forms.py`), for FreeType 2. |
| `stream-captions.*` | Captions sent in the stream (OBS's caption track): one caption a second, Latin-script languages only; the passage is made ready for the track before it is cut into rows. |
| `caption-track.*`, `caption-track-letters.h` | Text for the caption track, with the letters it lacks replaced (see below). |
| `profanity.*` | The profanity filter: whole words (Chinese: runs of characters) from `data/profanity/<language>.txt`, masked, hidden or removed. |
| `srt.*` | Subtitle cues from final lines; the file beside the recording. |
| `live.*` | OBS front-end events: streaming/recording/virtual camera on, the streaming output, recording start/stop. |

**Right-to-left rows** (`rtl-rows.*`): FreeType 2 gets joined letters in the order they are seen; GDI+ gets each row
between right-to-left marks. `text_source_cannot_show` says which kind cannot show a language at all: Hindi in
FreeType 2, which shapes nothing.

**The caption track** (`caption-track.*`): libcaption ends a row at a character it lacks, so the text is changed first:

- A Latin letter it lacks goes as the nearest it has: š as s, ő as o, ș as s (from
  `tests/tools/caption_track_letters.py`).
- æ goes as ae, and – as -.
- Anything else it lacks is left out.
- Vietnamese goes with base letters only, every mark left out: mỗi as moi, đường as duong
  (`caption_track_base_letters`).

### `src/style/`: how captions look

| File | What it does |
|---|---|
| `caption-style.*` | The style settings and their defaults (the desktop app's look). |
| `word-tracker.*` | Words followed from update to update (appear times for fades; hidden after a silence); rows by characters. |
| `layout.*` | Rows of at most a width, from a measuring function (`break_rows`, shared with a Text source's rows: no row starts with a small kana or ー). |
| `bidi.*`, `bidi-table.h` | A passage written right to left (Arabic, Persian, Hebrew): each row placed from the right, Latin words kept in their order (the app's rule). Each character's direction comes from Unicode's data (`tests/tools/bidi_table.py`). |
| `motion.*` | Easing, word fade, rows gliding up (the app's timings). |
| `render.*`, `blur.*` | Qt drawing: box, words as cached sprites with outline and blurred shadow; the fonts for the captions' language (see below). |

`render.*` picks the fonts for the captions' language (`set_language`) and makes room for its marks:

- **Hindi:** NowCaption's own Devanagari font first (`add_own_font`, called when the plugin loads), and rows as tall as
  its vowel signs need.
- **Vietnamese:** room above the first row when the font's capitals with two marks (Ỗ Ẫ Ễ) rise above it (`top_room`).

### `src/ui/`: settings in OBS

| File | What it does |
|---|---|
| `filter-properties.*` | The filter's settings in OBS (language, download, Text source, stream captions, subtitles). |
| `source-properties.*` | The caption source's settings (captions from, font, colours, outline, shadow, box, layout, motion). |
| `status-text.*` | States in the user's words (from `data/locale/en-US.ini`). |

### `src/obs/`: the plugin itself

| File | What it does |
|---|---|
| `plugin-main.cpp` | Module load/unload, registration, the languages folder. |
| `filter.cpp` | The audio filter: joins OutputGate, InputBuffer, CaptionWorker and the outputs. |
| `output-tap.*` | Whether OBS puts out the sound of the filter's source: an audio capture callback on it (OBS's own muted flag), its volume, and whether it is on air (active in the program or another canvas). |
| `source.cpp` | The caption source: reads its feed each frame, draws, uploads the texture. |

### Data, build and third-party files

| Path | What it is |
|---|---|
| `data/languages.json` | The catalogue that comes with the plugin (a copy of the app's). |
| `data/locale/en-US.ini` | Every string the user sees. |
| `data/profanity/` | The profanity filter's lists (LDNOOBW, CC-BY-4.0) and the entries it leaves out. |
| `data/fonts/` | NowCaption Sans Devanagari, the caption source's font for Hindi: the desktop app's file (Noto Sans Devanagari cut down, OFL-1.1; `OFL.txt` beside it). |
| `cmake/common/sherpa-onnx.cmake` | Downloads sherpa-onnx 2.0.1's prebuilt static libraries, ONNX Runtime included (pinned SHA-256), for each OS. They are linked into the plugin (`SHERPA_ONNX_STATIC=OFF`: the shared ones beside it), and `CMakeLists.txt` keeps their symbols inside the plugin. |
| `third_party/sherpa-onnx/` | sherpa-onnx's C API header and licence. |

## Tests

[TESTING.md](TESTING.md) lists what each test covers and how to run them.

## Where to look

[DEBUGGING.md](DEBUGGING.md) lists, for each problem a user might report, the code to look at and the test that
reproduces it.

## Conventions

- Comments say why, not what; each header starts with what its module is for.
- Names: files `kebab-case`, types `CamelCase`, functions and variables `snake_case`, members end in `_`.
- Text inside the engine is UTF-32 (`nc::u32`); UTF-8 at its edges.
- Strings the user sees are only in `data/locale/en-US.ini`.
- `CMAKE_EXPORT_COMPILE_COMMANDS` is on; `.clangd` points at the `ubuntu-x86_64` preset's build folder.
