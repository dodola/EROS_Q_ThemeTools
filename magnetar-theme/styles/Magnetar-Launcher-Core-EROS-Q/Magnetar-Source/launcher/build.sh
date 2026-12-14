#!/usr/bin/env bash
set -euo pipefail

if (( $# != 3 )); then
    printf 'Usage: %s ROCKBOX_SOURCE NEW_BUILD_DIR MAGNETAR_THEME_ZIP\n' "$0" >&2
    exit 2
fi

launcher=$(cd -- "$(dirname -- "$0")" && pwd)
rockbox=$(realpath -- "$1")
work=$(realpath -m -- "$2")
theme=$(realpath -- "$3")
command -v mipsel-elf-gcc >/dev/null
mkdir -- "$work"
cp -a -- "$rockbox" "$work/source"
python3 "$launcher/prepare.py" "$work/source"
mkdir -- "$work/native"
cd -- "$work/native"
"$work/source/tools/configure" --target=erosqnative --type=n
make -j"${JOBS:-$(nproc)}" VERSION=4.0 "$PWD/rockbox.erosq"
python3 "$launcher/package.py" "$PWD/rockbox.erosq" "$work/source" "$theme" "$work/packages"
