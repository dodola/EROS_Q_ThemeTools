#!/usr/bin/env bash
set -euo pipefail

if (( $# != 2 )); then
    printf 'Usage: %s NEWLIB_3.3.0_TAR_GZ BUILD_DIR\n' "$0" >&2
    exit 2
fi

archive=$(realpath -- "$1")
work=$(realpath -m -- "$2")
command -v mipsel-elf-gcc >/dev/null
hash=$(sha256sum "$archive")
if [[ ${hash%% *} != 58dd9e3eaedf519360d92d84205c3deef0b3fc286685d1c562e245914ef72c66 ]]; then
    printf 'Unexpected Newlib 3.3.0 source checksum.\n' >&2
    exit 1
fi

mkdir -- "$work"
tar -xzf "$archive" -C "$work"
# Rockbox plugins use -G0 and have no startup code to set a Newlib $gp base.
python3 - "$work/newlib-3.3.0/newlib/libc/include/sys/config.h" <<'PY'
from pathlib import Path
import re
import sys

config = Path(sys.argv[1])
text, count = re.subn(r'(?m)^#if defined\(__mips__\) && !defined\(__rtems__\)\n'
                      r'#define __ATTRIBUTE_IMPURE_PTR__ __attribute__\(\(__section__\("\.sdata"\)\)\)\n'
                      r'#endif\n', '', config.read_text())
if count != 1:
    raise SystemExit('Expected one Newlib MIPS .sdata override')
config.write_text(text)
PY

mkdir -- "$work/build"
cd -- "$work/build"
export CFLAGS_FOR_TARGET='-Os -g0 -EL -march=mips32r2 -msoft-float -G0 -mno-mips16 -mno-long-calls -mno-abicalls -fno-pic -ffunction-sections -fdata-sections'
"$work/newlib-3.3.0/configure" --target=mipsel-elf --prefix="$work/prefix" \
    --disable-multilib --disable-newlib-supplied-syscalls --disable-libgloss --disable-nls \
    --disable-newlib-multithread --enable-newlib-reent-small --enable-newlib-nano-malloc \
    --disable-newlib-wide-orient
make -j"${JOBS:-$(nproc)}" all-target-newlib
make install-target-newlib
printf '\nNewlib target: %s\n' "$work/prefix/mipsel-elf"
