# Third-party notices

NowCaption for OBS is licensed GPL-2.0-or-later (see [LICENSE](LICENSE)). It contains or downloads the
following, each under its own licence.

## NowCaption (the desktop app's speech engine, ported to C++ in `src/engine/`, `src/packs/`)

    MIT License
    
    Copyright (c) 2026 Techlm77
    
    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:
    
    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.
    
    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

## sherpa-onnx 2.0.1 (shipped as a shared library; its C API header is in `third_party/sherpa-onnx/`)

Copyright k2-fsa. Apache License 2.0: [third_party/sherpa-onnx/LICENSE](third_party/sherpa-onnx/LICENSE).
https://github.com/k2-fsa/sherpa-onnx

## ONNX Runtime (shipped as a shared library with sherpa-onnx)

    MIT License

    Copyright (c) Microsoft Corporation

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

## List of Dirty, Naughty, Obscene, and Otherwise Bad Words (the profanity filter's lists, `data/profanity/`)

The lists for Czech, Danish, Dutch, English, Finnish, French, German, Hungarian, Italian, Persian, Polish,
Portuguese, Russian, Spanish and Swedish are Shutterstock's List of Dirty, Naughty, Obscene, and Otherwise Bad Words,
https://github.com/LDNOOBW/List-of-Dirty-Naughty-Obscene-and-Otherwise-Bad-Words (commit 5faf2ba), shipped
unchanged. Licence: Creative Commons Attribution 4.0 International (CC-BY-4.0),
https://creativecommons.org/licenses/by/4.0/. The profanity filter leaves some of their entries out, everyday
words in speech (`data/profanity/left-out.txt`).

## Speech models (downloaded when the user asks, not shipped)

- NowCaption's English model (`english-v4/`, the desktop app's models-v4) and its language packs: CC-BY-4.0,
  trained from NVIDIA's FastConformer models (CC-BY-4.0). Each pack's `manifest.json` and `README.txt` name the
  speech and transcripts it was trained on, each with its licence.
- English punctuation and capitals (`english-punctuation/`): Edge-Punct-Casing by frankyoujian
  (https://github.com/frankyoujian/Edge-Punct-Casing), packaged by k2-fsa as
  sherpa-onnx-online-punct-en-2024-08-06. Apache License 2.0.

## Build-time and system libraries (not shipped by this plugin)

libobs and OBS's front-end API (GPL-2.0-or-later), Qt 6 (LGPL-3.0), libcurl (curl licence) and zlib (zlib
licence) come with OBS Studio or the system. Where zlib is not found it is built from source into the plugin
(zlib licence: https://zlib.net/zlib_license.html). The build system is the OBS plugin template
(https://github.com/obsproject/obs-plugintemplate, GPL-2.0).
