# Test results (versions 0.1.0 to 0.1.16)

How the plugin was checked before its releases, and how to run each check again. Persian, new in 0.1.1, has
[its own section](#persian-written-right-to-left-011), as do word fixes, the profanity filter and the font fix of
0.1.2 ([below](#word-fixes-profanity-filter-and-fonts-012)), and Japanese, new in 0.1.3
([below](#japanese-013)), with its spacing and line breaks of 0.1.4 ([below](#japanese-spacing-and-line-breaks-014)).
Later languages have their own sections too: [Turkish](#turkish-018), [Hindi's script](#hindis-script-0110),
[Arabic](#arabic-written-right-to-left-0111), [Indonesian](#indonesian-0112), [Bulgarian](#bulgarian-0113),
[Lithuanian](#lithuanian-0114) and [Vietnamese](#vietnamese-0115). Muted sources, fixed in 0.1.16, are
[before the last section](#muted-sources-0116). What is still untested is under [Not checked yet](#not-checked-yet).

## The engine against the desktop app

The same test clips were captioned by the NowCaption desktop app's Python engine (`tests/tools/reference.py`)
and by the plugin's C++ engine (`nowcaption-cli run`), each set played as one continuous recording with pauses
of digital silence between clips (`tests/tools/run-comparison.sh`), for all 20 languages: English on LibriSpeech
test-other, every language pack on 40 FLEURS test sentences (picked as the app's language checks pick them;
Croatian and Slovak, which those checks have no clips of, by `tests/tools/fleurs_set.py` from FLEURS' own files).
Error rates are against the references, lowercased without punctuation (Chinese: characters). Each pack is the
catalogue's current version, installed from the language-packs release through the plugin's own installer.

| Language | Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay | Same library: identical | Plugin CPU (one core) |
|---|---|---|---|---|---|---|---|---|---|
| English | LibriSpeech test-other, 60 clips | WER | 8.16% | 8.16% | 0.28% | 54 / 60 | PASS | 60 / 60 | 7.5% |
| Chinese | FLEURS, 40 clips | CER | 20.34% | 20.21% | 0.75% | 29 / 40 | PASS | 40 / 40 | 9.3% |
| Croatian | FLEURS, 40 clips | WER | 23.57% | 24.66% | 2.52% | 29 / 40 | PASS | 40 / 40 | 6.6% |
| Czech | FLEURS, 40 clips | WER | 19.45% | 19.45% | 2.88% | 24 / 40 | PASS | 40 / 40 | 6.5% |
| Danish | FLEURS, 40 clips | WER | 26.18% | 26.42% | 1.92% | 29 / 40 | PASS | 40 / 40 | 6.6% |
| Dutch | FLEURS, 40 clips | WER | 15.64% | 15.43% | 0.41% | 37 / 40 | PASS | 40 / 40 | 6.6% |
| Finnish | FLEURS, 40 clips | WER | 12.36% | 12.67% | 1.39% | 31 / 40 | PASS | 40 / 40 | 6.6% |
| French | FLEURS, 40 clips | WER | 19.74% | 19.94% | 0.81% | 35 / 40 | PASS | 40 / 40 | 6.3% |
| German | FLEURS, 40 clips | WER | 17.08% | 16.97% | 1.01% | 31 / 40 | PASS | 40 / 40 | 6.2% |
| Greek | FLEURS, 40 clips | WER | 22.43% | 22.85% | 1.48% | 29 / 40 | PASS | 40 / 40 | 6.6% |
| Hungarian | FLEURS, 40 clips | WER | 20.73% | 20.59% | 1.94% | 30 / 40 | PASS | 40 / 40 | 6.5% |
| Italian | FLEURS, 40 clips | WER | 11.31% | 11.21% | 0.54% | 33 / 40 | PASS | 40 / 40 | 6.4% |
| Polish | FLEURS, 40 clips | WER | 27.02% | 27.14% | 1.15% | 34 / 40 | PASS | 40 / 40 | 6.3% |
| Portuguese | FLEURS, 40 clips | WER | 10.07% | 10.26% | 0.68% | 35 / 40 | PASS | 40 / 40 | 6.2% |
| Romanian | FLEURS, 40 clips | WER | 17.04% | 17.68% | 2.63% | 27 / 40 | PASS | 40 / 40 | 6.4% |
| Russian | FLEURS, 40 clips | WER | 19.11% | 18.16% | 2.76% | 30 / 40 | PASS | 40 / 40 | 6.2% |
| Slovak | FLEURS, 40 clips | WER | 17.17% | 18.18% | 2.58% | 27 / 40 | PASS | 40 / 40 | 6.1% |
| Spanish | FLEURS, 40 clips | WER | 8.04% | 7.94% | 0.29% | 35 / 40 | PASS | 40 / 40 | 6.3% |
| Swedish | FLEURS, 40 clips | WER | 21.38% | 21.17% | 0.87% | 33 / 40 | PASS | 40 / 40 | 6.1% |
| Ukrainian | FLEURS, 40 clips | WER | 22.98% | 22.48% | 1.77% | 32 / 40 | PASS | 40 / 40 | 6.1% |

Also, two voices at once (the overlap fix), English, 42 mixes with no references: 30 of 42 identical, words 0.87%
apart, the replay PASS, the same library 42 / 42 identical (10 of 10 overlap fixes).

**Replay** (`tests/tools/replay_record.py`, `nowcaption-cli replay`): the app's Captioner was recorded call by call
on the real models (every stream made, every block of audio by length and fingerprint, every decode, result,
reset and punctuation call), then the plugin's Captioner was given the same audio and a recogniser that answers
from the recording. In every language it made the same 29,863 to 57,424 calls in the same order and showed every
caption update and every line identically, character for character (this is what found a start-up order bug
that emptied the Chinese mark sets).

**Where the differences come from (Plugin vs app):** k2-fsa's prebuilt sherpa-onnx library (which the plugin
ships) and the one inside sherpa-onnx's Python package are separate builds, and their audio features differ in the
last bits, which moves a word now and then: at most about a point either way (Croatian 1.1 worse, Slovak 1.0 worse, Russian 0.95 better), the plugin better in 9 languages,
worse in 9, the same in 2. **Same library:** run on the Python package's own library
(`LD_LIBRARY_PATH=…/sherpa_onnx/lib nowcaption-cli run …`), the plugin's output is identical to the app's in every
clip of all 20 languages, with every update and line the same.

CPU: 6 to 7% of one core for a language pack, 7.5% for English (with its punctuation model) and 9.3% for Chinese
(beam search), on one thread, the same as the app (CPU seconds over seconds of audio).

## Unit tests

`ctest`: 11 test programs, one per module (`tests/unit/`), all passing; the archive tests refuse path traversal,
absolute paths, other folders, subfolders, symbolic and hard links, devices, hidden names, files the manifest
does not list, duplicates, wrong SHA-256s and sizes, a missing manifest or file, another pack's archive, archives
larger than the catalogue says and cut-off archives, and never write outside the models folder.

`tests/tools/test-download.sh` (no network: its own network namespace and a local server): a real Spanish pack
(118 MB) installs; a redirect to plain http, a cut-off download, a damaged one and a missing one are refused
with the reason, leaving nothing behind. Live: the catalogue fetched from GitHub (19 languages) and English
(126 MB) downloaded from Hugging Face and checked.

## In OBS Studio 33.0.3 on Linux

`tests/obs-headless/run.sh`: a fresh OBS profile in a temporary folder, its own X server with software OpenGL, a
private D-Bus, no network and no sound server. A Media Source plays recorded speech (LibriSpeech, CC-BY-4.0) with
monitoring off; the NowCaption filter on it writes into a Text (FreeType 2) source; a NowCaption Captions source
shows the same captions with an outline and shadow; OBS records with x264.

| Run | Plugin loaded | Text source | Subtitle file beside the recording | Recording |
|---|---|---|---|---|
| English, 66 s of speech | yes | captions | 10 cues, 6.4% WER against the references (156 words) | 77 s H.264/AAC |
| Chinese (zh-v3 pack), 59 s | yes | captions (its font has no Chinese: boxes) | 5 cues, 19.6% CER (143 characters) | yes |

![English, a frame of the recording](images/obs-headless-english.png)
![Chinese, a frame of the recording: the caption source falls back to a font with Chinese; the Text source's font has none](images/obs-headless-chinese.png)

The caption source's styles, drawn by `tests/unit/test-render.cpp`:

![Default style](images/style-default.png)
![Yellow, outline and shadow, no box](images/style-outline-shadow.png)

A frame takes 0.1 ms to draw once its words are drawn (each word is drawn once, with its outline and blurred
shadow, then reused).

## In OBS Studio 33.0.3 on Windows 11

The package users get from CI (`nowcaption-obs-0.1.0-windows-x64`, commit f2c4337), unzipped into
`C:\ProgramData\obs-studio\plugins\`, in the official OBS Studio 33.0.3 for Windows x64 (its zip, SHA-256 checked
against the release), in a Windows 11 test VM: Microsoft's Basic Render Driver (D3D11 on WARP, no graphics card), no
sound device, its firewall closed to everything but the host. OBS was started on the desktop as the normal,
unelevated user and driven through obs-websocket over an SSH tunnel (`tests/obs-windows/`). The VM needed
Microsoft's Visual C++ runtime first, as OBS itself does (OBS's installer brings it; its zip does not).

- **The plugin loads**: `[nowcaption] NowCaption for OBS 0.1.0 loaded (sherpa-onnx 2.0.1)`, the filter and the
  caption source are there, and nothing about it in the log is an error (only OBS's note that there is no en-GB
  translation, so it uses en-US's text).
- **English, recorded**: the Media Source's speech captioned into a Text (GDI+) source and the NowCaption Captions
  source; the recording (89.6 s, H.264/AAC) got `….en.srt`, 10 cues, 6.4% WER against the references (156
  words), as on Linux.
- **Folders that aren't plain ASCII**: OBS's whole configuration under `C:\test\Tëst 日本\AppData\obs-studio`, so
  the speech models were opened from that path: every language loaded (sherpa-onnx gets the folder's short 8.3
  name). A portable OBS in `C:\test\Tëst 日本\obs` with recordings in `…\Tëst 日本\rec`: captions, and the
  `.srt` saved there under its right name.
- **Portable OBS** (`--portable`) looks for plugins only in its own folders: the package's files go in
  `obs-plugins\64bit` and `data\obs-plugins\nowcaption-obs` (the README says so). Installed OBS reads
  `%ProgramData%\obs-studio\plugins\nowcaption-obs\bin\64bit` (OBS 33 calls this layout "legacy" but loads it).
- **All 20 languages, one after another, in one running OBS** (`tests/obs-windows/tour.py`): the filter's
  language switched, three FLEURS sentences played, the captions shown. Every language loaded its model and
  showed captions in its own script (Latin with its accents, Greek, Cyrillic, Chinese), nothing failed in the log:

![All 20 languages in OBS on Windows](images/windows-languages.jpg)

![OBS on Windows with the caption source](images/windows-obs-window.png)

**Found and fixed:** Chinese characters came from different fonts within one caption (Windows chose a Japanese
or Traditional Chinese font for some characters and another for the next, as the screenshot shows), because the
chosen font (Segoe UI) has no Chinese. The caption source now names the system's Simplified Chinese fonts after
the chosen one (Microsoft YaHei on Windows, PingFang SC on macOS, Noto Sans CJK SC on Linux;
`platform::chinese_font_families`), tested in `test-render`, and seen in OBS on Windows with the next build
(below: Chinese downloaded in OBS and captioned in one font).

For the language tour, the language packs were put in the VM from this PC: they were installed from the
language-packs release files through the plugin's own installer code (SHA-256 of each archive against the
catalogue, of each file against its manifest), then copied in. Downloading inside Windows was tested next.

### Downloading languages inside Windows

The CI package of commit a30f456 in OBS 33.0.3, in the test VM restored to its clean snapshot: OBS's settings
had the test profile and scene but no NowCaption languages at all. Everything was done through the plugin's own
settings (the Speech source's Filters, the NowCaption filter), with clicks on the VM's screen.

- **No network** (the VM's firewall blocks everything going out): **Download English** showed *Could not
  download English: it could not connect. Check your internet connection.* within 3 seconds, and **Check for new
  languages** added *Could not download the list of languages: it could not connect…* under it. OBS stayed
  responsive (the Media Source kept playing); nothing hung or crashed.
- **One rule for OBS only**, `New-NetFirewallRule -Direction Outbound -Program C:\test\obs\bin\64bit\obs64.exe
  -Action Allow -Profile Any`, and nothing else opened. The first try with that rule failed with *the secure
  connection failed*: Windows looks up whether a certificate was revoked, and fetches root certificates it does
  not have yet, through its own certificate service, which the firewall still blocked (the CAPI2 log said *the
  revocation server was offline*). Two changes followed: the plugin now lets an unanswered revocation lookup
  through (curl's `REVOKE_BEST_EFFORT`, the soft-fail browsers use; a revoked certificate is still refused, and
  every file is SHA-256 checked), and Check for new languages shows its result in the filter, not only in the
  log. The VM also lacked ISRG Root X1, the root of GitHub's release-asset host, which Windows downloads on
  demand through that same service: that one certificate (SHA-256
  `96BCEC06264976F37460779ACF28C5A7CFE8A3C0AAE11A8FFCEE05C0BDDF08C6`, from this PC's trust store) was put in the
  VM's root store instead of opening the firewall further.
- Then, with the new build: **English** (126 MB from Hugging Face), **Check for new languages** (the catalogue
  from GitHub), **French** (118 MB) and **Chinese** (166 MB, both from GitHub's releases), one after another. Each
  showed its progress in the filter (*French (Français): downloading, 32% (39 MB of 118 MB)* → *checking and
  installing, 10%* → *Loading the speech model...* → *Ready: captions are on.*). OBS's log:

  ```
  [nowcaption] en: installed
  [nowcaption] 'NowCaption': captioning in English
  [nowcaption] catalogue: installed
  [nowcaption] fr: installed
  [nowcaption] 'NowCaption': captioning in French (Français)
  [nowcaption] zh: installed
  [nowcaption] 'NowCaption': captioning in Chinese (普通话)
  ```

  Afterwards every installed file was hashed again inside Windows: all 5 of French's and 6 of Chinese's match
  their `manifest.json`, all 8 of English's match `src/packs/models.cpp`.
- **Captions with the downloaded languages**, recorded: Chinese speech (four FLEURS sentences) 6 cues, 18.2% CER
  against the references (143 characters), and the caption source drew every character in the same Simplified Chinese
  font (the plugin asks for Microsoft YaHei first); French (three FLEURS sentences) 4 cues, 18.5% WER (65 words). Both `.srt` files were saved beside the
  recordings. OBS then closed normally, with no crash report.

![Chinese, downloaded inside OBS on Windows and captioned](images/windows-chinese-downloaded.png)

## Another plugin with its own ONNX Runtime

OBS runs every plugin in one process. LocalVocal 0.6.2 (another captioning plugin; its official Windows zip,
SHA-256 `463f6c47…122871b`) puts its own `onnxruntime.dll` (ONNX Runtime 1.20) in OBS's own
`obs-plugins\64bit` folder, which OBS loads before `%ProgramData%`'s plugins. Windows hands any later request for
a DLL of that name the one already loaded.

**Before** (the package of commit f2c4337, with sherpa-onnx's DLLs beside the plugin), in the Windows VM: OBS
crashed as soon as the NowCaption filter loaded its model:

```
Unhandled exception: c0000005
Fault address: 7FF98C464B61 (c:\programdata\obs-studio\plugins\nowcaption-obs\bin\64bit\sherpa-onnx-c-api.dll)
sherpa-onnx-c-api.dll!0x7ff98c464b61
nowcaption-obs.dll!nc::load_recognizer+0x199
nowcaption-obs.dll!Languages::load+0x1b3
nowcaption-obs.dll!CaptionWorker::load+0x1ec
```

**The fix:** sherpa-onnx 2.0.1's static builds (ONNX Runtime 1.28 inside; pinned SHA-256 for Linux, macOS
universal and Windows) are linked into the plugin. It imports no ONNX Runtime or sherpa-onnx library on any
system, and exports only OBS's `obs_module_*` functions: on Linux the archives' symbols are kept inside
(`--exclude-libs,ALL`), on macOS only `_obs_module_*` is exported (so dyld cannot merge two ONNX Runtimes' weak
C++ definitions), and a Windows DLL exports only what it marks.

**After** (the package of commit 591e940), the same VM and the same LocalVocal: both loaded, LocalVocal's own
filter transcribed the same speech (49 lines in OBS's log), and NowCaption captioned it as it does alone (10
cues, 6.4% WER against the references, 156 words). The only ONNX Runtime in OBS was LocalVocal's:

```
C:\test\obs\obs-plugins\64bit\obs-localvocal.dll  0.6.2
C:\test\obs\obs-plugins\64bit\onnxruntime.dll  1.20.20241119.10.5c1b7cc
C:\ProgramData\obs-studio\plugins\nowcaption-obs\bin\64bit\nowcaption-obs.dll  0.1.0
```

![OBS on Windows with LocalVocal and NowCaption: NowCaption's captions](images/windows-with-localvocal.png)

**On Linux**, `tests/obs-clash/run-linux.sh` does the same in the sealed headless OBS: LocalVocal's official
Linux build (its generic `.deb`, SHA-256 `6b487d64…be58cf`; on other distributions two Ubuntu 22.04 libraries it
needs are added from Ubuntu's signed archive) loaded before every other plugin (`OBS_PLUGINS_PATH`), its filter
on the speech with the Whisper model it ships, on the CPU only (its graphics-card backends left out):

```
PASS  LocalVocal loaded (log line 65)
PASS  NowCaption loaded (log line 67)
PASS  LocalVocal transcribed the same speech at the same time (52 lines in the log)
PASS  LocalVocal loaded first
PASS  nowcaption-obs.so exports no ONNX Runtime or sherpa-onnx symbol
PASS  OBS has LocalVocal's ONNX Runtime mapped
PASS  and no other ONNX Runtime or sherpa-onnx file
```

and NowCaption's `.srt`: 10 cues, 6.4% WER, as without LocalVocal. (The shared build happened to be safe beside
this particular plugin on Linux, because the two libraries' sonames differ, `libonnxruntime.so` and
`libonnxruntime.so.1`; with the engine linked in, the question no longer arises.) CI repeats the Windows check
after every build (next section).

## In the official OBS on macOS, Windows and Ubuntu (CI, after every build)

`.github/workflows/obs-smoke.yaml` takes the packages each CI run builds and installs them the way users do, into
the official OBS Studio 33.0.3 (its release files, SHA-256 checked): the `.pkg` with `installer -target
CurrentUserHomeDirectory` on macOS, the zip into `C:\ProgramData\obs-studio\plugins` on Windows (once more with
LocalVocal 0.6.2's official zip unzipped into OBS's folder first), and the user-folder package into
`~/.config/obs-studio/plugins` on Ubuntu 26.04 (OBS's own `.deb` for 26.04). `tests/obs-smoke/smoke.py` then
fetches English as the plugin does (each file SHA-256 checked against `src/packs/models.cpp`), has OBS record
`tests/data/speech-en.flac` (46 s, two LibriSpeech utterances, CC-BY-4.0) with the NowCaption filter on it,
drives it over obs-websocket on 127.0.0.1, and checks the log, the Text source, the `.srt` and the recording.
The log, the `.srt`, the recording, a screenshot of the program and one of the screen are kept as artifacts.

Run 49465066933 (commit 0dee05f):

| Runner | Plugin loaded | Captions | .srt | WER (100 words) | All checks |
|---|---|---|---|---|---|
| macOS 15, Apple Silicon (macos-15) | PASS | PASS | PASS | 7.0% | PASS |
| macOS 15, Intel (macos-15-intel) | PASS | PASS | PASS | 7.0% | PASS |
| Windows Server 2022 (windows-2022) | PASS | PASS | PASS | 7.0% | PASS |
| Windows Server 2022, beside LocalVocal 0.6.2 | PASS | PASS | PASS | 7.0% | PASS |
| Ubuntu 26.04 (OBS's own `.deb`) | PASS | PASS | PASS | 7.0% | PASS |

Every log has `[nowcaption] NowCaption for OBS 0.1.0 loaded (sherpa-onnx 2.0.1)` and `captioning in English`,
and OBS closed normally everywhere. Beside LocalVocal, LocalVocal also transcribed the speech (29 lines) and OBS
held one ONNX Runtime, LocalVocal's: `C:\obs\obs-plugins\64bit\onnxruntime.dll`.

**Found and fixed by its first run:** Ubuntu 26.04's OBS would not load the plugin: *cannot enable executable stack
as shared object requires*. An assembly file in ONNX Runtime's static archive has no stack note, so Ubuntu 24.04's
linker marked the plugin as needing an executable stack, and newer glibc no longer grants one to a library loaded
later. The plugin is now linked with `-z noexecstack` (its `GNU_STACK` is `RW`). The sealed tests on this PC had
not shown it, because this PC's linker already left the stack non-executable.

macOS notes: the CI's downloads carry no quarantine flag, so Gatekeeper was not involved (a browser download
would be, and the README says what to do). OBS needed no permission for a Media Source; macOS only asked about
OBS's own virtual camera extension, which does not stop OBS. `screencapture` worked on the runners.

![OBS on macOS (CI runner), recording with captions](images/macos-ci-program.png)
![The macOS runner's screen: OBS 33.0.3 with the captions, and macOS asking about OBS's virtual camera](images/macos-ci-obs.png)

## Persian, written right to left (0.1.1)

The Persian pack (`nowcaption-fa-v1`) through the same comparison with the desktop app's engine as the other languages
(`tests/tools/run-comparison.sh`), on the pack's own held-out YouTube test clips (`tests/tools/jsonl_set.py`) and on 40
FLEURS test sentences (`tests/tools/fleurs_set.py`, from FLEURS' unpacked test files). The pack says it writes
punctuation, so both show its words as written and put a late ، ؛ or ؟ back at the end of its line (as , ; ? are);
the app's engine is the version that does so.

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay | Same library: identical |
|---|---|---|---|---|---|---|---|
| YouTube, 396 clips (70 min) | WER | 9.65% | 9.60% | 0.27% | 375 / 396 | PASS | 396 / 396 |
| FLEURS, 40 clips | WER | 23.45% | 23.65% | 0.50% | 35 / 40 | PASS | 40 / 40 |

The replay made the app's 327,934 (YouTube) and 47,284 (FLEURS) calls in the same order and showed every caption
update and line identically; on the Python package's own library every clip, update and line was identical. CPU:
6.9% of one core on the FLEURS clips, one thread, as for the other packs (Spanish's on the same audio, run straight
after it: 6.8%).

**The caption source** places a passage with more right-to-left letters than left-to-right ones from the right
(`style/bidi`), as the desktop app and NowCaption Web do; `test-style` checks which words go where, `test-render` the
pixels (a row's first word at its right end). English and every other language are drawn as before: 3,402 frames
(11 passages: English; Spanish, Czech, Polish, Hungarian, Romanian and Croatian letters; Russian; Greek; Chinese;
English with Persian and Hebrew words; in 6 styles, the words coming one by one, fading in, rows gliding up) are
identical, pixel for pixel, to 0.1.0's.

![Persian in the caption source: Latin words and a number in it, the last words still fading in](images/style-persian.png)

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with the pack): 64 s of Persian speech (five of the
YouTube test clips): the filter captioned in Persian (فارسی), the `.fa.srt` beside the recording has 8 cues, 19.1%
WER against the references (115 words). The NowCaption Captions source shows each row from the right.

**OBS's Text (FreeType 2) source** draws each character as it is, left to right, and joins nothing (OBS's own
text source; a known issue): with the text as written, it showed each Persian letter on its own and each word back
to front. Now it gets the letters already joined, in the forms Unicode's Arabic presentation forms give them (the
same as arabic-reshaper gives, `test-outputs`), and each row in the order it is seen, its words placed as the
caption source places them (`outputs/rtl-rows`). In OBS (`TEXT_FONT="DejaVu Sans"`, and again with `"Noto Naskh
Arabic"`), it reads from the right like the caption source; its rows stay against the left edge, as the source has
no alignment of its own.

![Persian in OBS on Linux: the Text (FreeType 2) source above, the NowCaption Captions source below](images/obs-headless-persian.png)

**OBS's Text (GDI+) source on Windows**: the filter's rows drawn in the Windows 11 test VM by GDI+ as OBS's
source draws them (its string format, Arial, with and without an outline). GDI+ joins the letters and reads a row
of Persian words from the right, against the left edge unless the source is set to align right; but a mark at a
row's start or end went to the wrong side ("۱۴۰۳،" with its comma on the right), and a row with Latin words in it
came out in the wrong order. Each row now starts and ends with a right-to-left mark (U+200F), which puts the marks
where they belong and is drawn as nothing; a mark at the start alone changed nothing. Only a right-to-left
embedding (U+202B) would also order Latin words, but GDI+ draws it as a thin box in Arial and Tahoma (not in
Segoe UI); the Persian pack writes no Latin words. (OBS itself was not run on Windows for this version.)

**Subtitle files** get the words in reading order, as written, with nothing added (`test-outputs`), as does any
other kind of source. **Stream captions** are not sent in Persian; the filter shows its note, as for Chinese, Greek,
Russian and Ukrainian: only the languages written in Latin letters are sent, by name (`test-outputs`).

## Word fixes, profanity filter and fonts (0.1.2)

**Word fixes** are the desktop app's (`engine/word-fixes`: its `WordFixes`, ported line by line), applied where the
app's Captioner applies them; `test-words` has the app's word fixes tests. With word fixes on both, the replay
checks the port call for call (`tests/tools/run-comparison.sh` with `WORDS`, fixes in the app's `words.json`
form), against the desktop app's engine (1.2.16):

| Clips | Word fixes | Replay | Same library: identical | Plugin vs app |
|---|---|---|---|---|
| The demo video's narration, 115 s | 5 entries: macOS, OBS Studio, OBS, and the product's name as it was heard twice | PASS: 7,876 calls, 368 updates, 20 lines | 1 / 1 | identical, every update |
| LibriSpeech test-other, 60 clips | 9 entries on common words: phrases, spellings, one that contains the words it replaces | PASS: 71,798 calls, 3,284 updates, 171 lines | 60 / 60 | 0.04% WER apart, 57 / 60 identical |
| The same 60 clips, no word fixes | none | PASS: 71,797 calls | 60 / 60 | 0.04%, 57 / 60 |

With those fixes, the plugin's captions of the demo narration write "macOS" and "OBS Studio" where they had
"Mac OS" and "Obstudio", "OBS" where they had "obs", and the product's name as one word in all four places.

**The profanity filter** (`outputs/profanity`, `test-outputs`: each mode, accents, phrases, the marks around a
word, Chinese runs, entries left out). Its lists are LDNOOBW's (CC-BY-4.0), unchanged, for 15 of the 21
languages: Czech, Danish, Dutch, English, Finnish, French, German, Hungarian, Italian, Persian, Polish,
Portuguese, Russian, Spanish and Swedish. Croatian, Greek, Romanian, Slovak and Ukrainian have none (LDNOOBW has
no list for them), and nor does Chinese: matched inside running text, as Chinese has to be, the one- and
two-character entries of LDNOOBW's Chinese list hide everyday words (奶 in 牛奶, milk; 性 in 性能, performance;
娘的 in 姑娘的, the girl's). The lists were made to keep words out of search suggestions, so they also hold
everyday words of speech (Italian fish, Portuguese to eat, Dutch turn, Finnish egg, Persian person as in nobody):
`data/profanity/left-out.txt` names the 60 the filter leaves alone.

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with `WORD_FIXES` and `PROFANITY=mask`, the demo
narration, English): the `.srt` beside the recording reads "It works on Windows, macOS and Linux with OBS Studio",
and a test fix that writes a listed swear word for "minute" shows it masked in the Text source's rows and the
subtitle file ("about a s***"): the filter comes after word fixes, in every output.

**Fonts**: the caption source filled text with the odd-even rule, so a variable font (Fredoka, Nunito, Inter,
Baloo 2) showed holes wherever the parts of a letter overlap. It is filled with the winding rule now
(`style/render`, `text_path`; `test-render` checks overlapping outlines are filled). Against 0.1.1's renderer,
5,400 frames (8 styles, 13 passages, words fading in, rows gliding): the ones that changed have a variable font
(Adwaita Sans, which is Inter) or Persian, Arabic or Hebrew letters (thin seams where letters join are gone),
and two more: 13 pixels where an underline crosses a letter, and 2 in bold; every other frame is as before.

![Adwaita Sans (a variable font) in the caption source: 0.1.1 above, with holes; 0.1.2 below](images/variable-font-before-after.png)

## Japanese (0.1.3)

The Japanese pack (`nowcaption-ja-v1`, from catalogue format 4, `languages-4.json`) through the same comparison with
the desktop app's engine (1.2.17) as the other languages (`tests/tools/run-comparison.sh`), on the pack's own held-out
YouTube test clips (`tests/tools/jsonl_set.py`) and on 40 FLEURS test sentences (`tests/tools/fleurs_set.py`). Japanese
is scored by characters as the pack's own results are (`tests/tools/japanese_text.py`: NFKC, digits as kanji numerals,
only kanji, kana and Latin letters counted; the same as the pack's form on all 840 references tried). The clips are
played as one recording, so the rates differ a little from the pack's own (YouTube 6.55%, FLEURS 16.94%).

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay | Same library: identical |
|---|---|---|---|---|---|---|---|
| YouTube, 400 clips (64 min) | CER | 6.62% | 6.67% | 0.80% | 332 / 400 | PASS | 400 / 400 |
| FLEURS, 40 clips | CER | 15.67% | 15.81% | 1.62% | 25 / 40 | PASS | 40 / 40 |

The replay made the app's 300,308 (YouTube) and 41,489 (FLEURS) calls in the same order and showed every caption
update and line identically; on the Python package's own library every clip, update and line was identical (the
same one overlap fix on YouTube). CPU: 8 to 9% of one core, one thread, as for Chinese (the PC was busy with other work).

**Japanese text** is handled as Chinese is, by its characters (`engine/words`: kanji and kana, the prolonged-sound
mark ー, and 々 and 〆, which run on too): one word each inside the engine, the marks 、 。 ？ ！ kept with the
character before them, no spaces in what people read, and a Latin word with a space either side, as in Chinese
(`test-text`, `test-style`, `test-words`: word fixes inside running text and the Captioner with a pack that writes
its own marks). A Text source's rows break anywhere. Japanese has no profanity list; the filter finds a list's
entries inside running Japanese as it does Chinese (`test-outputs`). **Stream captions** are not sent in Japanese,
as for every language not written in Latin letters.

**Fonts.** The caption source filled each character its font lacks from a Simplified Chinese font, so kanji that
Japanese and Chinese draw differently (今, 直, 角, 骨, 化) came out in their Chinese shapes. It now follows the
language of the captions it shows (the feed's language): for Japanese, the system's Japanese fonts come first (Linux:
Noto Sans CJK JP, Source Han Sans JP, Noto Sans JP, IPAGothic, TakaoGothic, VL Gothic; Windows: Yu Gothic UI, Yu
Gothic, Meiryo, MS Gothic; macOS: Hiragino Sans, Hiragino Kaku Gothic ProN), then the Simplified Chinese ones; every
other language keeps the same list as before. `test-render` checks the kanji's outlines are the Japanese font's and
not the Chinese one's.

![Japanese in the caption source: the Simplified Chinese fallback font of 0.1.2 above, the Japanese one below](images/style-japanese-before-after.png)

**Downloading:** `tests/tools/test-download.sh` with the real Japanese pack (121 MB) and `languages-4.json`: it
installs, and a redirect to plain http, a cut-off, a damaged and a missing download are refused with the reason,
leaving nothing behind.

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with the pack, `TEXT_FONT="Noto Sans CJK JP"`): 93 s
of Japanese speech (three FLEURS sentences and two of the YouTube test clips): the filter captioned in Japanese
(日本語), the `.ja.srt` beside the recording has 9 cues, 11.1% CER against the references (423 characters). The
NowCaption Captions source and the Text (FreeType 2) source both show the captions.

![Japanese in OBS on Linux: the Text (FreeType 2) source above, the NowCaption Captions source below](images/obs-headless-japanese.png)

## Japanese spacing and line breaks (0.1.4)

Japanese is written with no space between its characters and Latin letters or digits ("10月1日", "Tシャツ", "OKです",
"YouTubeの動画"), where Chinese keeps one ("看 YouTube 视频"); two Latin words keep theirs. As the desktop app does
it (`words.py`, `tight`), the plugin's lines, subtitle files, caption source and Text source rows now do the same for
Japanese (`test-text`, `test-words`, `test-style`, `test-outputs`), and a row never starts with a small kana or ー
(`test-style`, `test-outputs`): it breaks before the character in front of it, as the app's rows and NowCaption
Web's strict line breaking do.

Against the app's engine with the same change, on the same clips as for 0.1.3 (the replay takes the setting from the
app's recording):

| Clips | Measure | Desktop app | Plugin | Replay | Same library: identical |
|---|---|---|---|---|---|
| YouTube, 400 clips (64 min) | CER | 6.62% | 6.67% | PASS: 300,308 calls, 18,412 updates, 552 lines | 400 / 400 |
| FLEURS, 40 clips | CER | 15.67% | 15.81% | PASS: 41,489 calls, 1,794 updates, 48 lines | 40 / 40 |

The error rates are as in 0.1.3 (spaces count for nothing); 138 of the lines made final run a Latin word or a number
on with Japanese characters, and none has a space there. Every other language's rows are laid out as before: the
rows of the caption source and of a Text source now share one function (`style/layout` `break_rows`), which breaks
exactly where the two did unless a row would start with a small kana or ー.

## Turkish (0.1.8)

The Turkish pack (`nowcaption-tr-v1`, in every catalogue format) through the same comparison with the desktop app's
engine (1.2.28) as the other languages, on the pack's own 400 held-out YouTube test clips (`tests/tools/jsonl_set.py`),
played as one recording, so the rates differ a little from the pack's own (YouTube 6.04%).

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay |
|---|---|---|---|---|---|---|
| YouTube, 400 clips (66 min) | WER | 6.1% | 6.2% | 0.55% | 352 / 400 | PASS |

The replay made the app's 311,775 calls in the same order and showed all 17,792 caption updates and 655 lines
identically. Turkish pairs İ with i and I with ı; the pack writes its own capitals, so the Captioner keeps its words as
written and nothing is recased. **Stream captions** carry Turkish: it is written in Latin letters (`test-outputs`).
Installed from a local copy of the language-packs release with `nowcaption-cli install tr`. Turkish has no profanity
list yet.

## Hindi's script (0.1.10)

Hindi is written in Devanagari. As the desktop app does from 1.2.27:

**Text rules.** The danda (।) and the double danda (॥) end a sentence as a full stop does: a late danda goes back to
the end of its line, and word fixes and the profanity filter take it for punctuation around a word (`test-captioner`,
`test-words`: the app's tests, ported). The engine counts Devanagari's letters, digits and signs as Python does (its
vowel signs and virama are marks, not letters), checked for every character of the three Devanagari blocks
(`test-text`).

**Against the desktop app** (1.2.30, the same comparison as the other languages), on the Hindi pack's own 400 held-out
YouTube test clips (`nowcaption-hi-v1`, `tests/tools/jsonl_set.py`), played as one recording, so the rates differ a
little from the pack's own (YouTube 7.18%, scored with punctuation):

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay |
|---|---|---|---|---|---|---|
| YouTube, 400 clips (56 min) | WER | 4.51% | 4.50% | 0.29% | 375 / 400 | PASS |

The replay made the app's 213,419 calls in the same order and showed all 10,764 caption updates and 529 lines
identically. Hindi has no profanity list yet.

**The caption source** brings NowCaption Sans Devanagari, the desktop app's own font (Noto Sans Devanagari cut down to
Devanagari, 325 kB, OFL-1.1), adds it to OBS's fonts when the plugin loads, and puts it first for Hindi unless the
chosen font has Devanagari itself. `test-render` lays a Hindi sentence out with Qt (कृपया क्षमा कीजिए, श्री शर्मा जी आज
विद्यालय नहीं आएँगे।): every glyph is found, the Devanagari ones in NowCaption's font, क्ष is one glyph, श्री two, ि is
drawn to the left of the letter it follows, and no vowel sign above or below is cut off by the row. Run again with
fontconfig showing only DejaVu Sans (no Devanagari font, as on Debian 12 and 13 and openSUSE Tumbleweed), it passes
the same way; without NowCaption's font there, the same sentence was all boxes, one for each of its characters, with
no letters joined.

![Hindi in the caption source, in NowCaption's Devanagari font](images/style-hindi.png)

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh`): the plugin loads and adds the font (no warning in
OBS's log), and captions English (7 cues, 7.0% WER on `tests/data/speech-en.flac`). With the Hindi pack, 43 s of Hindi speech (four of
the YouTube test clips): the filter captioned in Hindi (हिन्दी), the `.hi.srt` beside the recording has 7 cues, 6.7% WER
against the references (164 words), and its settings show that the Text (FreeType 2) source cannot show Hindi, and that
stream captions are not sent in it. In the program output the NowCaption Captions source draws Hindi in NowCaption's
font; the Text (FreeType 2) source beside it shows only boxes:

![Hindi in OBS: the NowCaption Captions source below, a Text (FreeType 2) source above](images/obs-hindi.png)

**OBS's Text (FreeType 2) source** cannot draw Hindi: it looks up each character's glyph on its own
(`FT_Get_Char_Index`) and shapes nothing, so vowel signs and joined letters would come out apart or in the wrong place,
and Unicode has no ready-joined forms of Devanagari to give it, as it has for Persian. **Text (GDI+)** lays text out
with Windows' own text engine; Hindi there has not been tried. **Stream captions** are not sent in Hindi
(`test-outputs`).

**Catalogue format 5** (`languages-5.json`): `tests/tools/test-download.sh` installed the real Hungarian pack (118 MB)
from the format 5 list, and refused a redirect to plain http, a cut-off, a damaged and a missing download.

## Arabic, written right to left (0.1.11)

Arabic is written right to left in the Arabic script, as Persian is, so it goes the same way with no code of its own:
the caption source places a passage with more Arabic letters than Latin ones from the right (`style/bidi`), a Text
(FreeType 2) source gets the letters joined and each row in the order it is seen, and a Text (GDI+) source gets each
row between right-to-left marks (`outputs/rtl-rows`). Its marks ، ؛ ؟ are Persian's, which the engine already takes
as it takes , ; ?. The Arabic pack (`nowcaption-ar-v1`) writes the digits 0-9 and ، ؛ ؟ . ! : (its manifest), and
its tokens let it write a Latin word (YouTube) and a percent sign too.

**Against the desktop app** (1.2.31, whose engine is 1.2.30's; the same comparison as the other languages), on the
Arabic pack's own 400 held-out YouTube test clips (`tests/tools/jsonl_set.py`), played as one recording. Words are
compared lowercased without punctuation, as for every language here, so the rates differ from the pack's own (YouTube
7.65%, scored without short-vowel marks and with alef with hamza, madda or wasla counted as plain alef). Scored that
way, the app and the plugin both have 8.12% on these clips, and the app's own recognition worker, fed them as one
stream with 2 s of silence between clips, 7.98%.

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay |
|---|---|---|---|---|---|---|
| YouTube, 400 clips (65 min) | WER | 9.43% | 9.45% | 1.18% | 360 / 400 | PASS |

The replay made the app's 250,050 calls in the same order and showed all 11,488 caption updates and 589 lines
identically. On the Python package's own library (the sherpa-onnx 2.0.1 inside the app's Flatpak, for both:
`LD_LIBRARY_PATH=…/sherpa_onnx/lib nowcaption-cli run …`) every clip, update and line was identical, so the 1.18%
comes from k2-fsa's prebuilt library, which the plugin ships, as for the other languages (above).

**Joined letters.** `test-outputs` checks Arabic words against arabic-reshaper 3.0 with only its lam-alef ligatures:
teh marbuta (مدرسة), alef maksura (على, إلى), the hamzas (أنا, مسؤول, شيء), lam with alef, hamza and madda as one
(السلام, لأن, الآن) and veh (ڤيديو); الله stays four letters, as no word is made one ligature. A letter that joins
nothing, such as hamza, is written as it is, where arabic-reshaper gives its isolated form, which is drawn the same.

**A percent sign** after European digits stays on their right ("50%"), as Qt draws it in the caption source
(`test-render`); the rows for a Text (FreeType 2) source turned it round ("%50"), for Persian and Hebrew too. They
now keep it beside the digits, as Unicode's bidi rule W5 says (`test-outputs`).

**The caption source** has no font of NowCaption's own for Arabic, as for Persian: it takes the system's.
`test-render` lays out an Arabic passage with a Latin word, 1,500, 50% and ، . ؟ in it: every glyph is found, ب ك م
alone and joined in بكم share no glyph, لا is one glyph, and each word's first letter is at its right. Run again with
fontconfig showing only DejaVu Sans, it passes the same way: DejaVu Sans has Arabic. Seen in the image: the letters
join, each row reads from the right, 1,500 and 50% read left to right, and . and ؟ end their words on the left. A
mark right after a Latin word (NowCaption،) stays on that word's right, so read from the right it comes before the
word; not changed yet. A passage with as many Latin letters as Arabic ones, or more, is laid out left to right.

![Arabic in the caption source, right-aligned](images/style-arabic.png)

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with the pack): 55 s of Arabic speech (four of the
YouTube test clips): the filter captioned in Arabic (العربية), the `.ar.srt` beside the recording has 10 cues, 10.0%
WER against the references (70 words), and its settings show no note under the Text source and say that stream
captions are not sent in Arabic. Both sources read from the right with their letters joined: the NowCaption Captions
source, and the Text (FreeType 2) source with `TEXT_FONT="DejaVu Sans"` and again with `"Noto Naskh Arabic"` (its
rows against the left edge, as the source has no alignment of its own), a question mark or full stop at a row's
left end in both:

![Arabic in OBS: a Text (FreeType 2) source in Noto Naskh Arabic above, the NowCaption Captions source below](images/obs-arabic.png)

**Text (GDI+)**: a row with a Latin word in it came out in the wrong order there for Persian (above), and the Arabic
pack can write Latin words; the README says to use the NowCaption Captions source for Arabic. **Stream captions** are
not sent in Arabic (`test-outputs`). **Catalogue**: the desktop app's catalogues list Arabic from format 3, as Persian
and Hebrew, so every version from 0.1.1 offers it; `test-catalogue` reads a format 3 list with an Arabic entry
(Arabic (العربية)), and OBS in Arabic (`ar-SA`) starts captions in Arabic once it is offered.
`tests/tools/test-download.sh` installed the real Arabic pack (118 MB) from the format 5 list that comes with the
plugin, and refused a redirect to plain http, a cut-off, a damaged and a missing download. Arabic has no profanity
list yet.

## Indonesian (0.1.12)

The Indonesian pack (`nowcaption-id-v1`, in every catalogue format: it is written in Latin letters, with capitals,
punctuation and digits) through the same comparison with the desktop app's engine (1.2.31, whose engine is 1.2.30's)
as the other languages, on the pack's own 400 held-out YouTube test clips (`tests/tools/jsonl_set.py`), played as one
recording, so the rates differ a little from the pack's own (YouTube 6.71%). With the server's scoring, the app has
7.03% on these clips, the plugin 6.87%, and the app's own recognition worker, fed them as one stream with 2 s of
silence between clips, 6.81%.

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay |
|---|---|---|---|---|---|---|
| YouTube, 400 clips (73 min) | WER | 7.04% | 6.87% | 0.51% | 360 / 400 | PASS |

The replay made the app's 284,274 calls in the same order and showed all 13,822 caption updates and 674 lines
identically. On the Python package's own library (the sherpa-onnx 2.0.1 inside the app's Flatpak, for both) every
clip, update and line was identical.

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with the pack): 56 s of Indonesian speech (four of the
YouTube test clips): the filter captioned in Indonesian (Bahasa Indonesia), the `.id.srt` beside the recording has
9 cues, 18.2% WER against the references (99 words; a price read out digit by digit is written in words there, "satu
titik tiga empat nol satu lima" for 1.34015), the Text (FreeType 2) source shows the captions, and the filter's
settings show no note under the Text source or under stream captions. **Stream captions** carry Indonesian: it is
written in Latin letters (`test-outputs`). `tests/tools/test-download.sh` installed the real Indonesian pack (118 MB)
from the list that comes with the plugin, and refused a redirect to plain http, a cut-off, a damaged and a missing
download. OBS in Indonesian (`id-ID`) starts captions in Indonesian (`test-catalogue`). Indonesian has no profanity
list yet.

## Bulgarian (0.1.13)

The Bulgarian pack (`nowcaption-bg-v1`, in every catalogue format: it is written in Cyrillic, as Russian and Ukrainian
are, with capitals, punctuation and digits, and needs no font of its own) through the same comparison with the desktop
app's engine (1.2.33, whose engine is 1.2.30's) as the other languages, on the pack's own 400 held-out YouTube test
clips (`tests/tools/jsonl_set.py`), played as one recording, so the rates differ a little from the pack's own
(YouTube 9.60%). With the server's scoring, the app has 9.65% on these clips, the plugin 9.70%, and the app's
own recognition worker, fed them as one stream with 2 s of silence between clips, 9.51%.

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay |
|---|---|---|---|---|---|---|
| YouTube, 400 clips (89 min) | WER | 9.65% | 9.70% | 0.84% | 336 / 400 | PASS |

The replay made the app's 349,119 calls in the same order and showed all 20,631 caption updates and 766 lines
identically. On the Python package's own library (the sherpa-onnx 2.0.1 inside the app's Flatpak, for both) every
clip, update and line was identical.

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with the pack): 55 s of Bulgarian speech (four of the
YouTube test clips): the filter captioned in Bulgarian (Български), the `.bg.srt` beside the recording has 8 cues,
4.1% WER against the references (97 words), the Text (FreeType 2) source and the NowCaption Captions source show the
captions, and the filter's settings show no note under the Text source and say that stream captions are not sent in
Bulgarian. **Stream captions** are not sent in Bulgarian: it is written in Cyrillic (`test-outputs`).
`tests/tools/test-download.sh` installed the real Bulgarian pack (118 MB) from the list that comes with the plugin,
and refused a redirect to plain http, a cut-off, a damaged and a missing download. OBS in Bulgarian (`bg-BG`) starts
captions in Bulgarian (`test-catalogue`). Bulgarian has no profanity list yet.

## Lithuanian (0.1.14)

The Lithuanian pack (`nowcaption-lt-v1`, in every catalogue format: it is written in Latin letters, ą č ę ė į š ų ū ž
among them, with capitals, punctuation and digits) through the same comparison with the desktop app's engine (1.2.33,
whose engine is 1.2.30's) as the other languages, on the pack's own 400 held-out YouTube test clips
(`tests/tools/jsonl_set.py`), played as one recording, so the rates differ a little from the pack's own (YouTube
11.92%). With the server's scoring, the app has 12.61% on these clips, the plugin 12.42%, and the app's own
recognition worker, fed them as one stream with 2 s of silence between clips, 12.42%.

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay |
|---|---|---|---|---|---|---|
| YouTube, 400 clips (75 min) | WER | 12.60% | 12.41% | 0.97% | 334 / 400 | PASS |

The replay made the app's 291,242 calls in the same order and showed all 16,522 caption updates and 656 lines
identically. On the Python package's own library (the sherpa-onnx 2.0.1 inside the app's Flatpak, for both) every
clip, update and line was identical.

**In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with the pack): 56 s of Lithuanian speech (four of the
YouTube test clips): the filter captioned in Lithuanian (Lietuvių), the `.lt.srt` beside the recording has 7 cues,
14.1% WER against the references (92 words), the Text (FreeType 2) source and the NowCaption Captions source show the
captions with their letters (š, ė, č), and the filter's settings show no note under the Text source or under stream
captions. **Stream captions** carry Lithuanian, as they carry Czech, Polish, Romanian and Turkish: it is written in
Latin letters (`test-outputs`); like theirs, its letters with marks are not in the caption track's own set.
`tests/tools/test-download.sh` installed the real Lithuanian pack (118 MB) from the list that comes with the plugin,
and refused a redirect to plain http, a cut-off, a damaged and a missing download. Lithuanian has no profanity list
yet.

## Vietnamese (0.1.15)

The Vietnamese pack (`nowcaption-vi-v1`, in every catalogue format: it is written in Latin letters with stacked tone
marks, ă â đ ê ô ơ ư and ạ to ỹ, all precomposed (NFC), with capitals, punctuation and digits) through the same
comparison with the desktop app's engine (1.2.34) as the other languages, on the pack's own 400 held-out YouTube test
clips (`tests/tools/jsonl_set.py`), played as one recording, so the rates differ a little from the pack's own (YouTube
5.81%). With the server's scoring, the app has 6.12% on these clips, the plugin 6.10%, and the app's own recognition
worker, fed them as one stream with 2 s of silence between clips, 5.88%.

| Clips | Measure | Desktop app | Plugin | Plugin vs app | Clips identical | Replay |
|---|---|---|---|---|---|---|
| YouTube, 400 clips (82 min) | WER | 6.13% | 6.11% | 0.62% | 327 / 400 | PASS |

The replay made the app's 322,177 calls in the same order and showed all 17,973 caption updates and 742 lines
identically. On the Python package's own library (sherpa-onnx 2.0.1's Python wheel, for both) every clip, update and
line was identical.

**Fonts.** OBS's Text (FreeType 2) source draws each character from its one font, with no other font for what it
lacks, so the font must have every Vietnamese letter. Read from their character maps (fontTools): Noto Sans (what
"Sans Serif" is on most Linux systems), DejaVu Sans, Liberation Sans, Adwaita Sans and FreeSans have all 134 of them
(Ạ to ỹ, the vowels with one mark, đ, ơ, ư, ă, ĩ, ũ, in both cases) and the combining marks; Nimbus Sans (what
"Helvetica" is on Linux) lacks 92, ơ and ư among them. The NowCaption Captions source lays text out with Qt, which
takes what a font lacks from another: `test-render` draws all 134 letters with no box, all from one font, and in
bold capitals with no box. **In OBS Studio 33.0.3 on Linux** (`tests/obs-headless/run.sh` with the pack): 60 s of Vietnamese speech
(four of the YouTube test clips): the filter captioned in Vietnamese (Tiếng Việt), the `.vi.srt` beside the recording
has 9 cues, 9.1% WER against the references (209 words), the Text (FreeType 2) source and the NowCaption Captions
source show the captions with their letters (ư, ế, ữ, ố, ơ), and the filter's settings show no note under the Text
source or under stream captions. In capitals, the plugin's own case mapping now changes ư and Ư too (`test-text`).

**The top row.** In many fonts Vietnamese capitals with two marks (Ỗ Ẫ Ễ Ổ Ể Ẩ) rise above the font's ascent, and the
caption source cut off what rose above its rows: the top row lost the upper mark, so MỖI showed as MÔI, and Ổ and Ể
looked like Ố and Ế. Since 0.1.15 the caption source leaves room above the first row for Vietnamese, only as much as
the chosen font's capitals need (none with the default font on the Linux system tested, where they fit). `test-render`
draws "MỖI NGƯỜI Ỗ Ẫ Ễ Ổ Ể Ẩ" as the top row and the same line far from any edge, and counts the text's pixels:
before, 9 of 16 styles and fonts lost some (rows at 80%; DejaVu Sans, Adwaita Sans and FreeSans, plain and in bold
capitals at 90%; Noto Sans and Liberation Sans in bold capitals only), and now none does. Rows closer together than
the font's line height also cut off what is under the bottom row (the tone mark of Ợ and Ậ, the tails of j p q y); now
they do not. In headless OBS 33.0.3, with that line as the caption sources' sample, the sources in DejaVu Sans and
Adwaita Sans Bold lost the upper marks before (their ink began at the edge of the rows) and keep them now; in the
default font nothing changed. OBS's own Text (FreeType 2) source showed the line whole both times.

**Stream captions** carry Vietnamese, as they carry Lithuanian, Czech and Turkish (`test-outputs`). OBS writes them
with libcaption, whose character map has ASCII and some Western European letters; a character outside it was skipped
and ended the row, so the rest of the row never reached viewers. With OBS's own libcaption (its `deps/libcaption`,
built for the test) encoding each caption and decoding it again, on the test sentences cut as the plugin sends them,
viewers got 30.7% of the words in Vietnamese (1,250 captions), 58.9% in Lithuanian and 64.2% in Turkish. Since 0.1.15
each letter the track lacks is sent as the nearest it has (š as s, ı as i, ș as s), æ as ae, and anything else it
lacks is left out (`outputs/caption-track`), before the text is cut into rows, so each row is as long as what is sent.
Vietnamese is sent with base letters only, every mark left out (mỗi người as moi nguoi, đường as duong), the way it is
often typed: the nearest letters would keep only the few marks the track has, and turn many words into other words
(mỗi, "each", into môi, "lips"). So Vietnamese reaches the stream's caption track without its marks; the captions
shown in the video keep every letter. Viewers now get 98.9% of the Vietnamese words, 98.5% of the Lithuanian and
97.9% of the Turkish. The captions still not whole (14 of the 1,250 Vietnamese ones; 13 of 911 English ones) come out
empty, blanked by libcaption itself: when a caption's codes end exactly at its 31-code message boundary, its
end-of-caption code goes out a second time in a message of its own, which shows an empty caption in its place.

`tests/tools/test-download.sh` installed the real Vietnamese pack (118 MB) from the list that comes with the plugin,
and refused a redirect to plain http, a cut-off, a damaged and a missing download. OBS in Vietnamese (`vi-VN`)
starts captions in Vietnamese (`test-catalogue`). Vietnamese has no profanity list yet.

## Muted sources (0.1.16)

Up to 0.1.15, what was said while the source was muted was captioned: OBS gives a filter its source's sound before it
decides whether to put it out. Since 0.1.16 only what OBS puts out is captioned, so nothing is while the source is
muted, turned down to zero or not on air. Checked on Linux, 1 January 2027, with OBS Studio 33.0.3, 0.1.15 and 0.1.16
side by side:

| Check | 0.1.15 | 0.1.16 |
|---|---|---|
| `test-obs-filter`: the filter on a source of OBS's own library, silenced in every way (mute button, volume at zero, push-to-mute, push-to-talk with its delay, source off, filter off, not on air), on air in another canvas only, moved, and swapped by OBS's undo | 47 of 79 checks fail | 79 of 79 pass, and on OBS 31.1.1 too |
| The same under the address and thread sanitizers | | no errors in NowCaption's code (see below) |
| `obs-headless/run.sh` with `MUTE`: 22 FLEURS sentences in OBS, 9 of them while the source was silenced, each in a different way | 60 of the 85 words only said then are in the subtitle file, and in the Text source | 0 of 85, in either, and the captions never change while it is silenced; the other 13 sentences: word error rate 13.5% |
| The same run, two of those 13 sentences with the speech on air only in a second, vertical canvas | captioned | captioned |
| The same with the Aitum Vertical plugin (1.6.9) and the speech only in its canvas | | captioned |
| `obs-headless/run.sh`, never muted (`tests/data/speech-en.flac`) | word error rate 7.0% | the same captions, word for word |
| `test-obs-filter speech`: 195 s of speech, never muted, through the filter with the real English model | | the model is given the same 4,299 blocks of sound, byte for byte, and gives the same text |
| `nowcaption-cli run` on 382 clips (92 minutes: English, two voices at once, Chinese, Japanese) | | every caption update and line the same |

The nine ways: the mute button, the volume at zero, push-to-mute, push-to-talk, the source off, the source hidden, the
program on another scene, the same in Studio Mode with the source's scene in the preview, and the filter off. In the
first eight the recording itself is silent, to the last sample; with only the filter off it is not, and neither is it
with the speech in the second canvas, whose sound OBS mixes in.

The thread sanitizer does report OBS's own library: how it frees a source that is being destroyed. It is a false alarm.
The library's reference counts are kept in a way the sanitizer cannot see, and it reports a filter with none of
NowCaption's code in it just the same.

A source that is only in a view OBS gives no account of (its Virtual Camera set to a scene or source of its own, or a
plugin's own view, as Source Record has) does not count as on air, and OBS mixes no sound from it. It is not captioned.

To run it again:

```sh
MUTE=button:9-16,volume:24-29 MUTED_REFS=muted.json \
    tests/obs-headless/run.sh build/rundir/RelWithDebInfo SPEECH.wav REFS.json MODELS_DIR OUT_DIR SECONDS
```

Only Linux was run. Which sound is put out is OBS's own decision, made in the same code on every system.

## Not checked yet

- **macOS by hand**: macOS was only run on CI's runners (above), not on a Mac someone uses. Not seen there: the
  installer package opened from a browser download (macOS quarantines it; System Settings → Privacy & Security →
  Open Anyway, as the README says), a microphone as the audio source (macOS asks OBS, not the plugin, for the
  microphone), and an Intel Mac's speed beside a game.
- **Windows with a normal firewall**: downloads were tested with only OBS let out (and one root certificate
  added by hand), not on a PC where Windows' own certificate service can go online too, as on most PCs.
- **Captions sent in the stream** have not been tried on a live platform (since 0.1.15, only through OBS's libcaption
  on this PC, encoded and decoded again).
- **Vietnamese on Windows and macOS**: Segoe UI and Arial, the defaults there for the caption source and a Text
  (GDI+) source, and Helvetica Neue and Helvetica on macOS, were not read or run; the caption source takes what a font
  lacks from another, a Text (FreeType 2) source does not. The room above the top row is measured in the font chosen,
  wherever it runs, but was only seen on Linux.
- **Persian in OBS on Windows and macOS**: the caption source's rows from the right were seen in OBS on Linux
  only.
- **Japanese in OBS on Windows and macOS**: the Japanese fonts there are the ones those systems come with, chosen by
  name; only Linux was run.
- **Word fixes and the profanity filter in OBS on Windows and macOS**, and their settings in OBS's own window:
  they were run in the headless OBS on Linux, set through the scene's settings.
- **Hindi on Windows and macOS**: NowCaption's Devanagari font added to OBS there, and the systems' own Devanagari
  fonts chosen by name (Nirmala UI; Kohinoor Devanagari, Devanagari Sangam MN), have not been run; nor has Hindi in
  a Text (GDI+) source.
- **Arabic on Windows and macOS**: the systems' own Arabic fonts in the caption source, and Arabic in a Text (GDI+)
  source, have not been run.
