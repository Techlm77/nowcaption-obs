#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Two ONNX Runtimes in one OBS on Linux: LocalVocal 0.6.2 (its official build, which brings its own ONNX Runtime
# 1.20.1 as a shared library) is loaded before every other plugin, then NowCaption for OBS (sherpa-onnx and ONNX
# Runtime 1.28.2 linked into nowcaption-obs.so, their symbols kept private). Both must load, NowCaption must caption
# the speech as well as it does alone, and the only ONNX Runtime file OBS has mapped must be LocalVocal's: no
# second copy for NowCaption, and nothing of NowCaption's for LocalVocal to pick up.
# The run itself is tests/obs-headless/run.sh: sealed off from the desktop, no network, no sound.
#
#   tests/obs-clash/run-linux.sh RUNDIR SPEECH.wav REFS.json MODELS_DIR OUT_DIR [LOCALVOCAL_DIR]
# LOCALVOCAL_DIR: where fetch-localvocal-linux.sh puts LocalVocal (fetched once; default ~/.cache/nowcaption-obs-tests).
set -eu
here=$(cd "$(dirname "$0")" && pwd)
rundir=$1 wav=$2 refs=$3 models=$4 out=$5
lv=${6:-${XDG_CACHE_HOME:-$HOME/.cache}/nowcaption-obs-tests/localvocal}
[ -f "$lv/obs-localvocal/bin/64bit/obs-localvocal.so" ] || "$here/fetch-localvocal-linux.sh" "$lv"
libs=()
[ -d "$lv/ubuntu-22.04-libs" ] && libs=(EXTRA_LIBS="$lv/ubuntu-22.04-libs")
# LocalVocal's own filter on the same speech, with the Whisper model it ships (no download), writing what it hears
# to OBS's log: both plugins run their ONNX Runtime at the same time.
mkdir -p "$out"
cat > "$out/localvocal-filter.json" <<JSON
{"id": "transcription_filter_audio_filter", "settings": {"whisper_model_path": "!!!external!!!",
 "whisper_model_path_external": "$(realpath "$lv")/obs-localvocal/data/models/ggml-model-whisper-tiny-en/ggml-model-whisper-tiny.en.bin",
 "subtitle_sources": "none_no_output", "log_words": true, "whisper_language_select": "en"}}
JSON
status=0
env FIRST_PLUGIN="$lv/obs-localvocal" OTHER_FILTER="$out/localvocal-filter.json" "${libs[@]}" "$here/../obs-headless/run.sh" "$rundir" "$wav" "$refs" "$models" "$out" 75 \
    || status=1

log=$out/obs-log.txt
check() { if eval "$2"; then echo "PASS  $1"; else echo "FAIL  $1"; status=1; fi; }
lv_line=$(grep -n -m1 "\[obs-localvocal\]\|\[localvocal\]" "$log" | cut -d: -f1 || true)
nc_line=$(grep -n -m1 "\[nowcaption\] NowCaption for OBS .* loaded" "$log" | cut -d: -f1 || true)
check "LocalVocal loaded (log line $lv_line)" '[ -n "$lv_line" ] && grep -qE "^[0-9:.]+: +obs-localvocal\.so$" "$log"'
check "NowCaption loaded (log line $nc_line)" '[ -n "$nc_line" ]'
heard=$(grep -cE "\[obs-localvocal\] \[[0-9:.]+ -->" "$log" || true)
check "LocalVocal transcribed the same speech at the same time ($heard lines in the log)" '[ "$heard" -gt 0 ]'
check "LocalVocal loaded first" '[ -n "$lv_line" ] && [ -n "$nc_line" ] && [ "$lv_line" -lt "$nc_line" ]'
check "nowcaption-obs.so exports no ONNX Runtime or sherpa-onnx symbol" \
    '! nm -D --defined-only "$rundir/nowcaption-obs.so" | grep -qiE " (Ort|sherpa|onnx)"'
maps=$out/loaded-libraries.txt
check "OBS has LocalVocal's ONNX Runtime mapped" 'grep -q "obs-localvocal/libonnxruntime.so.1.20.1$" "$maps"'
check "and no other ONNX Runtime or sherpa-onnx file" '! grep -v "obs-localvocal/libonnxruntime" "$maps" | grep -q .'
echo "Mapped:"; sed 's/^/  /' "$maps"
exit $status
