#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# The plugin's engine against the desktop app's on test sets: for each set, the Python engine (reference.py)
# and the C++ engine (nowcaption-cli run) on the real models, compared (compare.py); and the app's Captioner
# recorded (replay_record.py) and replayed through the port (nowcaption-cli replay).
#
#   tests/run-comparison.sh BUILD_DIR SETS_DIR OUT_DIR SET:LANGUAGE[:PACK_FOLDER] ...
# Environment: PYTHON (with the app's requirements, sherpa-onnx 2.0.1), NOWCAPTION_MODELS (the app's English
# models), NOWCAPTION_SRC (the app's src), EN_MODELS (english-v4/ and english-punctuation/ for the plugin),
# WORDS (optional: word fixes in the app's words.json form, used by both).
set -u
build=$1 sets=$2 out=$3
shift 3
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$out"
for spec in "$@"; do
    IFS=: read -r set lang pack <<< "$spec"
    if [ -n "${pack:-}" ]; then py_args=(--pack "$pack"); cpp_args=(--pack "$pack"); else py_args=(); cpp_args=(--models "$EN_MODELS"); fi
    if [ -n "${WORDS:-}" ]; then py_args+=(--words "$WORDS"); cpp_args+=(--words "$WORDS"); fi
    echo "== $set ($lang)"
    "$PYTHON" -I "$here/reference.py" "$sets/$set" "$lang" "$out/$set-py.json" "${py_args[@]}" | tail -1
    "$build/nowcaption-cli" run "$sets/$set" "$out/$set-cpp.json" "${cpp_args[@]}" | tail -1
    python3 -I "$here/compare.py" "$out/$set-py.json" "$out/$set-cpp.json" | tee "$out/$set-compare.txt"
    python3 -I "$here/compare.py" "$out/$set-py.json" "$out/$set-cpp.json" --json > "$out/$set-compare.json"
    "$PYTHON" -I "$here/replay_record.py" "$sets/$set" "$lang" "$out/$set-rec.json" "${py_args[@]}" | tail -1
    "$build/nowcaption-cli" replay "$out/$set-rec.json" | tee "$out/$set-replay.txt"
    rm -f "$out/$set-rec.pcm"
done
