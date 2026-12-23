#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""NowCaption for OBS: checks the interface translations (data/locale/*.ini) and the translated guides.

Every locale must have exactly en-US.ini's keys, in the same order, with the same blank lines and comments,
the same printf placeholders per key (%s, %d, %%), the same \\n escapes, and the names that stay untranslated
(NowCaption, OBS...). Each file is read twice: once strictly (UTF-8, key="value" per line), and once the
way OBS's own reader does it (libobs/util/text-lookup.c), and the two must agree, so a stray quote or an empty
value cannot silently cut a string short or stop OBS reading the rest of the file. The name is always written as
one word, NowCaption.

Run: python3 tests/tools/check_locales.py   (exit code 0 when everything passes; stdlib only)
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LOCALE_DIR = ROOT / "data" / "locale"
GUIDE_DIR = ROOT / "docs" / "guide"
README = ROOT / "README.md"

# OBS Studio 33's interface languages (UI/data/locale.ini); a plugin's locale file is only ever loaded under one of these.
OBS_LOCALES = set(
    "an-ES ar-SA az-AZ be-BY bg-BG bn-BD ca-ES cs-CZ da-DK de-DE el-GR en-GB en-US es-ES et-EE eu-ES fa-IR fi-FI "
    "fil-PH fr-FR gd-GB gl-ES he-IL hi-IN hr-HR hu-HU hy-AM id-ID it-IT ja-JP ka-GE kab-KAB kmr-TR ko-KR lo-LA "
    "ms-MY nb-NO nl-NL pl-PL pt-BR pt-PT ro-RO ru-RU si-LK sk-SK sl-SI sr-CS sr-SP sv-SE th-TH tl-PH tr-TR ug-CN "
    "uk-UA vi-VN zh-CN zh-TW".split()
)

# The guides: docs/guide/<code>.md, linked from README.md's "Read this in" line.
GUIDES = "zh hr cs da nl fi fr de el hu it ja pl pt ro ru sk es sv uk fa".split()

# Names and terms that stay as they are: if en-US's string has one, the translation must have it too.
KEEP = [
    "NowCaption™", "NowCaption", "OBS", ".srt", "GDI+", "FreeType 2", "Twitch", "YouTube", "Kick",
    "H.264", "HEVC", "AV1", "(CC)", "Techlm77", "NVIDIA", "FastConformer", "Edge-Punct-Casing", "frankyoujian",
    "sherpa-onnx", "CC-BY-4.0", "Apache-2.0", "GPL-2.0-or-later",
]

# Nor any mention of AI (these are case-sensitive: "ki" and "ia" are ordinary words in some languages).
AI_RE = re.compile(
    r"\bAI\b|\bKI\b|\bIA\b|\bИИ\b|\bШІ\b|人工智|(?i:tekoäly|mesterséges intelligen|künstliche intelligenz|"
    r"kunstmatige intelligentie|intelligence artificielle|inteligencia artificial|intelligenza artificiale|"
    r"искусственн\w* интеллект|штучн\w* інтелект|τεχνητή νοημοσύνη)"
)
# The name is one word, "NowCaption": no space, hyphen or lower case in running text.
NAME_RE = re.compile(r"now[\s\-_]*caption", re.IGNORECASE)

# printf conversions as snprintf sees them; a lone '%' (not %% and not a conversion) is caught as its own token.
PRINTF_RE = re.compile(r"%(?:%|[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|z|j|t|L)?[diouxXeEfFgGaAcspn])|%")
LINE_RE = re.compile(r'^([A-Za-z0-9_.\-]+)="(.*)"$')
ESCAPES = {"\\n": "\n", "\\t": "\t", "\\r": "\r", '\\"': '"'}


def obs_unescape(raw):
    """convert_string() in text-lookup.c: these four replacements, one after another."""
    for k, v in ESCAPES.items():
        raw = raw.replace(k, v)
    return raw


def obs_read(text):
    """A port of libobs/util/text-lookup.c (OBS 33): returns {key: value} exactly as OBS would see them."""
    text = text.replace("\r", " ")  # text_lookup_add()
    n = len(text)
    ws = " \t\r\n"

    def base_token(pos):  # lexer_getbasetoken(): runs of letters or digits, else one character
        if pos >= n:
            return None
        c = text[pos]
        if c.isascii() and c.isalpha():
            end = pos
            while end < n and text[end].isascii() and text[end].isalpha():
                end += 1
            return pos, end, "alpha"
        if c.isascii() and c.isdigit():
            end = pos
            while end < n and text[end].isascii() and text[end].isdigit():
                end += 1
            return pos, end, "digit"
        return pos, pos + 1, "ws" if c in ws else "other"

    def get_token(pos):  # lookup_gettoken(): returns (start, length, new_pos)
        start, length = None, 0
        while True:
            tok = base_token(pos)
            if tok is None:
                break
            tstart, tend, ttype = tok
            pos = tend
            ch = text[tstart]
            if start is None:
                if ch == "#":
                    while pos < n and text[pos] != "\n":
                        pos += 1
                elif ttype == "ws":
                    start, length = tstart, tend - tstart
                    break
                else:
                    start, length = tstart, tend - tstart
                    if ch == '"':  # lookup_getstringtoken()
                        temp, was_backslash = pos, False
                        while temp < n and text[temp] != "\n":
                            if not was_backslash:
                                if text[temp] == "\\":
                                    was_backslash = True
                                elif text[temp] == '"':
                                    temp += 1
                                    break
                            else:
                                was_backslash = False
                            temp += 1
                        length += temp - pos
                        start += 1
                        length -= 1
                        if text[temp - 1] == '"':
                            length -= 1
                        pos = temp
                        break
                    if ch == "=":
                        break
            else:
                if ttype == "ws" or ch == "=":
                    pos -= tend - tstart
                    break
                if ch == "#":
                    pos -= 1
                    break
                length += tend - tstart
        return start, length, pos

    items, pos = {}, 0
    while True:  # lookup_addfiledata()
        start, length, pos = get_token(pos)
        if length <= 0:
            break
        if text[start] == "\n":
            continue
        name = text[start : start + length]
        got_eq, done, newline = False, False, False
        while True:
            vstart, vlength, pos = get_token(pos)
            if vlength <= 0:
                done = True
                break
            if text[vstart] == "\n":
                newline = True
                break
            if not got_eq and text[vstart] == "=":
                got_eq = True
                continue
            items[name] = obs_unescape(text[vstart : vstart + vlength])
            break
        if done:
            break
        if newline:
            continue
        while True:  # lookup_goto_nextline()
            s, l, pos = get_token(pos)
            if l <= 0:
                return items
            if text[s] == "\n":
                break
    return items


def read_locale(path, problems):
    """Strict read: returns (skeleton, {key: raw value}), skeleton = the file's lines with values left out."""
    data = path.read_bytes()
    name = path.name
    if data.startswith(b"\xef\xbb\xbf"):
        problems.append(f"{name}: starts with a byte order mark")
        data = data[3:]
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError as e:
        problems.append(f"{name}: not UTF-8 ({e})")
        return [], {}
    if "\r" in text:
        problems.append(f"{name}: has CR characters (use LF line ends)")
    if not text.endswith("\n"):
        problems.append(f"{name}: does not end with a newline")
    skeleton, values = [], {}
    for number, line in enumerate(text.split("\n")[:-1] if text.endswith("\n") else text.split("\n"), 1):
        if line == "":
            skeleton.append("")
            continue
        if line.startswith("#"):
            skeleton.append("#")
            continue
        m = LINE_RE.match(line)
        if not m:
            problems.append(f'{name}:{number}: not key="value": {line[:60]!r}')
            continue
        key, raw = m.groups()
        if key in values:
            problems.append(f"{name}:{number}: {key} appears twice")
        if raw == "":
            problems.append(f"{name}:{number}: {key} is empty (OBS stops reading the file at an empty value)")
        skeleton.append(key)
        values[key] = raw
    # The way OBS reads it must give the same strings (an unescaped quote inside a value would cut it short).
    seen = obs_read(text)
    for key, raw in values.items():
        want = obs_unescape(raw)
        if seen.get(key) != want:
            problems.append(f"{name}: OBS would read {key} as {seen.get(key)!r}, not {want!r}")
    for key in seen.keys() - values.keys():
        problems.append(f"{name}: OBS would read a key {key!r} that is not a line of its own")
    return skeleton, values


def check_text(where, text, problems, code_spans=False):
    """The rules for all text: no AI, NowCaption written as one word."""
    plain = text
    if code_spans:  # paths and commands (`nowcaption-obs`, URLs) are not running text
        plain = re.sub(r"`[^`]*`", " ", plain)
        plain = re.sub(r"\]\([^)]*\)", "]", plain)
        plain = re.sub(r"<[^>]*>", " ", plain)
    for m in AI_RE.finditer(plain):
        problems.append(f"{where}: mentions AI ({m.group(0)!r})")
    for m in NAME_RE.finditer(plain):
        if m.group(0) != "NowCaption":
            problems.append(f"{where}: the name is written {m.group(0)!r}, not NowCaption")


def check_locales(problems):
    base_skeleton, base = read_locale(LOCALE_DIR / "en-US.ini", problems)
    if not base:
        problems.append("en-US.ini: no strings")
        return 0
    count = 0
    for path in sorted(LOCALE_DIR.glob("*.ini")):
        code = path.stem
        if code not in OBS_LOCALES:
            problems.append(f"{path.name}: {code} is not one of OBS's locale codes, so OBS never loads it")
        count += 1
        if code == "en-US":
            for key, raw in base.items():
                check_text(f"en-US.ini {key}", obs_unescape(raw), problems)
            continue
        skeleton, values = read_locale(path, problems)
        missing = [k for k in base if k not in values]
        extra = [k for k in values if k not in base]
        if missing:
            problems.append(f"{path.name}: missing {', '.join(missing)}")
        if extra:
            problems.append(f"{path.name}: keys en-US does not have: {', '.join(extra)}")
        if not missing and not extra and skeleton != base_skeleton:
            problems.append(f"{path.name}: keys, blank lines or comments are not in en-US.ini's order")
        for key, raw in values.items():
            if key not in base:
                continue
            want = base[key]
            where = f"{path.name} {key}"
            if PRINTF_RE.findall(raw) != PRINTF_RE.findall(want):
                problems.append(f"{where}: placeholders {PRINTF_RE.findall(raw)} but en-US has {PRINTF_RE.findall(want)}")
            for esc in ("\\n", "\\t"):
                if raw.count(esc) != want.count(esc):
                    problems.append(f"{where}: {raw.count(esc)} {esc} but en-US has {want.count(esc)}")
            if (raw[:1].isspace(), raw[-1:].isspace()) != (want[:1].isspace(), want[-1:].isspace()):
                problems.append(f"{where}: leading/trailing space differs from en-US")
            for term in KEEP:
                if term in want and term not in raw:
                    problems.append(f"{where}: {term!r} must stay as it is")
            if key == "Filter.Name" and raw != want:
                problems.append(f"{where}: the filter's name stays {want!r}")
            check_text(where, obs_unescape(raw), problems)
    return count


def check_guides(problems):
    if not GUIDE_DIR.exists():
        return 0
    readme = README.read_text(encoding="utf-8")
    count = 0
    for code in GUIDES:
        path = GUIDE_DIR / f"{code}.md"
        if not path.exists():
            problems.append(f"docs/guide/{code}.md is missing")
            continue
        count += 1
        text = path.read_text(encoding="utf-8")
        first = text.lstrip().split("\n", 1)[0]
        if "(../../README.md)" not in first:
            problems.append(f"docs/guide/{code}.md: the first line must link back to ../../README.md")
        if f"(docs/guide/{code}.md)" not in readme:
            problems.append(f"README.md does not link to docs/guide/{code}.md")
        check_text(f"docs/guide/{code}.md", text, problems, code_spans=True)
    for path in sorted(GUIDE_DIR.glob("*.md")):
        if path.stem not in GUIDES:
            problems.append(f"{path.relative_to(ROOT)}: not one of the guides README.md links to")
    return count


def main():
    problems = []
    locales = check_locales(problems)
    guides = check_guides(problems)
    for p in problems:
        print("FAIL", p)
    print(f"{locales} locale files and {guides} guides checked: {'all pass' if not problems else f'{len(problems)} problems'}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
