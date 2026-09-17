#!/bin/sh
# Alcyon C pipeline driver.  Stage order per the developer kit's own c.bat.
#
#   build.sh cc   <file.c>              -> <file>.o
#   build.sh as   <file.s>              -> <file>.o
#   build.sh link <out.prg> <obj>...    -> linked GEMDOS executable
#
# Set OPTIMIZE=0 to skip the c368 peephole pass.
# Set ASFLAGS=-n for hand-written assembly (no branch optimization).
set -e

BIN=${ALCYON_BIN:-/Users/sarnau/Hatari_C/hatari-c/bin}
INC=${ALCYON_INC:-/Users/sarnau/Hatari_C/hatari-c/TOOLS/INCLUDE}
LIB=${ALCYON_LIB:-/Users/sarnau/Hatari_C/hatari-c/src/lib}

cmd=$1; shift

case "$cmd" in
cc)
    src=$1; base=${src%.c}
    "$BIN/cp68" -I "$INC" "$src" "$base.i"
    "$BIN/c068" "$base.i" "$base.1" "$base.2" "$base.3" ${CFLAGS:-}
    "$BIN/c168" "$base.1" "$base.2" "$base.s"
    [ "${OPTIMIZE:-1}" = 0 ] || "$BIN/optimize" "$base.s" >/dev/null
    "$BIN/as68" -u "$base.s"
    rm -f "$base.i" "$base.1" "$base.2" "$base.3"
    ;;
as)
    src=$1; base=${src%.s}
    "$BIN/as68" -u ${ASFLAGS:-} "$src"
    ;;
link)
    out=$1; shift
    objs=$(echo "$@" | sed 's/ /,/g')
    "$BIN/link68" "[-s]" "${out%.prg}.68k" = "$objs"
    "$BIN/relmod" "${out%.prg}.68k" "$out"
    ;;
*)
    echo "usage: build.sh {cc|as|link} ..." >&2; exit 2 ;;
esac
