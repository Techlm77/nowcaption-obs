#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Every language, one after another, in OBS on Windows, for people to watch: a scene with a label naming the
language, a Media Source playing a few FLEURS sentences of it (monitoring off) with the NowCaption filter on it, and
a NowCaption Captions source showing what it hears; a hidden Text source gets the same captions so they can be read
back. For each language the filter switches language, the clip plays, and after it a screenshot of the scene (and
of the whole screen, with --vm) is saved with what the captions said.

    python3 -I tour.py scene SPEECH_DIR > Tour.json         SPEECH_DIR: the clips' folder inside Windows
    python3 -I tour.py run PORT PASSWORD OUT_DIR SPEECH_DIR LANGUAGE... [--vm VM.PY] [--seconds S]
LANGUAGE: en, or a pack's code. SPEECH_DIR/<language>.wav must exist; OUT_DIR gets windows-<language>.png,
desktop-<language>.png and tour.json.
"""
import importlib.util
import json
import subprocess
import sys
import time
import wave
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


scene_py = load('scene', ROOT / 'tests' / 'obs-headless' / 'scene.py')
obsws = load('obsws', HERE / 'obsws.py')

SPEECH, TEXT, CAPTIONS, SCENE, FILTER, BACKGROUND, LABEL = (f'00000000-0000-4000-8000-0000000001{i:02d}' for i in range(7))


def titles():
    out = {'en': 'English'}
    for p in json.loads((ROOT / 'data' / 'languages.json').read_text(encoding='utf-8'))['packs']:
        name, native = p['name'], p['native']
        if name.endswith(')') and ' (' in name:
            name = name[:name.index(' (')]
        out[p['language']] = name if native == name else f'{name} ({native})'
    return out


def scene(speech_dir):
    item, source = scene_py.item, scene_py.source
    hidden = item('Captions Text', TEXT, 4, 40, 20)
    hidden['visible'] = False
    nowcaption = {'name': 'NowCaption', 'uuid': FILTER, 'id': 'nowcaption_filter', 'versioned_id': 'nowcaption_filter',
                  'enabled': True, 'settings': {'language': 'en', 'text_source': 'Captions Text', 'text_lines': 3,
                                                'text_chars': 60, 'text_clear_s': 0, 'write_srt': False}}
    return {
        'name': 'Tour', 'current_scene': 'Scene', 'current_program_scene': 'Scene', 'scene_order': [{'name': 'Scene'}],
        'groups': [], 'quick_transitions': [], 'transitions': [], 'saved_projectors': [], 'current_transition': 'Fade',
        'transition_duration': 300, 'preview_locked': False, 'scaling_enabled': False, 'modules': {},
        'sources': [
            source('Scene', SCENE, 'scene', {'id_counter': 5, 'custom_size': False, 'items': [
                item('Background', BACKGROUND, 1, 0, 0), item('Speech', SPEECH, 2, 0, 0),
                item('Language', LABEL, 3, 40, 40), hidden, item('NowCaption Captions', CAPTIONS, 5, 40, 380)]}),
            source('Background', BACKGROUND, 'color_source', {'color': 0xFF4A4A4A, 'width': 1280, 'height': 720},
                   versioned_id='color_source_v3'),
            source('Speech', SPEECH, 'ffmpeg_source', {'local_file': f'{speech_dir}/en.wav', 'is_local_file': True,
                                                         'looping': False, 'restart_on_activate': True,
                                                         'close_when_inactive': False}, filters=[nowcaption]),
            source('Language', LABEL, 'text_gdiplus', {'text': 'English', 'font': {'face': 'Segoe UI', 'size': 56,
                                                                                    'style': 'Bold'}},
                   versioned_id='text_gdiplus_v3'),
            source('Captions Text', TEXT, 'text_gdiplus', {'text': '', 'font': {'face': 'Segoe UI', 'size': 24}},
                   versioned_id='text_gdiplus_v3'),
            source('NowCaption Captions', CAPTIONS, 'nowcaption_captions',
                   {'audio_source': SPEECH, 'width': 1200, 'rows': 3, 'hide_after': 0, 'sample': False, 'shadow': True,
                    'font': {'face': 'Segoe UI', 'style': 'Regular', 'size': 46}}),
        ],
    }


def wav_seconds(path):
    with wave.open(str(path)) as w:
        return w.getnframes() / w.getframerate()


def run(port, password, out, speech_dir, languages, vm=None, seconds=None, local_speech=None):
    out.mkdir(parents=True, exist_ok=True)
    names = titles()
    results = []
    for lang in languages:
        ws, _ = obsws.connect(port, password)
        obsws.request(ws, 'SetSourceFilterSettings', {'sourceName': 'Speech', 'filterName': 'NowCaption',
                                                      'filterSettings': {'language': lang}})
        obsws.request(ws, 'SetInputSettings', {'inputName': 'Language', 'inputSettings': {'text': names[lang]}})
        time.sleep(3)  # the filter loads the language's model
        obsws.request(ws, 'SetInputSettings', {'inputName': 'Speech',
                                               'inputSettings': {'local_file': f'{speech_dir}/{lang}.wav'}})
        obsws.request(ws, 'TriggerMediaInputAction', {'inputName': 'Speech',
                                                      'mediaAction': 'OBS_WEBSOCKET_MEDIA_INPUT_ACTION_RESTART'})
        wait = seconds or (wav_seconds(local_speech / f'{lang}.wav') + 1.5 if local_speech else 30)
        time.sleep(wait)
        shot = out / f'windows-{lang}.png'
        r = obsws.request(ws, 'GetSourceScreenshot', {'sourceName': 'Scene', 'imageFormat': 'png',
                                                      'imageWidth': 1280, 'imageHeight': 720})
        shot.write_bytes(obsws.base64.b64decode(r['imageData'].split(',', 1)[1]))
        text = obsws.request(ws, 'GetInputSettings', {'inputName': 'Captions Text'})['inputSettings'].get('text', '')
        if vm:
            subprocess.run([vm, 'screenshot', str(out / f'desktop-{lang}.png')], capture_output=True)
        results.append({'language': lang, 'title': names[lang], 'captions': text, 'screenshot': shot.name})
        print(f'{lang}: {text!r}', flush=True)
        ws.s.close()
    (out / 'tour.json').write_text(json.dumps(results, ensure_ascii=False, indent=1), encoding='utf-8')


def main():
    if sys.argv[1] == 'scene':
        print(json.dumps(scene(sys.argv[2]), indent=1))
        return
    args = sys.argv[2:]
    vm = seconds = local = None
    for flag in ('--vm', '--seconds', '--local-speech'):
        if flag in args:
            k = args.index(flag)
            value = args[k + 1]
            del args[k:k + 2]
            if flag == '--vm':
                vm = value
            elif flag == '--seconds':
                seconds = float(value)
            else:
                local = Path(value)
    run(int(args[0]), args[1], Path(args[2]), args[3], args[4:], vm, seconds, local)


if __name__ == '__main__':
    main()
