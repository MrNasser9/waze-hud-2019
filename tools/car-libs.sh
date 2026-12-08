#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# waze-hud-19w26: read what the vsomeip 2 build needs off a 19w26 head unit,
# then check and build it. Read-only on the car: it only reads files (cat,
# sha256sum, ls) over SSH and changes nothing there.
#
#   tools/car-libs.sh fetch <MGU_IP> <id_rsa> <OUT_DIR>   copy the libraries off the car
#   tools/car-libs.sh check <OUT_DIR>                     symbols, vtable, RAMSES imports (Docker)
#   tools/car-libs.sh build                               cluster-render-vs2 for the unit (Docker)
#
# OUT_DIR keeps the unit's own libraries: keep it out of the repository
# (BMW's builds); only dcsm/abi/libvsomeip.so.2.symbols is committed.
set -eu
HERE=$(cd "$(dirname "$0")/.." && pwd)
CR="$HERE/native/cluster-render-vs2"
VS2=/usr/lib/libvsomeip.so.2.14.11
RAMSES=/usr/lib/libramses-shared-lib-wayland-ivi-egl-es-3-0.so.19.0

image() { make -s -C "$CR" image 2>/dev/null | tail -1; }
indocker() {   # indocker <dir to mount at /w> <command…>
    d=$1; shift
    docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" -v "$d:/w" -w /w "$(image)" "$@"
}

case "${1:-}" in
fetch)
    ip=$2 key=$3 out=$4
    mkdir -p "$out"
    SSH="ssh -i $key -o ConnectTimeout=8 -o StrictHostKeyChecking=accept-new -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR root@$ip"
    $SSH "cat /etc/os-release 2>/dev/null | head -n 5
          echo; sha256sum $VS2 $RAMSES
          echo; ls -l /usr/lib/libvsomeip* $RAMSES
          echo '--- winston-grabber'; ls -l /usr/bin/winston* /usr/sbin/winston* /opt/*/bin/winston* 2>/dev/null; command -v winston-grabber || echo 'not on PATH'
          echo '--- screen grab users'; grep -rl winston /etc/systemd /lib/systemd 2>/dev/null | head -n 10" > "$out/car-info.txt"
    $SSH "cat $VS2" > "$out/libvsomeip.so.2.14.11"
    $SSH "cat $RAMSES" > "$out/libramses-shared-lib-wayland-ivi-egl-es-3-0.so.19.0"
    ( cd "$out" && shasum -a 256 libvsomeip.so.2.14.11 libramses-shared-lib-wayland-ivi-egl-es-3-0.so.19.0 ) > "$out/local-sha256.txt"
    cat "$out/car-info.txt"; echo '--- copies on the Mac'; cat "$out/local-sha256.txt"
    ;;
check)
    out=$(cd "$2" && pwd)
    cp "$CR/dcsm/tools/abi.py" "$CR/tools/ramses_abi.py" "$out/"
    hdr=dcsm/third_party/vsomeip2/interface/vsomeip/application.hpp
    cp "$CR/$hdr" "$out/application.hpp"
    indocker "$out" python3 abi.py dump libvsomeip.so.2.14.11 > "$CR/dcsm/abi/libvsomeip.so.2.symbols"
    echo "symbols: $(grep -vc '^#' "$CR/dcsm/abi/libvsomeip.so.2.symbols") exported by the unit's libvsomeip 2.14.11"
    echo '--- vtable: vsomeip 2.14.16 headers against the unit 2.14.11'
    indocker "$out" python3 abi.py vtable libvsomeip.so.2.14.11 application.hpp
    indocker "$out" python3 ramses_abi.py dump-symbols libramses-shared-lib-wayland-ivi-egl-es-3-0.so.19.0 > "$out/libramses19.0.7.symbols"
    echo "ramses 19.0.7: $(grep -vc '^#' "$out/libramses19.0.7.symbols") symbols"
    ;;
build)
    make -C "$CR" target
    ;;
*)
    sed -n '2,14p' "$0"; exit 2 ;;
esac
