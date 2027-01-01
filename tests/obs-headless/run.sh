#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# NowCaption for OBS in a real OBS, headless and sealed off from the desktop: a fresh OBS profile in a
# temporary folder (its own HOME and XDG folders), its own X server (Xvfb, software OpenGL), a private D-Bus
# with nothing on it, no network at all (a network namespace), and no sound server (PULSE_SERVER points
# nowhere: OBS mixes the Media Source's sound itself, with monitoring off), and no graphics card (in its own
# mount namespace /dev/dri is empty and /dev/kfd is /dev/null, and no Vulkan or OpenCL driver is listed: OpenGL
# and any plugin's GPU code see only the CPU). Nothing reaches the user's OBS, screen, speakers, graphics card
# or settings.
#
#   tests/obs-headless/run.sh RUNDIR SPEECH.wav REFS.json MODELS_DIR OUT_DIR [SECONDS [LANGUAGE PACK_FOLDER]]
# RUNDIR: the build's rundir (nowcaption-obs.so, sherpa-onnx's libraries, nowcaption-obs/ data) and
# nowcaption-test-driver.so beside it. MODELS_DIR: english-v4/ and english-punctuation/ (used read-only).
# The scene: a Media Source playing SPEECH.wav with the NowCaption filter on it, a Text (FreeType 2) source the
# filter writes into, and a NowCaption Captions source. tests/obs-headless/test-driver.cpp records for SECONDS,
# takes screenshots, and saves what the Text source shows. Results go to OUT_DIR; check.py scores them.
# For tests/obs-clash: FIRST_PLUGIN=folder (a plugin in the user layout, folder/bin/64bit/NAME.so + folder/data) is
# loaded before every other plugin (OBS_PLUGINS_PATH is searched first), EXTRA_LIBS=folder is put on
# LD_LIBRARY_PATH, OTHER_FILTER=file.json puts that plugin's filter on the speech too (scene.py), and
# OUT_DIR/loaded-libraries.txt lists the ONNX Runtime and sherpa-onnx files OBS has mapped. TEXT_FONT=face: the Text
# source's font; WORD_FIXES, PROFANITY: the filter's word fixes and profanity filter (scene.py).
# MUTE=WAY:FROM-TO,...: the speech muted, turned down, held silent or not on air for a while, or on air in a second
# canvas only, where it is still captioned (test-driver.cpp lists the ways);
# MUTED_REFS=file.json: what is said then, in the form of REFS.json, which holds the rest: check.py fails if any of it
# was captioned.
set -eu
rundir=$(realpath "$1") wav=$(realpath "$2") refs=$(realpath "$3") models=$(realpath "$4") out=$5 seconds=${6:-40}
language=${7:-en} pack=${8:-}
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$out"
out=$(realpath "$out")
T=$(mktemp -d "${TMPDIR:-/tmp}/nc-obs-XXXXXX")
cfg=$T/config/obs-studio
mkdir -p "$cfg/basic/profiles/Test" "$cfg/basic/scenes" "$T/rec" "$T/data" "$T/cache" "$T/run"
chmod 700 "$T/run"

# the plugin and the test driver, as a user installs plugins
p=$cfg/plugins/nowcaption-obs
mkdir -p "$p/bin/64bit" "$p/data" "$cfg/plugins/nowcaption-test-driver/bin/64bit"
cp "$rundir/nowcaption-obs.so" "$p/bin/64bit/"
for lib in "$rundir"/lib*.so; do [ -e "$lib" ] && cp "$lib" "$p/bin/64bit/"; done  # a build with SHERPA_ONNX_STATIC off
cp -r "$rundir/nowcaption-obs/." "$p/data/"
cp "$rundir/nowcaption-test-driver.so" "$cfg/plugins/nowcaption-test-driver/bin/64bit/"
# English, already downloaded
mkdir -p "$cfg/plugin_config/nowcaption-obs/models"
ln -s "$models/english-v4" "$models/english-punctuation" "$cfg/plugin_config/nowcaption-obs/models/"
[ -n "$pack" ] && ln -s "$(realpath "$pack")" "$cfg/plugin_config/nowcaption-obs/models/"

# FirstRun=true: OBS has "already run", so its auto-configuration wizard stays closed
for ini in global.ini user.ini; do
    cat > "$cfg/$ini" <<INI
[General]
FirstRun=true
EnableAutoUpdates=false
ConfirmOnExit=false
[Basic]
Profile=Test
ProfileDir=Test
SceneCollection=Test
SceneCollectionFile=Test
ConfigOnNewProfile=false
[BasicWindow]
WarnBeforeStartingStream=false
WarnBeforeStoppingStream=false
WarnBeforeStoppingRecord=false
SysTrayEnabled=false
INI
done
cat > "$cfg/basic/profiles/Test/basic.ini" <<INI
[General]
Name=Test
[Video]
BaseCX=1280
BaseCY=720
OutputCX=1280
OutputCY=720
FPSType=0
FPSCommon=30
[Audio]
SampleRate=48000
ChannelSetup=Stereo
[Output]
Mode=Simple
[SimpleOutput]
FilePath=$T/rec
RecFormat2=mkv
RecQuality=Stream
StreamEncoder=x264
RecEncoder=x264
VBitrate=1500
ABitrate=128
INI
python3 -I "$here/scene.py" "$wav" "$language" ${OTHER_FILTER:+"$OTHER_FILTER"} > "$cfg/basic/scenes/Test.json"

first=() libs=()
if [ -n "${FIRST_PLUGIN:-}" ]; then
    # OBS 33 searches OBS_PLUGINS_PATH before every other plugin folder, for NAME/NAME.so and NAME/data
    fp=$(realpath "$FIRST_PLUGIN") name=$(basename "$FIRST_PLUGIN")
    mkdir -p "$T/first/$name"
    for f in "$fp/bin/64bit"/*; do ln -s "$f" "$T/first/$name/"; done  # NAME.so and the libraries beside it
    ln -s "$fp/data" "$T/first/$name/data"
    first=(OBS_PLUGINS_PATH="$T/first")
fi
[ -n "${EXTRA_LIBS:-}" ] && libs=(LD_LIBRARY_PATH="$(realpath "$EXTRA_LIBS")")

# An abstract socket: it belongs to the run's own network namespace, so nothing outside can reach it (and a
# socket path in a long folder name would be too long for Unix sockets).
cat > "$T/bus.conf" <<CONF
<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig><type>session</type><listen>unix:abstract=/nc-obs-test-$$</listen><auth>EXTERNAL</auth>
<policy context="default"><allow send_destination="*" eavesdrop="true"/><allow eavesdrop="true"/><allow own="*"/></policy></busconfig>
CONF

echo "OBS: profile in $T, recording ${seconds} s"
env -i HOME="$T" PATH=/usr/bin:/bin LANG=C.UTF-8 XDG_CONFIG_HOME="$T/config" XDG_DATA_HOME="$T/data" \
    XDG_CACHE_HOME="$T/cache" XDG_RUNTIME_DIR="$T/run" PULSE_SERVER="unix:$T/no-sound-server" \
    LIBGL_ALWAYS_SOFTWARE=1 VK_DRIVER_FILES="$T/none.json" VK_ICD_FILENAMES="$T/none.json" OCL_ICD_VENDORS="$T/run" \
    QT_QPA_PLATFORM=xcb NOWCAPTION_TEST_OUT="$out" NOWCAPTION_TEST_RECORD_S="$seconds" \
    NOWCAPTION_TEST_MUTE="${MUTE:-}" \
    "${first[@]}" "${libs[@]}" \
    unshare --user --map-root-user --net --mount \
    sh -c 'u=$1 g=$2; shift 2; mount -t tmpfs -o ro none /dev/dri || exit 1
           [ ! -e /dev/kfd ] || mount --bind /dev/null /dev/kfd || exit 1
           exec unshare --user --map-user=$u --map-group=$g "$@"' \
    sh "$(id -u)" "$(id -g)" \
    dbus-run-session --config-file="$T/bus.conf" -- \
    xvfb-run -a -s "-screen 0 1600x1000x24 -nolisten tcp" \
    sh -c 'obs --startrecording --multi --collection Test --profile Test --scene Scene --disable-shutdown-check --disable-missing-files-check & echo $! > "$0/obs.pid"; wait' "$T" \
    > "$T/obs-stdout.log" 2>&1 &
job=$!
for _ in $(seq 1 $((seconds + 90))); do
    [ -f "$out/done" ] && break
    kill -0 $job 2>/dev/null || break
    sleep 1
done
if [ -f "$T/obs.pid" ]; then  # while OBS still runs: which ONNX Runtime and sherpa-onnx files it has mapped
    awk '$6 ~ /onnxruntime|sherpa/ {print $6}' "/proc/$(cat "$T/obs.pid")/maps" 2>/dev/null | sort -u \
        | sed "s|$T|<profile>|" > "$out/loaded-libraries.txt" || true
    kill -TERM "$(cat "$T/obs.pid")" 2>/dev/null || true
fi
for _ in $(seq 1 30); do kill -0 $job 2>/dev/null || break; sleep 1; done
kill -0 $job 2>/dev/null && { [ -f "$T/obs.pid" ] && kill -KILL "$(cat "$T/obs.pid")" 2>/dev/null; }
wait $job 2>/dev/null || true

cp "$T"/config/obs-studio/logs/*.txt "$out/obs-log.txt" 2>/dev/null || true
cp "$T/obs-stdout.log" "$out/" 2>/dev/null || true
cp "$T"/rec/*.srt "$T"/rec/*.png "$out/" 2>/dev/null || true
cp "$cfg/basic/scenes/Test.json" "$out/scene-after.json" 2>/dev/null || true
rec=$(ls "$T"/rec/*.mkv 2>/dev/null | head -1)
if [ -n "$rec" ]; then
    cp "$rec" "$out/recording.mkv"
    ffmpeg -nostdin -loglevel error -y -ss "$(echo "$seconds * 0.7" | bc)" -i "$rec" -frames:v 1 "$out/frame.png" || true
fi
rm -rf "$T"
python3 -I "$here/check.py" "$out" "$refs" "$language" ${MUTED_REFS:+"$MUTED_REFS"}
