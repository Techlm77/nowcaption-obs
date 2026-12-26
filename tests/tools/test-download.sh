#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Downloads and installs through a local http server, with no network at all (a network namespace with only
# its own loopback): a real language pack installs; a redirect to plain http, a cut-off download, a damaged
# one and a missing one are each refused with the reason, and leave nothing behind.
#
#   tests/tools/test-download.sh NOWCAPTION_CLI PACK.tar.gz CATALOGUE.json LANGUAGE
# CATALOGUE.json: the catalogue (languages-5.json) whose entry for LANGUAGE is PACK.tar.gz.
set -u
cli=$(realpath "$1") pack=$(realpath "$2") cat=$(realpath "$3") lang=$4
here=$(cd "$(dirname "$0")" && pwd)
exec unshare -rn bash -s "$cli" "$pack" "$cat" "$lang" "$here" <<'INNER'
cli=$1 pack=$2 cat=$3 lang=$4 here=$5
ip link set lo up
T=$(mktemp -d "${TMPDIR:-/tmp}/nc-dl-XXXXXX")
mkdir -p "$T/www" && ln -s "$pack" "$T/www/$(basename "$pack")"
python3 -I "$here/http_test_server.py" "$T/www" > "$T/port" &
server=$!
for _ in $(seq 50); do [ -s "$T/port" ] && break; sleep 0.1; done
port=$(head -1 "$T/port")
fails=0
expect() {  # name, want (ok/fail), base, reason text expected
    out=$("$cli" install "$lang" "$T/models-$1" --base "http://127.0.0.1:$port/$3" --catalogue "$cat" --allow-http 2>&1 | tail -1)
    left=$(ls -A "$T/models-$1" 2>/dev/null | grep -c '^\.' || true)
    if { [ "$2" = ok ] && [[ "$out" == installed* ]]; } || { [ "$2" = fail ] && [[ "$out" == *"$4"* ]]; }; then
        [ "$left" = 0 ] && echo "PASS $1: $out" || { echo "FAIL $1: left $left files behind"; fails=$((fails + 1)); }
    else
        echo "FAIL $1: $out"; fails=$((fails + 1))
    fi
}
expect real-pack ok "" ""
expect redirect-to-http fail "redirect/" "redirect away from https was refused"
expect cut-off fail "short/" "the connection was lost"
expect damaged fail "corrupt/" "damaged on the way"
expect missing fail "missing/" "it was not found"
"$cli" packs "$T/models-real-pack"
kill $server
rm -rf "$T"
echo "download: $((5 - fails)) passed, $fails failed"
exit $fails
INNER
