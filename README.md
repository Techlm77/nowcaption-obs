<p align="center"><img src="docs/nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption for OBS

Live captions for your streams and videos, made on your own computer by NowCaption's own speech models.
Add NowCaption to a microphone, your desktop audio, a game or any other audio source in OBS Studio, and what is
said appears as captions on your stream: on Twitch, YouTube, Kick, Facebook, Instagram and every other platform
you stream or upload to. The captions, and the subtitle files it saves beside your recordings, are free to use
on your own channels.

Read this in: [中文](docs/guide/zh.md) · [Hrvatski](docs/guide/hr.md) · [Čeština](docs/guide/cs.md) ·
[Dansk](docs/guide/da.md) · [Nederlands](docs/guide/nl.md) · [Suomi](docs/guide/fi.md) ·
[Français](docs/guide/fr.md) · [Deutsch](docs/guide/de.md) · [Ελληνικά](docs/guide/el.md) ·
[Magyar](docs/guide/hu.md) · [Italiano](docs/guide/it.md) · [日本語](docs/guide/ja.md) · [Polski](docs/guide/pl.md) ·
[Português](docs/guide/pt.md) · [Română](docs/guide/ro.md) · [Русский](docs/guide/ru.md) ·
[Slovenčina](docs/guide/sk.md) · [Español](docs/guide/es.md) · [Svenska](docs/guide/sv.md) ·
[Українська](docs/guide/uk.md) · [فارسی](docs/guide/fa.md)

NowCaption for OBS works on Windows, macOS and Linux, with OBS Studio 31 or newer.

## What it does

- **Captions from any audio source.** The NowCaption filter listens to one audio source: your microphone, a
  guest's call, desktop audio, a game, a video in a Media Source. Sound never leaves your computer.
- **Captions on screen, in your style.** Add a *NowCaption Captions* source to a scene and style it: any
  installed font, size and weight, text colours (white, yellow, lime, cyan and more, or your own), an outline,
  a soft drop shadow, a background box (colour, opacity, padding, rounded corners, or none, or fitted to the
  text), alignment, width, rows, line spacing, UPPERCASE, words that fade in as they are spoken, rows that glide
  up, and how long captions stay after speech stops. Each caption source has its own look, so every scene can
  have its own. While you are not streaming or recording it shows a sample, so you can style it live.
- **Or into a Text source.** Already have a Text (GDI+) or Text (FreeType 2) source styled the way you like?
  The filter can write the captions into it instead (give it a font that has the language's letters: Chinese
  needs a Chinese font there, while the NowCaption Captions source finds one itself). For Arabic, Persian and
  other languages written right to left, use the NowCaption Captions source: OBS's Text sources get the text
  prepared for them, but the caption source draws it best (in a Text (GDI+) source, a row with an English word
  in it can come out in the wrong order). For Hindi, use the NowCaption Captions source: a
  Text (FreeType 2) source cannot join Hindi's letters or put its vowel signs in place (the filter's settings
  say so), and Hindi in a Text (GDI+) source has not been tried yet.
- **Captions inside the stream.** It can also send the captions in the stream itself, for platforms
  that let viewers turn captions on in their player (CC). A letter those captions cannot carry is sent without some
  of its marks there (Lithuanian š as s, Turkish ş as s). Vietnamese is sent there without its marks (mỗi người as
  moi nguoi), the way it is often typed; the captions shown in the video keep every letter.
- **Subtitle files.** Each recording gets a `.srt` subtitle file beside it, ready to upload with the video.
- **Word fixes and profanity filter.** Fix names and words the speech model mishears, such as
  obstudio → OBS Studio, or set how a word is spelled, such as OBS; and if you want, mask, hide or
  remove swear words.
- **30 languages.** English, and Arabic (العربية), Bulgarian (Български), Chinese (普通话), Croatian (Hrvatski), Czech
  (Čeština), Danish (Dansk), Dutch (Nederlands), Finnish (Suomi), French (Français), German (Deutsch), Greek
  (Ελληνικά), Hebrew (עברית), Hindi (हिन्दी), Hungarian (Magyar), Indonesian (Bahasa Indonesia), Italian (Italiano),
  Japanese (日本語), Lithuanian (Lietuvių), Persian (فارسی), Polish (Polski), Portuguese (Português), Romanian (Română),
  Russian (Русский), Slovak (Slovenčina), Spanish (Español), Swedish (Svenska), Turkish (Türkçe), Ukrainian (Українська)
  and Vietnamese (Tiếng Việt). Each language is downloaded once, when you choose it (about 120 MB; Chinese 166 MB), and
  kept on your computer. Hindi is shown in NowCaption's own Devanagari font, which is part of the plugin, so it shows
  even on systems with no Devanagari font (such as Debian and openSUSE); if the font you choose has Devanagari, that
  font is used.
- **Light on your computer.** The speech model runs on one CPU thread, beside your game and your encoder; no
  graphics card is used for captions.

Coming next: live **translation** of the captions. Once all the languages are finished, NowCaption will
translate captions into another language as they appear, in real time.

## Privacy

- **Your sound stays on your computer.** Speech is recognised on your own computer, offline. Audio is never
  uploaded, recorded by the plugin or sent anywhere.
- **No account, no tracking.** No sign-in, no analytics, no telemetry, no crash reports, no update checks.
- **Online only when you click.** The plugin goes online only when you press **Download** (English or a
  language) or **Check for new languages**. Languages come from NowCaption's own releases on GitHub and Hugging Face,
  over HTTPS, and every file is checked against its SHA-256 before it is used. The only thing it sends is its
  name and version (such as `NowCaption-OBS/0.1.0`), as any download does.
- **Captions go only where you send them:** your scene, a Text source you pick, a `.srt` file beside your own
  recordings, and, if you turn it on, the stream captions that travel with your stream to the platform you
  stream to.
- Once a language is downloaded, it works with no internet at all.

## How to use it

1. In OBS, right-click your microphone (or any audio source) in the Audio Mixer, choose **Filters**, press **+**
   and pick **NowCaption**.
2. Choose the **Language spoken** and press **Download** the first time you use it.
3. Add a **NowCaption Captions** source to your scene, choose the same audio source under **Captions from**, and
   style it. (It can also turn NowCaption on for an audio source for you.)

Optional, in the filter's settings: a Text source to write the captions into, captions sent in the stream, and
subtitle files beside your recordings (on by default).

## Install

Download the package for your system from the Releases page and install it as any OBS plugin:

- **Windows:** unzip into `C:\ProgramData\obs-studio\plugins\`. For a portable OBS
  (`obs64.exe --portable`), copy `nowcaption-obs\bin\64bit\*` into its `obs-plugins\64bit\` folder and
  `nowcaption-obs\data\*` into `data\obs-plugins\nowcaption-obs\`.
- **macOS:** open the `.pkg` (it installs for your user only, into
  `~/Library/Application Support/obs-studio/plugins`). If macOS will not open it because it cannot check the
  developer, open **System Settings → Privacy & Security** and press **Open Anyway**. The first time OBS starts,
  macOS may also ask about OBS's own virtual camera: that is OBS's, not NowCaption's.
- **Linux** (64-bit PCs with glibc 2.38 or newer):
  - **Ubuntu 24.04 or newer, and Linux Mint 22, Pop!_OS 24.04 and Zorin OS 18:** install the `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). On Ubuntu 24.04 and the systems based on it,
    the OBS in the system's own software is too old (30.0): install OBS from OBS's own PPA first
    (`sudo add-apt-repository ppa:obsproject/obs-studio` and `sudo apt install obs-studio`).
  - **Any other distribution, with its own OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro,
    openSUSE, NixOS and others): extract `nowcaption-obs-*-user-folder.tar.xz` into
    `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS from Flathub** (Bazzite, SteamOS, or any distribution): extract the same package into the Flatpak's
    own folder instead (`mkdir -p ~/.var/app/com.obsproject.Studio/config/obs-studio/plugins && tar -xJf
    nowcaption-obs-*-user-folder.tar.xz -C ~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`).
  - **Not supported:** Ubuntu 22.04 and Debian 12. Their system is too old for the plugin (glibc 2.35 and 2.36;
    it needs 2.38 or newer). Debian 13's own OBS (30.2) is too old as well: on Debian 13, use OBS from Flathub.

  Tested on (December 2026, in OBS, recording speech with the NowCaption filter on it):

  | Distribution | OBS Studio | Package |
  |---|---|---|
  | Ubuntu 26.04 | 33.0 (OBS's PPA), 32.1 (Ubuntu's own) | `.deb` |
  | Ubuntu 24.04, Linux Mint 22.3, Pop!_OS 24.04, Zorin OS 18 | 32.2 (OBS's PPA) | `.deb` |
  | Fedora 45 | 32.2 (Fedora's own) | user folder |
  | Arch Linux, CachyOS, EndeavourOS, Manjaro | 33.0 | user folder |
  | openSUSE Tumbleweed | 33.0 (Packman) | user folder |
  | NixOS 26.05 | 32.1 (nixpkgs) | user folder |
  | Bazzite, SteamOS 3.9, Debian 13 | 33.0 (Flathub) | user folder, in the Flatpak's folder |

The speech engine (sherpa-onnx and ONNX Runtime) is built into the plugin, so it works beside other plugins
that bring their own ONNX Runtime (tested beside another captioning plugin that does: docs/TEST-RESULTS.md).

The plugin downloads nothing until you press Download (or Check for new languages). English comes from
NowCaption's Hugging Face repository (`huggingface.co/Techlm77/nowcaption-models`), the other languages from
NowCaption's GitHub releases. Where the trust comes from: English's SHA-256s are built into the plugin; the other
languages' SHA-256s are in the list of languages, which comes with the plugin and is updated over HTTPS from
NowCaption's GitHub releases when you press Check for new languages. Every file is checked against its SHA-256
before it is used, and a file that does not match is not installed. (On Windows, if a firewall stops Windows from
checking whether a website's certificate was revoked, the download still goes ahead, as in a web browser: a
certificate known to be revoked is still refused.)

## Build

```sh
cmake --preset ubuntu-x86_64          # or macos, windows-x64
cmake --build --preset ubuntu-x86_64
```

This downloads sherpa-onnx 2.0.1's prebuilt static libraries, ONNX Runtime included (checked against their
SHA-256), and links them into the plugin (`-DSHERPA_ONNX_STATIC=OFF` uses its shared libraries instead). It needs OBS Studio's
development files, Qt 6, libcurl and zlib. To build and run the tests (no OBS needed for most of them):

```sh
cmake -B build -DBUILD_TESTS=ON && cmake --build build && ctest --test-dir build
```

[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) maps every file, and says where to look for each kind of problem.

## Credits and licences

NowCaption™ is a trademark of Techlm77.

- This plugin: GPL-2.0-or-later (it links OBS Studio's libobs): the GNU General Public License version 2, or
  (at your option) any later version. [LICENSE](LICENSE) holds the version 2 text, and every source file says
  `SPDX-License-Identifier: GPL-2.0-or-later`. Its speech engine is a port of the NowCaption desktop app's engine
  (MIT, © Techlm77).
- Speech models: NowCaption's own, CC-BY-4.0, trained from NVIDIA's FastConformer models (CC-BY-4.0); each
  language pack's `manifest.json` and `README.txt` list the speech and transcripts it was trained on, each with
  its licence.
- English punctuation and capitals: Edge-Punct-Casing by frankyoujian, packaged by k2-fsa (Apache-2.0).
- Speech engine: [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) by k2-fsa (Apache-2.0), with ONNX Runtime
  (MIT).
- Font for Hindi: NowCaption Sans Devanagari, [Noto Sans Devanagari](https://github.com/notofonts/devanagari)
  (© 2022 The Noto Project Authors) cut down by NowCaption to the Devanagari captions need, under the SIL Open Font
  License 1.1 ([data/fonts/OFL.txt](data/fonts/OFL.txt)).
- Built on the official [OBS plugin template](https://github.com/obsproject/obs-plugintemplate).

See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
