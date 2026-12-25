#!/bin/sh
set -eu
# Build and emulate every test, at -O0 and -O2, in parallel. Uses k2lib's emulator
# (beside this folder, or $K2LIB).  tests/run.sh -O2 runs only that level.
cd "$(dirname "$0")/.."
mkdir -p build/test
python3 tests/mkbigcode.py 24 >build/test/bigcode-O0.c       # over 64 KB either way
python3 tests/mkbigcode.py 64 >build/test/bigcode-O2.c
[ "$(python3 tools/checksrc.py tests/badinit.c 2>&1 | cut -d: -f2 | tr '\n' ' ')" = "6 7 8 " ] ||
    { echo "[FAIL] checksrc.py"; exit 1; }

one() {     # -O? NAME FRAMES EXPECT [more sources]
    opt=$1 name=$2 frames=$3 expect=$4; shift 4
    out=build/test$opt
    [ -f tests/$name.c ] && src=tests/$name.c || src=examples/$name/$name.c
    K2_OUT=$PWD/$out ./build.sh $opt $src "$@" >"$out-$name.log" 2>&1 || { cat "$out-$name.log"; return 1; }
    python3 tests/run_emu.py $out/$name.pgz --quiet --steps 25001 --frames $frames --expect "$expect" --reject 'BAD '
}

# Card images made by k2lib's scripts: one plain, one with a partition table. What
# writetest leaves on them is checked with fsck, and after a power cut at every write.
k2lib=${K2LIB:-../k2lib}
card=build/card
python3 $k2lib/tests/mkcard.py $card/plain
python3 $k2lib/tests/mkcard.py $card/mbr --mbr

emu() { f=$1; shift; python3 tests/run_emu.py "$f" --quiet --reject BAD "$@"; }

reads() {   # -O? CARD [--bad-sector N]
    opt=$1 c=$card/$2; shift 2
    set -- "$@" --expect 'missing.xyz: error 5' --expect 'Media: error 5' --expect 'too big: 0 7' \
        --expect 'not open: 0 8' --expect 'before init: 0 8' --expect 'FILETEST DONE'
    while read -r line; do
        case "$*:$line" in *--bad-sector*:k2coremgr*) line='k2coremgr.pgz: error 6' ;; esac
        set -- "$@" --expect "$line"
    done <$c/expect.txt
    emu build/test$opt/filetest.pgz --sd $c/card.img --steps 6001 --frames 6000 "$@"
}

writes() {  # -O? KIND CARD/IMAGE [options]
    opt=$1 kind=$2 img=$card/$3; o=build/test$1/$2-$(echo $3 | tr / -); shift 3
    emu build/test$opt/write$kind.pgz --sd $img --writes $o.bin --steps 25001 --frames 9000 \
        --expect 'WRITETEST DONE' "$@" && python3 $k2lib/tests/checkcard.py $kind $img $o.bin $o.img || return 1
    rm -f $o.img
}

files() {   # -O?: build one after the other, then run them all at once
    opt=$1 out=build/test$1; mkdir -p $out
    for kind in test full fails cut; do
        { echo "#define $(echo $kind | tr a-z A-Z)"; cat tests/writetest.c; } >$out/write$kind.c
    done
    for f in tests/filetest.c tests/loadtest.c $out/writetest.c $out/writefull.c $out/writefails.c $out/writecut.c; do
        K2_OUT=$PWD/$out ./build.sh $opt $f >$out-files.log 2>&1 || { cat $out-files.log; return 1; }
    done
    fp= fr=0
    reads $opt plain & fp="$fp $!"
    reads $opt mbr & fp="$fp $!"
    reads $opt plain --bad-sector $(cat $card/plain/bad.txt) & fp="$fp $!"
    emu $out/filetest.pgz --steps 6001 --frames 6000 --expect 'init_sd failed: error 12' & fp="$fp $!"
    emu $out/loadtest.pgz --sd $card/plain/images.img --steps 6001 --frames 6000 --expect 'LOADTEST PASSED' & fp="$fp $!"
    emu $out/loadtest.pgz --sd $card/plain/images.img --steps 6001 --frames 1000 \
        --bad-sector $(cat $card/plain/image-sector.txt) --expect 'Read error handled' & fp="$fp $!"
    writes $opt test plain/card.img & fp="$fp $!"
    writes $opt test mbr/card.img & fp="$fp $!"
    writes $opt full plain/full.img & fp="$fp $!"
    writes $opt cut plain/card.img & fp="$fp $!"
    writes $opt fails plain/card.img --bad-sector "$(cat $card/plain/free.txt)" & fp="$fp $!"
    for q in $fp; do wait $q || fr=1; done
    return $fr
}

# Keys, PS/2 bytes and mouse reports, at given frames. The scripts are k2lib's.
inputs() {  # -O?
    opt=$1 out=build/test$1-input; mkdir -p $out
    for f in examples/input/input.c examples/files/files.c tests/mousetest.c; do
        K2_OUT=$PWD/$out ./build.sh $opt $f >$out.log 2>&1 || { cat $out.log; return 1; }
    done
    ip= ir=0
    emu $out/input.pgz --steps 25001 --frames 360 --input "$(cat $k2lib/tests/input.txt)" \
        --expect 'KEYS LEFT: 0' --expect 'KEY CODE: 134' \
        --expect "aA!\":Q2q3wa4zse5rd6cftx7yg8bhuv9ij0mkon-pl.;[,=]'/12 QWD" & ip="$ip $!"
    # 20 frames later than k2lib's: the example takes longer to draw its keys, and
    # init_input() needs 6 updates before it takes bytes for a keyboard's.
    later=$(awk -v RS='[,\n]+' -v ORS=, '{ i = index($0, ":"); print substr($0, 1, i - 1) + 20 substr($0, i) }' $k2lib/tests/ps2.txt)
    emu $out/input.pgz --steps 25001 --frames 440 --input "${later%,}" \
        --expect 'KEYS LEFT: 0' --expect 'KEY CODE: 128' \
        --expect "aA!|~q1+90b\`q1zsaw2cxde43 vftr5nbhgy6mju78,kio09./l;p-'[=]\\" & ip="$ip $!"
    m=40:mouse:8:1,40:mouse:100:1,40:mouse:0:1,42:mouse:8:1,42:mouse:0:1,42:mouse:40:1
    m=$m,44:mouse:24:1,44:mouse:236:1,44:mouse:0:1,50:mouse:9:1,50:mouse:0:1,50:mouse:0:1
    m=$m,50:mouse:8:1,50:mouse:0:1,50:mouse:0:1,60:mouse:12:1,60:mouse:0:1,60:mouse:0:1
    set -- $out/mousetest.pgz --steps 25001 --frames 90 --expect 'MOUSE: YES  X 200  Y 100' \
        --expect 'HELD: 0 0 1  CLICKS: 1 0 1'
    emu "$@" --mouse 0 --input $m & ip="$ip $!"
    emu "$@" --mouse 1 --input $m,70:ps2:28:1,72:ps2:240:1,72:ps2:28:1 --expect '  a' & ip="$ip $!"
    emu "$@" --mouse 1 --input 30:mouse:170:1,30:mouse:0:0,$m & ip="$ip $!"     # plugged in late
    set -- $out/files.pgz --steps 25001 --frames 600 --sd $card/plain/card.img --reject ERROR
    # RETURN: into Media. W: writes the note. BACKSPACE: up. D: deletes it.
    emu "$@" --writes $out/files1.bin --input 120:key:1:1,123:key:1:0,220:key:9:1,223:key:9:0 \
        --expect 'FOLDER  /Media' --expect 'K2 NOTE.TXT      ' --expect 'SAVED: Written by k2flat' & ip="$ip $!"
    k=120:key:1:1,123:key:1:0,220:key:9:1,223:key:9:0,340:key:18:1,343:key:18:0
    emu "$@" --writes $out/files2.bin --input $k --expect 'FOLDER  /Media' --expect 'deep folder' \
        --reject 'K2 NOTE.TXT      ' & ip="$ip $!"
    emu "$@" --writes $out/files3.bin --input $k,440:key:57:1,443:key:57:0 \
        --expect 'LOCKED.TXT' --reject 'FOLDER  /Media' & ip="$ip $!"
    for q in $ip; do wait $q || ir=1; done
    return $ir
}

pids=
for opt in ${1:--O0 -O2}; do
    one $opt hello 130 '$D6A7: $11' & pids="$pids $!"
    one $opt flattest 1500 'FLATTEST PASSED' build/test/bigcode$opt.c & pids="$pids $!"
    one $opt sramtest 900 'SRAMTEST PASSED' & pids="$pids $!"
    one $opt gfxtest 900 'GFXTEST PASSED' & pids="$pids $!"
    one $opt spritetest 1500 'SPRITETEST PASSED' & pids="$pids $!"
    one $opt tiletest 1800 'TILETEST PASSED' & pids="$pids $!"
    files $opt & pids="$pids $!"
    inputs $opt & pids="$pids $!"
done
bad=0
for p in $pids; do wait $p || bad=1; done
[ $bad = 0 ] && echo "all passed"
exit $bad
