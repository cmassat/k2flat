#!/bin/sh
set -eu
# Build a flat C program for the K2:  ./build.sh [-O0|-O1|-O2] program.c [more.c more.s ...]
# Output: build/NAME.pgz, and NAME.map with every address (or in $K2_OUT).
# Needs 64tass, and Calypsi: $CALYPSI is its folder, else ../toolchains, else the PATH.
# K2_HEAP=BYTES changes the room for malloc (32768). K2_PRINTF=float adds %f and %lld
# to printf (medium). It has to be chosen here: Calypsi cannot see k2_printf's formats.

root=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
opt=-O2
case "${1:-}" in -O*) opt=$1; shift ;; esac
[ $# -gt 0 ] || set -- "$root/examples/hello/hello.c"
name=$(basename "$1"); name=${name%.*}
out=${K2_OUT:-$root/build}
obj=$out/obj-$name
mkdir -p "$obj"

[ -n "${CALYPSI:-}" ] || CALYPSI=$(ls -d "$root"/../toolchains/calypsi-*/usr/local/lib/calypsi-65816-* 2>/dev/null | tail -1)
[ -z "$CALYPSI" ] || PATH=$CALYPSI/bin:$PATH
command -v cc65816 >/dev/null || { echo "Calypsi not found: set CALYPSI to its folder" >&2; exit 1; }

model='--code-model large --data-model huge'
cc() { cc65816 $model "$opt" --speed --char-is-unsigned -I "$root/include" -I "$root/src" -o "$2" "$1"; }
make() { case "$1" in *.s) as65816 $model -o "$2" "$1" ;; *) cc "$1" "$2" ;; esac; }

python3 "$root/tools/checksrc.py" "$@" "$root"/src/*.c "$root"/src/*/*.c
64tass -q -Wall -Wno-portable -b --list="$out/k2drv.lst" -o "$obj/k2drv.bin" "$root/src/k2drv.asm"
for part in file mp3; do     # the two sections of one source, for $C000 and $0200
    64tass -q -Wall -Wno-portable -b -Wno-strict-bool -Wno-implied-reg -D sd.SD_WAIT=1 --output-section=$part \
        --list="$out/k2file.lst" -o "$obj/k2$part.bin" "$root/src/k2file.asm"
done
cp "$root/src/k2filebin.s" "$root/src/k2mp3bin.s" "$obj/"
as65816 $model -o "$obj/glue.o" "$root/src/glue.s"
as65816 $model -o "$obj/crowd.o" "$root/src/crowd.s"
as65816 $model -o "$obj/k2filebin.o" "$obj/k2filebin.s"
as65816 $model -o "$obj/k2mp3bin.o" "$obj/k2mp3bin.s"
objects="$obj/glue.o $obj/crowd.o $obj/k2filebin.o $obj/k2mp3bin.o" pids= n=0
for f in "$@" "$root"/src/*.c "$root"/src/*/*.c; do     # all at once
    n=$((n + 1)); o=$obj/$n-$(basename "${f%.*}").o
    rm -f "$o"; make "$f" "$o" & pids="$pids $!"
    objects="$objects $o"
done
for p in $pids; do wait "$p" || exit 1; done

ln65816 --rom-code --initialize-large-data --heap-size "${K2_HEAP:-32768}" --rtattr printf="${K2_PRINTF:-medium}" --output-format pgz \
    --list-file "$out/$name.map" -o "$obj/linked.pgz" "$root/k2flat.scm" $objects
python3 "$root/tools/checkmap.py" "$out/$name.map"
python3 "$root/tools/mkpgz.py" "$obj/linked.pgz" "$obj/k2drv.bin" "$out/$name.pgz"
echo "built $out/$name.pgz"
