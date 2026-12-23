#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# LocalVocal for Linux (royshil/obs-localvocal 0.6.2, its official "generic" .deb, SHA-256 checked), made into a
# user plugin folder: OUT/obs-localvocal/bin/64bit/obs-localvocal.so with its own libraries beside it (among them
# its own ONNX Runtime, libonnxruntime.so.1.20.1) and OUT/obs-localvocal/data. It is built on Ubuntu 22.04: on other
# systems the two libraries of Ubuntu's it needs are added from Ubuntu 22.04 itself (libicu70, libopenblas0), checked
# against Ubuntu's signed package lists (archive key F6EC B376 2474 EDA9 D21B 7022 8719 20D1 991B C93C), into
# OUT/ubuntu-22.04-libs.
#
#   tests/obs-clash/fetch-localvocal-linux.sh OUT_DIR
set -eu
out=$(realpath -m "$1")
mkdir -p "$out"
work=$(mktemp -d "${TMPDIR:-/tmp}/nc-lv-XXXXXX")
trap 'rm -rf "$work"' EXIT
cd "$work"
curl -sSfL -o lv.deb https://github.com/royshil/obs-localvocal/releases/download/0.6.2/obs-localvocal-0.6.2-x86_64-linux-gnu-generic.deb
echo "6b487d640b993f9593bd76e770c5c3acb84d0f731960b25bb3061be9cabe58cf  lv.deb" | sha256sum -c --quiet
mkdir root && bsdtar xf lv.deb && bsdtar xf data.tar.* -C root
p=$out/obs-localvocal
rm -rf "$p" && mkdir -p "$p/bin/64bit" "$p/data"
cp -a root/usr/lib/x86_64-linux-gnu/obs-plugins/obs-localvocal.so root/usr/lib/x86_64-linux-gnu/obs-plugins/obs-localvocal "$p/bin/64bit/"
cp -a root/usr/share/obs/obs-plugins/obs-localvocal/. "$p/data/"
# Its graphics-card backends are left out (the test runs on the CPU only): with no GPU to use they crashed OBS
# while probing (the OpenCL one, in the system's ROCm runtime). Its CPU backends stay.
rm -f "$p"/bin/64bit/obs-localvocal/libggml-{vulkan,opencl,cuda,hip}.so

missing=$(ldd "$p/bin/64bit/obs-localvocal.so" | grep -c "not found" || true)
if [ "$missing" -gt 0 ]; then
    export GNUPGHOME=$work/gnupg && mkdir -m 700 "$GNUPGHOME"
    curl -sSf "https://keyserver.ubuntu.com/pks/lookup?op=get&search=0xF6ECB3762474EDA9D21B7022871920D1991BC93C" | gpg -q --import
    gpg --list-keys --with-colons | grep -q "^fpr:::::::::F6ECB3762474EDA9D21B7022871920D1991BC93C:$"
    mirror=https://mirrors.edge.kernel.org/ubuntu
    for suite in jammy-updates jammy; do  # the newest first: the first match of a package wins
        curl -sSf -o InRelease $mirror/dists/$suite/InRelease
        gpg --status-fd 1 --verify InRelease 2>/dev/null | grep -q "VALIDSIG F6ECB3762474EDA9D21B7022871920D1991BC93C"
        for comp in main universe; do
            curl -sSf -o $comp.xz $mirror/dists/$suite/$comp/binary-amd64/Packages.xz
            want=$(awk '/^SHA256:/{s=1;next} /^[A-Z]/{s=0} s && $3=="'$comp'/binary-amd64/Packages.xz"{print $1}' InRelease)
            echo "$want  $comp.xz" | sha256sum -c --quiet
            xz -dc $comp.xz >> Packages
        done
    done
    for pkg in libicu70 libopenblas0-pthread; do
        read -r file sha < <(awk -v p="$pkg" '/^Package: /{ok=($2==p)} ok&&/^Filename: /{f=$2} ok&&/^SHA256: /{print f, $2; exit}' Packages)
        curl -sSf -o "$pkg.deb" "$mirror/$file"
        echo "$sha  $pkg.deb" | sha256sum -c --quiet
        mkdir -p "x-$pkg" && bsdtar xf "$pkg.deb" -C "x-$pkg" && bsdtar xf "x-$pkg"/data.tar.* -C "x-$pkg"
    done
    # Ubuntu's libraries go in a folder of their own (OUT/ubuntu-22.04-libs, for LD_LIBRARY_PATH), not beside
    # LocalVocal's: ICU finds its data library by the search path, and LocalVocal's ONNX Runtime must stay
    # reachable only through LocalVocal's own RUNPATH, as on Ubuntu.
    u=$out/ubuntu-22.04-libs
    rm -rf "$u" && mkdir -p "$u"
    cp -aL x-libicu70/usr/lib/x86_64-linux-gnu/libicu{uc,data}.so.70 "$u/"
    cp -aL x-libopenblas0-pthread/usr/lib/x86_64-linux-gnu/openblas-pthread/libopenblas.so.0 "$u/"
    echo "Ubuntu 22.04 libraries in $u (run with LD_LIBRARY_PATH=$u)"
fi
echo "LocalVocal 0.6.2 in $p:"
ls "$p/bin/64bit/obs-localvocal" | grep onnxruntime
