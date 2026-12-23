#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""NowCaption for OBS in the official OBS Studio on a CI runner (macOS, Windows or Ubuntu), the way a user runs it:
OBS's own settings folder gets a test profile and scene, English is fetched from where the plugin fetches it
(each file SHA-256 checked against src/packs/models.cpp), and OBS starts recording a Media Source playing
tests/data/speech-en.flac with the NowCaption filter on it. obs-websocket (on 127.0.0.1 only) is used to wait for
the speech to end, read the Text source, take a screenshot of the program and stop recording. Then the checks:
OBS loaded the plugin, the filter captioned in English, the Text source shows words, a .srt is beside the
recording and its words match the speech (word error rate), the recording exists.

    CI=true python3 smoke.py --obs OBS_EXECUTABLE --out OUT_DIR [--models-cache DIR] [--localvocal OBS_FOLDER]

--localvocal OBS_FOLDER: LocalVocal is unzipped in that OBS folder (Windows): its filter goes on the same speech,
and the check adds that both plugins worked and that OBS holds only one ONNX Runtime, LocalVocal's.
OUT_DIR gets obs-log.txt, the .srt, the recording, program.png, desktop.png (where the runner allows it),
text-source.txt and summary.md. Every wait has a time limit; OBS is closed (or killed) at the end.

Only for CI runners: it writes OBS's own settings folder, so it refuses to run without CI=true or when that folder
already has OBS settings in it.
"""
import argparse
import hashlib
import importlib.util
import json
import os
import re
import secrets
import shutil
import signal
import subprocess
import sys
import time
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
SPEECH = ROOT / 'tests' / 'data' / 'speech-en.flac'
REFS = ROOT / 'tests' / 'data' / 'speech-en.json'
PORT = 4455
MAX_WER = 20.0


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


obsws = load('obsws', ROOT / 'tests' / 'obs-windows' / 'obsws.py')
scene = load('scene', ROOT / 'tests' / 'obs-headless' / 'scene.py')
check_py = load('check', ROOT / 'tests' / 'obs-headless' / 'check.py')


def log(*args):
    print(time.strftime('%H:%M:%S'), *args, flush=True)


def config_dir():
    if sys.platform == 'darwin':
        return Path.home() / 'Library' / 'Application Support' / 'obs-studio'
    if sys.platform == 'win32':
        return Path(os.environ['APPDATA']) / 'obs-studio'
    return Path(os.environ.get('XDG_CONFIG_HOME', Path.home() / '.config')) / 'obs-studio'


def english_files():
    """(path, bytes, sha256) of English, and the base URL, from the plugin's own list."""
    src = (ROOT / 'src' / 'packs' / 'models.cpp').read_text(encoding='utf-8')
    base = re.search(r'ENGLISH_BASE_URL\s*=\s*"([^"]+)"', src).group(1)
    files = [(p, int(n), h) for p, n, h in re.findall(r'\{"([^"]+)",\s*(\d+),\s*"([0-9a-f]{64})"\}', src)]
    assert files and all(p.startswith(('english-v4/', 'english-punctuation/')) for p, _, _ in files), files
    return base, files


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def fetch_english(cache, models):
    base, files = english_files()
    for rel, size, want in files:
        dest = cache / rel
        if not (dest.exists() and dest.stat().st_size == size and sha256(dest) == want):
            dest.parent.mkdir(parents=True, exist_ok=True)
            req = urllib.request.Request(base + rel, headers={'User-Agent': 'nowcaption-obs-ci'})
            for attempt in range(3):
                try:
                    with urllib.request.urlopen(req, timeout=60) as r, open(dest, 'wb') as f:
                        shutil.copyfileobj(r, f, 1 << 20)
                    break
                except OSError as e:
                    log('download failed, again:', rel, e)
                    time.sleep(5 * (attempt + 1))
            got = sha256(dest)
            if got != want:
                sys.exit(f'{rel}: SHA-256 {got}, expected {want}')
        (models / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(dest, models / rel)
    log(f'English: {len(files)} files, SHA-256 checked')


def stage(cfg, rec, password, localvocal):
    """OBS settings: the test profile (x264 into rec), the scene, obs-websocket with a password."""
    for d in ('basic/profiles/Test', 'basic/scenes', 'plugin_config/obs-websocket'):
        (cfg / d).mkdir(parents=True, exist_ok=True)
    # FirstRun=true: OBS has "already run", so its auto-configuration wizard stays closed. macOS: the
    # permissions window (screen, camera, microphone) counts as shown. InfoIncrement: no "what's new" window.
    ini = ('[General]\nFirstRun=true\nEnableAutoUpdates=false\nConfirmOnExit=false\n'
           'MacOSPermissionsDialogLastShown=99\nInfoIncrement=999999\n'
           '[Basic]\nProfile=Test\nProfileDir=Test\nSceneCollection=Test\nSceneCollectionFile=Test\n'
           'ConfigOnNewProfile=false\n'
           '[BasicWindow]\nWarnBeforeStartingStream=false\nWarnBeforeStoppingStream=false\n'
           'WarnBeforeStoppingRecord=false\nSysTrayEnabled=false\n')
    for name in ('global.ini', 'user.ini'):
        (cfg / name).write_text(ini, encoding='utf-8')
    (cfg / 'basic/profiles/Test/basic.ini').write_text(
        '[General]\nName=Test\n[Video]\nBaseCX=1280\nBaseCY=720\nOutputCX=1280\nOutputCY=720\nFPSType=0\n'
        'FPSCommon=30\n[Audio]\nSampleRate=48000\nChannelSetup=Stereo\n[Output]\nMode=Simple\n'
        f'[SimpleOutput]\nFilePath={rec.as_posix()}\nRecFormat2=mkv\nRecQuality=Stream\nStreamEncoder=x264\n'
        'RecEncoder=x264\nVBitrate=1500\nABitrate=128\n', encoding='utf-8')
    other = None
    if localvocal:
        model = (Path(localvocal) / 'data/obs-plugins/obs-localvocal/models/ggml-model-whisper-tiny-en'
                 / 'ggml-model-whisper-tiny.en.bin')
        other = {'id': 'transcription_filter_audio_filter',
                 'settings': {'whisper_model_path': '!!!external!!!', 'whisper_model_path_external': model.as_posix(),
                              'subtitle_sources': 'none_no_output', 'log_words': True,
                              'whisper_language_select': 'en'}}
    text = 'gdiplus' if sys.platform == 'win32' else 'ft2'
    (cfg / 'basic/scenes/Test.json').write_text(
        json.dumps(scene.scene(SPEECH.as_posix(), 'en', text, other), indent=1), encoding='utf-8')
    (cfg / 'plugin_config/obs-websocket/config.json').write_text(json.dumps(
        {'alerts_enabled': False, 'auth_required': True, 'first_load': False, 'server_enabled': True,
         'server_password': password, 'server_port': PORT}), encoding='utf-8')


def desktop_screenshot(out):
    """The whole screen, where the runner lets a program take it (macOS asks for Screen Recording)."""
    try:
        if sys.platform == 'darwin':
            subprocess.run(['screencapture', '-x', str(out)], timeout=30, check=False)
        elif sys.platform == 'win32':
            ps = ('Add-Type -AssemblyName System.Windows.Forms,System.Drawing; '
                  '$b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; '
                  '$i = New-Object System.Drawing.Bitmap $b.Width, $b.Height; '
                  '[System.Drawing.Graphics]::FromImage($i).CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); '
                  f"$i.Save('{out}')")
            subprocess.run(['powershell', '-NoProfile', '-Command', ps], timeout=30, check=False)
        elif shutil.which('import'):
            subprocess.run(['import', '-window', 'root', str(out)], timeout=30, check=False)
    except (OSError, subprocess.SubprocessError) as e:
        log('no desktop screenshot:', e)


def loaded_onnxruntime(pid):
    """The ONNX Runtime files OBS holds (Windows: its modules)."""
    if sys.platform != 'win32':
        return None
    ps = (f'(Get-Process -Id {pid}).Modules | Where-Object {{ $_.ModuleName -match "onnx|sherpa" }} | '
          'ForEach-Object { $_.FileName }')
    r = subprocess.run(['powershell', '-NoProfile', '-Command', ps], capture_output=True, text=True, timeout=60)
    return [l.strip() for l in r.stdout.splitlines() if l.strip()]


def close(proc):
    if proc.poll() is not None:
        return proc.returncode
    if sys.platform == 'win32':
        subprocess.run(['taskkill', '/PID', str(proc.pid)], capture_output=True, timeout=30)
    else:
        proc.send_signal(signal.SIGTERM)
    try:
        return proc.wait(timeout=45)
    except subprocess.TimeoutExpired:
        log('OBS did not close in 45 s: killed')
        proc.kill()
        proc.wait(timeout=30)
        return 'killed'


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--obs', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--models-cache', default=str(Path.home() / 'nc-models'))
    ap.add_argument('--localvocal')
    args = ap.parse_args()
    if os.environ.get('CI') != 'true':
        sys.exit('Only for CI runners (CI=true): this writes OBS\'s own settings folder.')
    cfg = config_dir()
    if (cfg / 'global.ini').exists() or (cfg / 'basic').exists():
        sys.exit(f'{cfg} already has OBS settings: not touching them.')
    out = Path(args.out).resolve()
    rec = out / 'rec'
    rec.mkdir(parents=True, exist_ok=True)
    password = secrets.token_urlsafe(18)

    fetch_english(Path(args.models_cache), cfg / 'plugin_config' / 'nowcaption-obs' / 'models')
    stage(cfg, rec, password, args.localvocal)
    obs = Path(args.obs)
    cmd = [str(obs), '--startrecording', '--multi', '--collection', 'Test', '--profile', 'Test', '--scene', 'Scene',
           '--disable-shutdown-check', '--disable-missing-files-check', '--disable-updater']
    log('starting', ' '.join(cmd))
    stdout = open(out / 'obs-stdout.txt', 'wb')
    # Windows' OBS finds its own files from its folder; elsewhere the folder does not matter.
    proc = subprocess.Popen(cmd, cwd=obs.parent if obs.parent != Path('.') else None, stdout=stdout,
                            stderr=subprocess.STDOUT)
    results, modules = {}, None
    try:
        ws, version = None, None
        end = time.time() + 180
        while ws is None:
            if proc.poll() is not None:
                raise RuntimeError(f'OBS ended before obs-websocket answered (exit {proc.returncode})')
            try:
                ws, version = obsws.connect(PORT, password)
            except (OSError, ConnectionError, AssertionError, ValueError):
                if time.time() > end:
                    raise RuntimeError('obs-websocket did not answer in 180 s')
                time.sleep(2)
        # obs-websocket answers before OBS has loaded its scenes: "not ready" until then
        while True:
            try:
                obs_version = obsws.request(ws, 'GetVersion')['obsVersion']
                break
            except RuntimeError as e:
                if 'not ready' not in str(e).lower() or time.time() > end:
                    raise
                time.sleep(2)
        log(f'OBS {obs_version}, obs-websocket {version}')
        # The speech is 46 s; it is done when the Media Source says it ended.
        end, state = time.time() + 150, ''
        while time.time() < end:
            state = obsws.request(ws, 'GetMediaInputStatus', {'inputName': 'Speech'}).get('mediaState', '')
            if state == 'OBS_MEDIA_STATE_ENDED':
                break
            time.sleep(2)
        log('media:', state)
        time.sleep(5)  # the last words, after the speech
        recording = obsws.request(ws, 'GetRecordStatus')
        log('recording:', recording.get('outputActive'), recording.get('outputTimecode'))
        text = obsws.request(ws, 'GetInputSettings', {'inputName': 'Captions Text'})['inputSettings'].get('text', '')
        (out / 'text-source.txt').write_text(text, encoding='utf-8')
        shot = obsws.request(ws, 'GetSourceScreenshot', {'sourceName': 'Scene', 'imageFormat': 'png',
                                                         'imageWidth': 1280, 'imageHeight': 720})
        import base64
        (out / 'program.png').write_bytes(base64.b64decode(shot['imageData'].split(',', 1)[1]))
        desktop_screenshot(out / 'desktop.png')
        if args.localvocal:
            modules = loaded_onnxruntime(proc.pid)
        if recording.get('outputActive'):
            log('stopped:', obsws.request(ws, 'StopRecord').get('outputPath', ''))
        end = time.time() + 30
        while time.time() < end and not list(rec.glob('*.srt')):
            time.sleep(1)
        results['obs'] = obs_version
        ws.s.close()  # an open client makes obs-websocket wait at shutdown
    except Exception as e:  # noqa: BLE001 - whatever went wrong, the log and the checks still get collected
        log('FAILED while OBS ran:', e)
        results['error'] = str(e)
        desktop_screenshot(out / 'desktop.png')
    finally:
        results['exit'] = close(proc)
        stdout.close()
    logs = sorted((cfg / 'logs').glob('*.txt'), key=lambda p: p.stat().st_mtime) if (cfg / 'logs').exists() else []
    if logs:
        shutil.copyfile(logs[-1], out / 'obs-log.txt')
    for crash in (cfg / 'crashes').glob('*') if (cfg / 'crashes').exists() else []:
        shutil.copyfile(crash, out / crash.name)
    sys.exit(report(out, rec, results, modules, args.localvocal))


def report(out, rec, results, modules, localvocal):
    logtext = (out / 'obs-log.txt').read_text(errors='replace') if (out / 'obs-log.txt').exists() else ''
    refs = json.loads(REFS.read_text(encoding='utf-8'))
    rows, ok = [], True

    def check(cond, what):
        nonlocal ok
        rows.append(('PASS' if cond else 'FAIL', what))
        ok = ok and bool(cond)

    loaded = re.search(r'\[nowcaption\] NowCaption for OBS \S+ loaded \(sherpa-onnx [^)]+\)', logtext)
    check(loaded, f"OBS {results.get('obs', '?')} loaded the plugin: `{loaded.group(0) if loaded else 'no line'}`")
    check("'NowCaption': captioning in English" in logtext, 'the filter captioned in English')
    text = (out / 'text-source.txt').read_text(encoding='utf-8') if (out / 'text-source.txt').exists() else ''
    check(len(check_py.words(text)) >= 3, f'the Text source shows captions: {text!r}')
    srts = sorted(rec.glob('*.srt'))
    check(srts, f'a subtitle file beside the recording: {[s.name for s in srts]}')
    if srts:
        shutil.copyfile(srts[0], out / srts[0].name)
        cues = [c for c in srts[0].read_text(encoding='utf-8').replace('\r', '').strip().split('\n\n') if c.strip()]
        hyp = check_py.words(' '.join(' '.join(c.split('\n')[2:]) for c in cues))
        ref = check_py.words(' '.join(refs))
        wer = 100 * check_py.edits(ref, hyp) / max(1, len(ref))
        check(len(cues) >= 3 and wer <= MAX_WER,
              f'its {len(cues)} cues have the speech\'s words: {wer:.1f}% word error rate ({len(ref)} words; '
              f'at most {MAX_WER:.0f}%)')
    recs = [p for p in rec.glob('*.mkv') if p.stat().st_size > 100_000]
    check(recs, f'the recording: {[f"{p.name} {p.stat().st_size // 1024} KB" for p in recs]}')
    for p in recs:
        shutil.move(str(p), out / p.name)
    check('error' not in results, f"OBS ran to the end{': ' + results['error'] if 'error' in results else ''}")
    crashes = [p.name for p in out.glob('Crash*')]
    check(not crashes, f'no crash report{": " + ", ".join(crashes) if crashes else ""}')
    if localvocal:
        heard = len(re.findall(r'\[obs-localvocal\] \[[0-9:.]+ -->', logtext))
        check('[obs-localvocal] plugin loaded successfully' in logtext and heard > 0,
              f'LocalVocal loaded and transcribed the same speech ({heard} lines)')
        if modules is not None:
            ort = [m for m in modules if 'onnxruntime' in m.lower() and 'providers' not in m.lower()]
            check(len(ort) == 1 and 'obs-plugins' in ort[0].replace('\\', '/').lower()
                  and not any('sherpa' in m.lower() or 'nowcaption' in m.lower() for m in modules),
                  f'OBS holds one ONNX Runtime, LocalVocal\'s: {modules}')
    errors = [l for l in logtext.splitlines() if 'nowcaption' in l.lower() and ('error' in l.lower() or 'warn' in l.lower())]
    lines = ['| | |', '|---|---|'] + [f'| {s} | {w} |' for s, w in rows]
    lines += ['', f"OBS closed: {results.get('exit')}"] + [f'    {l}' for l in errors[:10]]
    summary = '\n'.join(lines) + '\n'
    (out / 'summary.md').write_text(summary, encoding='utf-8')
    if os.environ.get('GITHUB_STEP_SUMMARY'):
        with open(os.environ['GITHUB_STEP_SUMMARY'], 'a', encoding='utf-8') as f:
            f.write(f'### NowCaption in OBS ({sys.platform}{", with LocalVocal" if localvocal else ""})\n\n{summary}\n')
    print(summary)
    return 0 if ok else 1


if __name__ == '__main__':
    main()
