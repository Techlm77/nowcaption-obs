#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""The portable OBS configuration for the Windows test (run.sh): a profile that records with x264 into REC_DIR,
the headless test's scene (tests/obs-headless/scene.py, with Windows' Text (GDI+) source), and obs-websocket on
127.0.0.1-reachable port 4455 with a password. It goes in the portable OBS folder as config/.

    python3 -I stage.py OUT_DIR PASSWORD SPEECH_PATH REC_DIR [LANGUAGE [OTHER_FILTER.json]]
SPEECH_PATH and REC_DIR are the paths inside Windows (C:/test/speech.wav, C:/test/rec). OTHER_FILTER.json: another
plugin's filter on the speech too (tests/obs-headless/scene.py).
"""
import importlib.util
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main():
    out, password, speech, rec = Path(sys.argv[1]), sys.argv[2], sys.argv[3], sys.argv[4]
    language = sys.argv[5] if len(sys.argv) > 5 else 'en'
    other = json.loads(Path(sys.argv[6]).read_text(encoding='utf-8')) if len(sys.argv) > 6 else None
    spec = importlib.util.spec_from_file_location('scene', HERE.parent / 'obs-headless' / 'scene.py')
    scene = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(scene)
    cfg = out / 'config' / 'obs-studio'
    for d in ('basic/profiles/Test', 'basic/scenes', 'plugin_config/obs-websocket'):
        (cfg / d).mkdir(parents=True, exist_ok=True)
    ini = ('[General]\nFirstRun=true\nEnableAutoUpdates=false\nConfirmOnExit=false\n'
           '[Basic]\nProfile=Test\nProfileDir=Test\nSceneCollection=Test\nSceneCollectionFile=Test\nConfigOnNewProfile=false\n'
           '[BasicWindow]\nWarnBeforeStartingStream=false\nWarnBeforeStoppingStream=false\nWarnBeforeStoppingRecord=false\n'
           'SysTrayEnabled=false\n')
    for name in ('global.ini', 'user.ini'):
        (cfg / name).write_text(ini, encoding='utf-8')
    (cfg / 'basic/profiles/Test/basic.ini').write_text(
        '[General]\nName=Test\n[Video]\nBaseCX=1280\nBaseCY=720\nOutputCX=1280\nOutputCY=720\nFPSType=0\nFPSCommon=30\n'
        '[Audio]\nSampleRate=48000\nChannelSetup=Stereo\n[Output]\nMode=Simple\n'
        f'[SimpleOutput]\nFilePath={rec}\nRecFormat2=mkv\nRecQuality=Stream\nStreamEncoder=x264\nRecEncoder=x264\n'
        'VBitrate=1500\nABitrate=128\n', encoding='utf-8')
    (cfg / 'basic/scenes/Test.json').write_text(json.dumps(scene.scene(speech, language, 'gdiplus', other), indent=1),
                                                encoding='utf-8')
    (cfg / 'plugin_config/obs-websocket/config.json').write_text(json.dumps(
        {'alerts_enabled': False, 'auth_required': True, 'first_load': False, 'server_enabled': True,
         'server_password': password, 'server_port': 4455}), encoding='utf-8')
    print('staged', out)


if __name__ == '__main__':
    main()
