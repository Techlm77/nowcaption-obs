# SPDX-License-Identifier: GPL-2.0-or-later
"""Japanese text as its error rate is counted: by characters, in the form the Japanese pack's own test results use
(its README: "character error rate"). NFKC (full-width letters and digits become ASCII, half-width katakana
full-width), Latin letters in lower case, digits written as kanji numerals (2024 -> 二千二十四, 3.5 -> 三点五), and
everything that is not a kanji, a kana or a Latin letter left out: marks, spaces and brackets count for nothing.
々, 〆 and ヶ count as kanji, the prolonged-sound mark ー as a kana. The same word in kanji or in kana (出来る and
できる) is not made the same, so rates against human text read higher than the recognition is.

    from japanese_text import units, is_japanese
"""
import re
import unicodedata

JA = '㐀-䶿一-鿿々〆ヶぁ-ゖゝゞァ-ヺーヽヾ'
KANA = re.compile('[ぁ-ゖァ-ヺ]')
_D = '〇一二三四五六七八九'


def is_japanese(text):
    """Whether text has kana in it (Chinese has none)."""
    return KANA.search(text or '') is not None


def _group(n):
    """0 <= n < 10000 in kanji: 千二百三十四 (no 一 before 千, 百 or 十)."""
    out = ''
    for unit, name in ((1000, '千'), (100, '百'), (10, '十')):
        d, n = divmod(n, unit)
        if d:
            out += ('' if d == 1 else _D[d]) + name
    return out + (_D[n] if n else '')


def kanji_number(digits):
    """A run of digits in kanji numerals: by place up to 10^16, digit by digit if longer or starting with 0."""
    if len(digits) > 16 or (len(digits) > 1 and digits[0] == '0'):
        return ''.join(_D[int(c)] for c in digits)
    n = int(digits)
    if n == 0:
        return '〇'
    out = ''
    for unit, name in ((10**12, '兆'), (10**8, '億'), (10**4, '万')):
        d, n = divmod(n, unit)
        if d:
            out += _group(d) + name
    return out + _group(n)


def units(text):
    """The characters of text that are counted, in order."""
    t = unicodedata.normalize('NFKC', text or '').lower()
    t = re.sub(r'(?<=[0-9]),(?=[0-9]{3})', '', t)  # 1,000 -> 1000
    t = re.sub(r'(?<=[0-9])\.(?=[0-9])', '点', t)  # 3.5 -> 3点5
    t = re.sub(r'[0-9]+', lambda m: kanji_number(m.group(0)), t)
    t = t.replace('零', '〇')
    return list(re.sub(f'[^{JA}〇a-z]', '', t))
