#!/usr/bin/env bash
set -euo pipefail

if (( $# != 4 )); then
    printf 'Usage: %s ROCKBOX_SOURCE CRANKLAB_UE5_PLAYDATE BUILD_DIR NEWLIB_TARGET\n' "$0" >&2
    printf 'Use `sim` or `sim-sdl` instead of NEWLIB_TARGET for the SDL simulator.\n' >&2
    exit 2
fi

port=$(cd -- "$(dirname -- "$0")" && pwd)
rockbox=$(realpath -- "$1")
upstream=$(realpath -- "$2")
work=$(realpath -m -- "$3")
target=$4
type=n
backend=rockbox

case "$target" in
    sim) type=s ;;
    sim-sdl) type=s; backend=sdl ;;
    *)
        export CRANKLAB_NEWLIB=$(realpath -- "$target")
        command -v mipsel-elf-gcc >/dev/null
        test -f "$CRANKLAB_NEWLIB/lib/libm.a"
        test -f "$CRANKLAB_NEWLIB/lib/libc.a"
        ;;
esac

mkdir -- "$work"
python3 "$port/prepare.py" "$upstream" "$work/staged"
mkdir -- "$work/build"
cd -- "$work/build"
"$rockbox/tools/configure" --target=erosqnative --type="$type"

export CRANKLAB_PORT=$port CRANKLAB_STAGE="$work/staged"
jobs=${JOBS:-$(nproc)}
make -j"$jobs" "$PWD/sysfont.h" "$PWD/lang_enum.h" VERSION=4.0
make -j"$jobs" -f Makefile -f "$port/rockbox.mk" cranklab VERSION=4.0 CRANKLAB_PCM="$backend"
printf '\nPlugin: %s\n' "$PWD/apps/plugins/cranklab.rock"
