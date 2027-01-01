#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""The headless test's scene collection (OBS 33's JSON): a Media Source playing the speech, with the NowCaption
filter on it writing into a Text (FreeType 2) source, and a NowCaption Captions source showing the same captions.

    python3 -I scene.py SPEECH.wav [LANGUAGE [OTHER_FILTER.json]] > Test.json

OTHER_FILTER.json: another plugin's audio filter ({"id": ..., "settings": ...}) put on the speech before NowCaption's,
so both work on the same sound (tests/obs-clash). $TEXT_FONT: the Text source's font (default Sans Serif, on Windows
Arial), such as one with the language's letters. $WORD_FIXES and $PROFANITY: the filter's word fixes (one a line)
and profanity filter ("mask", "hide", "remove"). $MUTE: run.sh's; with it, the Media Source plays on while it is not
on air, as a microphone does.

A grey background is behind them, so the caption source's dark box shows in screenshots. A second scene, Other, has the
background only.
"""
import json
import os
import sys

SPEECH, TEXT, CAPTIONS, SCENE, FILTER, BACKGROUND = (f'00000000-0000-4000-8000-00000000000{i}' for i in range(1, 7))
OTHER = '00000000-0000-4000-8000-000000000008'


def item(name, uuid, n, x, y):
    return {'name': name, 'source_uuid': uuid, 'visible': True, 'locked': False, 'rot': 0.0,
            'pos': {'x': x, 'y': y}, 'scale': {'x': 1.0, 'y': 1.0}, 'align': 5, 'bounds_type': 0,
            'bounds_align': 0, 'bounds': {'x': 0.0, 'y': 0.0}, 'crop_left': 0, 'crop_top': 0, 'crop_right': 0,
            'crop_bottom': 0, 'id': n, 'group_item_backup': False, 'private_settings': {}}


def source(name, uuid, sid, settings, **extra):
    return {'name': name, 'uuid': uuid, 'id': sid, 'versioned_id': extra.pop('versioned_id', sid),
            'settings': settings, 'mixers': 255, 'sync': 0, 'flags': 0, 'volume': 1.0, 'balance': 0.5,
            'enabled': True, 'muted': False, 'push-to-mute': False, 'push-to-talk': False,
            'monitoring_type': 0, 'private_settings': {}, **extra}


def scene(wav, language='en', text='ft2', other_filter=None, text_font=None):
    """The collection; text: 'ft2' for Text (FreeType 2), 'gdiplus' for Windows' Text (GDI+)."""
    nowcaption = {'name': 'NowCaption', 'uuid': FILTER, 'id': 'nowcaption_filter', 'versioned_id': 'nowcaption_filter',
                  'settings': {'language': language, 'text_source': 'Captions Text', 'text_lines': 2, 'text_chars': 48,
                               'text_clear_s': 0, 'write_srt': True, 'word_fixes': os.environ.get('WORD_FIXES', ''),
                               'profanity': os.environ.get('PROFANITY', 'off')}, 'enabled': True}
    collection = {
        'name': 'Test', 'current_scene': 'Scene', 'current_program_scene': 'Scene',
        'scene_order': [{'name': 'Scene'}, {'name': 'Other'}], 'groups': [], 'quick_transitions': [], 'transitions': [],
        'saved_projectors': [], 'current_transition': 'Fade', 'transition_duration': 300,
        'preview_locked': False, 'scaling_enabled': False, 'modules': {},
        'sources': [
            source('Scene', SCENE, 'scene', {'id_counter': 4, 'custom_size': False, 'items': [
                item('Background', BACKGROUND, 4, 0, 0),
                item('Speech', SPEECH, 1, 0, 0),
                item('Captions Text', TEXT, 2, 40, 40),
                item('NowCaption Captions', CAPTIONS, 3, 40, 480)]}),
            source('Other', OTHER, 'scene', {'id_counter': 1, 'custom_size': False, 'items': [
                item('Background', BACKGROUND, 1, 0, 0)]}),
            source('Background', BACKGROUND, 'color_source', {'color': 0xFF707070, 'width': 1280, 'height': 720},
                   versioned_id='color_source_v3'),
            source('Speech', SPEECH, 'ffmpeg_source', {'local_file': wav, 'is_local_file': True, 'looping': False,
                                                         'restart_on_activate': not os.environ.get('MUTE'),
                                                         'close_when_inactive': False},
                   filters=([{'name': 'Other plugin', 'uuid': '00000000-0000-4000-8000-000000000007', 'enabled': True,
                              'versioned_id': other_filter['id'], **other_filter}] if other_filter else []) + [nowcaption]),
            source('Captions Text', TEXT, 'text_ft2_source', {'text': '', 'font': {'face': text_font or 'Sans Serif', 'size': 40},
                                                              'outline': True}, versioned_id='text_ft2_source_v2')
            if text == 'ft2' else
            source('Captions Text', TEXT, 'text_gdiplus', {'text': '', 'font': {'face': text_font or 'Arial', 'size': 40},
                                                           'outline': True, 'outline_size': 2},
                   versioned_id='text_gdiplus_v3'),
            source('NowCaption Captions', CAPTIONS, 'nowcaption_captions',
                   {'audio_source': SPEECH, 'width': 1200, 'font': {'face': 'Sans Serif', 'style': 'Regular', 'size': 44},
                    'outline': 2, 'shadow': True, 'sample': False}),
        ],
    }
    return collection


def main():
    other = json.load(open(sys.argv[3], encoding='utf-8')) if len(sys.argv) > 3 else None
    print(json.dumps(scene(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else 'en', other_filter=other,
                           text_font=os.environ.get('TEXT_FONT')), indent=1))


if __name__ == '__main__':
    main()
