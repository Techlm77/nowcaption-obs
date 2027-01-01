<p align="center"><img src="docs/nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption for OBS

Live captions for your streams and videos in OBS Studio, made on your own computer by NowCaption's own speech
models. Add NowCaption to a microphone, your desktop audio, a game or any other audio source, and what is said
appears as captions on your stream.

It works with Twitch, YouTube, Kick, Facebook, Instagram and every other platform you stream or upload to. The
captions, and the subtitle files it saves beside your recordings, are free to use on your own channels.

**You need:** OBS Studio 31 or newer, on Windows, macOS or Linux.

[Install](#install) · [How to use it](#how-to-use-it) · [Privacy](#privacy) ·
[Captions and downloads in detail](docs/CAPTIONS.md)

Read this in: [中文](docs/guide/zh.md) · [Hrvatski](docs/guide/hr.md) · [Čeština](docs/guide/cs.md) ·
[Dansk](docs/guide/da.md) · [Nederlands](docs/guide/nl.md) · [Suomi](docs/guide/fi.md) ·
[Français](docs/guide/fr.md) · [Deutsch](docs/guide/de.md) · [Ελληνικά](docs/guide/el.md) ·
[Magyar](docs/guide/hu.md) · [Italiano](docs/guide/it.md) · [日本語](docs/guide/ja.md) · [Polski](docs/guide/pl.md) ·
[Português](docs/guide/pt.md) · [Română](docs/guide/ro.md) · [Русский](docs/guide/ru.md) ·
[Slovenčina](docs/guide/sk.md) · [Español](docs/guide/es.md) · [Svenska](docs/guide/sv.md) ·
[Українська](docs/guide/uk.md) · [فارسی](docs/guide/fa.md)

## What it does

- **Works with any audio source:** your microphone, a guest's call, desktop audio, a game, or a video in a Media
  Source. Each NowCaption filter listens to one source.
- **Shows captions in your style.** Each *NowCaption Captions* source has its own font, colours, outline, shadow,
  background box and [more](docs/CAPTIONS.md#styling-the-captions), so every scene can have its own look.
- **Writes into a Text source,** if you already have one styled the way you like. For Hindi, and for Arabic, Persian
  and other languages written right to left,
  [use the NowCaption Captions source](docs/CAPTIONS.md#using-a-text-source) instead.
- **Sends captions inside the stream,** for platforms that let viewers turn captions on in their player (CC).
  [Some letters are simplified there](docs/CAPTIONS.md#captions-inside-the-stream).
- **Saves subtitle files.** Each recording gets a `.srt` file beside it, ready to upload with the video.
- **Fixes words and filters profanity.** Correct names and words the speech model mishears, and mask, hide or
  remove swear words [if you want](docs/CAPTIONS.md#word-fixes-and-profanity-filter).
- **Stays light on your computer.** The speech model runs on one CPU thread, beside your game and your encoder. No
  graphics card is used for captions.

Coming next: live **translation** of the captions. Once all the languages are finished, NowCaption will translate
captions into another language as they appear, in real time.

## Languages

NowCaption for OBS captions **30 languages:** English, and Arabic (العربية), Bulgarian (Български), Chinese (普通话),
Croatian (Hrvatski), Czech (Čeština), Danish (Dansk), Dutch (Nederlands), Finnish (Suomi), French (Français), German
(Deutsch), Greek (Ελληνικά), Hebrew (עברית), Hindi (हिन्दी), Hungarian (Magyar), Indonesian (Bahasa Indonesia), Italian
(Italiano), Japanese (日本語), Lithuanian (Lietuvių), Persian (فارسی), Polish (Polski), Portuguese (Português), Romanian
(Română), Russian (Русский), Slovak (Slovenčina), Spanish (Español), Swedish (Svenska), Turkish (Türkçe), Ukrainian
(Українська) and Vietnamese (Tiếng Việt).

Each language is downloaded once, when you choose it (about 120 MB; Chinese 166 MB), and kept on your computer.

The *NowCaption Captions* source has its own font for Hindi, so Hindi shows even on systems with no font for it:
[details](docs/CAPTIONS.md#styling-the-captions).

## Install

Download the package for your system from the
[Releases page](https://github.com/Techlm77/nowcaption-obs/releases), then follow the steps below.

### Windows

Unzip the package into `C:\ProgramData\obs-studio\plugins\`.

For a portable OBS (`obs64.exe --portable`), copy the files into its own folder instead:

- `nowcaption-obs\bin\64bit\*` into `obs-plugins\64bit\`
- `nowcaption-obs\data\*` into `data\obs-plugins\nowcaption-obs\`

### macOS

Open the `.pkg`. It installs for your user only, into `~/Library/Application Support/obs-studio/plugins`.

- If macOS will not open it because it cannot check the developer, open **System Settings → Privacy & Security** and
  press **Open Anyway**.
- The first time OBS starts, macOS may also ask about OBS's own virtual camera. That is OBS's, not NowCaption's.

### Linux

You need a 64-bit PC with glibc 2.38 or newer. The right package depends on where your OBS comes from.

**Ubuntu 24.04 or newer, Linux Mint 22, Pop!_OS 24.04 and Zorin OS 18:** install the `.deb`.

```sh
sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb
```

On Ubuntu 24.04 and the systems based on it, the OBS in the system's own software is too old (30.0). Install OBS from
OBS's own PPA first:

```sh
sudo add-apt-repository ppa:obsproject/obs-studio
sudo apt install obs-studio
```

**Any other distribution, with its own OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE, NixOS and
others): extract the user-folder package into `~/.config/obs-studio/plugins/`.

```sh
mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/
```

**OBS from Flathub** (Bazzite, SteamOS, or any distribution): extract the same package into the Flatpak's own folder.

```sh
mkdir -p ~/.var/app/com.obsproject.Studio/config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/
```

**Not supported:** Ubuntu 22.04 and Debian 12, whose systems are too old for the plugin (glibc 2.35 and 2.36). Debian
13's own OBS (30.2) is too old as well: on Debian 13, use OBS from Flathub.

### Tested distributions

Tested in December 2026, in OBS, recording speech with the NowCaption filter on it:

| Distribution | OBS Studio | Package |
|---|---|---|
| Ubuntu 26.04 | 33.0 (OBS's PPA), 32.1 (Ubuntu's own) | `.deb` |
| Ubuntu 24.04, Linux Mint 22.3, Pop!_OS 24.04, Zorin OS 18 | 32.2 (OBS's PPA) | `.deb` |
| Fedora 45 | 32.2 (Fedora's own) | user folder |
| Arch Linux, CachyOS, EndeavourOS, Manjaro | 33.0 | user folder |
| openSUSE Tumbleweed | 33.0 (Packman) | user folder |
| NixOS 26.05 | 32.1 (nixpkgs) | user folder |
| Bazzite, SteamOS 3.9, Debian 13 | 33.0 (Flathub) | user folder, in the Flatpak's folder |

### Beside other plugins

The speech engine (sherpa-onnx and ONNX Runtime) is built into the plugin, so it works beside other plugins that bring
their own ONNX Runtime. It is [tested](docs/TEST-RESULTS.md#another-plugin-with-its-own-onnx-runtime) beside another
captioning plugin that does.

## How to use it

1. In OBS, right-click your microphone (or any audio source) in the Audio Mixer, choose **Filters**, press **+**
   and pick **NowCaption**.
2. Choose the **Language spoken** and press **Download** the first time you use it.
3. Add a **NowCaption Captions** source to your scene, choose the same audio source under **Captions from**, and
   style it. (It can also turn NowCaption on for an audio source for you.)

Optional, in the filter's settings: a Text source to write the captions into, captions sent in the stream, and
subtitle files beside your recordings (on by default).

## Privacy

- **Your sound stays on your computer.** Speech is recognised there, offline. Audio is never uploaded, recorded by the
  plugin or sent anywhere.
- **Nothing is captioned while the source is muted** or turned down to zero, while push-to-talk is not pressed, or
  while the source is off or not part of your stream or recording ([details](docs/CAPTIONS.md#muted-sources)). A
  source with no audio track ticked, or set to Monitor Only, is still captioned: that is how to caption a sound without
  putting it in your stream.
- **No account, no tracking.** No sign-in, no analytics, no telemetry, no crash reports, no update checks.
- **Online only when you click.** The plugin goes online only when you press **Download** (English or a language) or
  **Check for new languages**. It sends only its name and version (such as `NowCaption-OBS/0.1.0`), as any download
  does. Once a language is downloaded, it works with no internet at all.
- **Checked downloads.** Languages come from NowCaption's own releases on GitHub and Hugging Face, over HTTPS, and
  every file is checked against its SHA-256 before it is used:
  [how downloads are checked](docs/CAPTIONS.md#how-downloads-are-checked).
- **Captions go only where you send them:** your scene, a Text source you pick, a `.srt` file beside your own
  recordings, and, if you turn it on, the stream captions that travel with your stream to the platform you stream to.

## Build

You need OBS Studio's development files, Qt 6, libcurl and zlib.

```sh
cmake --preset ubuntu-x86_64          # or macos, windows-x64
cmake --build --preset ubuntu-x86_64
```

This downloads sherpa-onnx 2.0.1's prebuilt static libraries, ONNX Runtime included (checked against their SHA-256),
and links them into the plugin. `-DSHERPA_ONNX_STATIC=OFF` uses its shared libraries instead.

To build and run the tests (no OBS needed for most of them):

```sh
cmake -B build -DBUILD_TESTS=ON && cmake --build build && ctest --test-dir build
```

For contributors:

- [Architecture](docs/ARCHITECTURE.md): how the plugin fits together, and a map of every file
- [Debugging](docs/DEBUGGING.md): where to look for each kind of problem
- [Tests](docs/TESTING.md): what each test covers
- [Test results](docs/TEST-RESULTS.md): every check so far

## Credits and licences

NowCaption™ is a trademark of Techlm77.

This plugin is licensed GPL-2.0-or-later (it links OBS Studio's libobs): the GNU General Public License version 2, or
(at your option) any later version. [LICENSE](LICENSE) holds the version 2 text, and every source file says
`SPDX-License-Identifier: GPL-2.0-or-later`.

| Part | Source | Licence |
|---|---|---|
| Speech engine (NowCaption's port) | A port of the NowCaption desktop app's engine, © Techlm77 | MIT |
| Speech models | NowCaption's own, trained from NVIDIA's FastConformer models (CC-BY-4.0) | CC-BY-4.0 |
| English punctuation and capitals | Edge-Punct-Casing by frankyoujian, packaged by k2-fsa | Apache-2.0 |
| sherpa-onnx | [The library that runs the speech models](https://github.com/k2-fsa/sherpa-onnx), by k2-fsa | Apache-2.0 |
| ONNX Runtime | Comes with sherpa-onnx | MIT |
| Font for Hindi | NowCaption Sans Devanagari: [Noto Sans Devanagari](https://github.com/notofonts/devanagari) (© 2022 The Noto Project Authors), cut down by NowCaption to the Devanagari captions need | SIL Open Font License 1.1 ([data/fonts/OFL.txt](data/fonts/OFL.txt)) |

Each language pack's `manifest.json` and `README.txt` list the speech and transcripts it was trained on, each with its
licence. The plugin is built on the official [OBS plugin template](https://github.com/obsproject/obs-plugintemplate).

Full notices: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
