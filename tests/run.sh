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
python3 tests/mkscreens.py $card
cp --sparse=always $card/plain/card.img $card/screens.img
mcopy -o -i $card/screens.img $card/BEACH.RAW $card/FOREST $card/SCREENS.RAW ::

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
    for f in examples/input/input.c examples/files/files.c tests/mousetest.c tests/mousejump.c; do
        K2_OUT=$PWD/$out ./build.sh $opt $f >$out.log 2>&1 || { cat $out.log; return 1; }
    done
    ip= ir=0
    python3 $k2lib/tests/mousestream.py $out/stream.bin      # bytes at any moment, as from a real mouse
    emu $out/mousejump.pgz --steps 25001 --frames 1100 --mouse 0 --mouse-stream 60:$out/stream.bin \
        --expect 'JUMPS 0  LET GO 0  AT 200 100' & ip="$ip $!"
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

# Sound, and the line interrupt beside it: what reaches each chip, checked against the song by the emulator.
sounds() {  # -O?
    opt=$1 out=build/test$1-sound c=$card/plain; mkdir -p $out
    { echo '#define PLAY_FRAMES 60'; cat tests/mp3stop.c; } >$out/mp3stop.c
    { echo '#define SONG "TUNE.BLOB"'; cat examples/midi/midi.c; } >$out/midi.c
    cp tests/addresses.h $out/
    for p in 0 1 2 3; do                # crowd3 has too few places, and must show it
        [ $p = 3 ] && k='2 3' || k="$p 8"
        { printf '#define PICTURE %s\n#define PLACES %s\n' $k; cat tests/crowdtest.c; } >$out/crowd$p.c
    done
    sp= sr=0
    for f in $out/mp3stop.c $out/midi.c tests/opltest.c tests/psgtest.c examples/mp3/mp3.c examples/sid/sid.c \
        examples/opl/opl.c examples/vgm/vgm.c examples/piano/piano.c examples/music/music.c examples/game/game.c \
        tests/linetest.c tests/linemp3.c tests/stereotest.c examples/stereo/stereo.c examples/crowd/crowd.c $out/crowd0.c $out/crowd1.c $out/crowd2.c $out/crowd3.c \
        examples/world/world.c examples/newyear/newyear.c; do
        o=$out/$(basename $f .c); mkdir -p $o     # its own folder, to build at the same time
        [ $f != examples/newyear/newyear.c ] || f="$f examples/newyear/fill.s"
        { K2_OUT=$PWD/$o ./build.sh $opt $f >$o.log 2>&1 || { cat $o.log; false; }; } & sp="$sp $!"
    done
    for q in $sp; do wait $q || sr=1; done
    [ $sr = 0 ] || return 1
    sp=
    play() { p=$1; shift; emu $out/$p/$p.pgz --steps 25001 "$@" & sp="$sp $!"; }
    play mp3 --sd $c/card.img --frames 400 --sound $c/K2TEST.MP3 --expect FINISHED
    play mp3stop --sd $c/card.img --steps 9001 --frames 3000 --expect 'MP3STOP DONE'
    play midi --frames 1700 --sd $c/card.img --midi $c/TUNE.BLOB --expect 'PLAYING TUNE.BLOB' --expect 'DONE AFTER'
    play linetest --steps 50001 --frames 600 --expect 'LINETEST PASSED'
    for p in 0 1 2; do play crowd$p --steps 50001 --frames 75 --beam 70 --expect 'LEFT OUT 0,'; done
    play crowd --steps 50001 --frames 150 --input 120:key:63:1 --expect ' 0 BALLS LEFT OUT'
    { ! python3 tests/run_emu.py $out/crowd3/crowd3.pgz --quiet --steps 50001 --frames 75 --beam 70 >/dev/null ||
        { echo 'FAIL missing sprites were not noticed'; false; }; } & sp="$sp $!"
    play linemp3 --sd $c/card.img --frames 400 --sound $c/K2TEST.MP3 --expect 'mp3 error 0' --expect 'LINEMP3 DONE'
    play sid --frames 900 --expect 'SID DONE' --io 16a1=48 --io 140e=3f --io 140f=2d --io 1412=40 \
        --io 1504=20 --io 1418=0f --io 1518=0f
    play stereotest --frames 60 --expect 'STEREOTEST DONE' --io 16a1=4c --opl 1c2=15 --opl 1c8=26 --opl 0c0=36
    play stereo --frames 200 --input 40:key:59:1,43:key:59:0,60:key:17:1,63:key:17:0,150:key:63:1 \
        --expect 'PSG   SILENCE  STEREO' --expect 'STEREO DONE' --io 1600=9f --io 1610=9f
    play psgtest --frames 700 --expect 'PSGTEST DONE' \
        --psg 440@30,660@30,880@30,1760@30,988@4,1319@6,1319@6,1319@6,1319@6,988@4
    play opltest --frames 900 --sd $c/card.img --vgm $c/TEST.VGM --expect 'OPLTEST DONE' \
        --opl 0a0=44 --opl 0b0=32 --opl 0a4=b3 --opl 0b4=2e --opl 1a0=93 --opl 1b0=36 --opl 1a1=44 --opl 1b1=12 \
        --opl 0a1=ff --opl 0b1=3f --opl 105=01 --opl 046=3f --opl 146=3f
    play opl --frames 2200 --sd $c/card.img --vgm $c/SONG.VGM --expect 'SONG FINISHED' --expect 'OPL DONE'
    play vgm --steps 9001 --frames 6500 --sd $c/card.img --vgm $c/PRELUDE.VGM --input 60:key:56:1,63:key:56:0 \
        --expect FINISHED --voices 0-17
    play vgm --frames 700 --sd $c/card.img --input 60:key:59:1,63:key:59:0 --reject LOADING --voices 0-8
    play vgm --frames 700 --sd $c/card.img --input 60:key:8:1,63:key:8:0 --reject LOADING --voices 9-17
    play piano --frames 300 --mouse 0 --psg 262@10,277@10 \
        --input 200:mouse:24:1,200:mouse:128:1,200:mouse:0:1,200:mouse:24:1,200:mouse:128:1,200:mouse:0:1,200:mouse:9:1,200:mouse:0:1,200:mouse:0:1,210:mouse:9:1,210:mouse:16:1,210:mouse:0:1,220:mouse:8:1,220:mouse:0:1,220:mouse:0:1,240:key:63:1
    play music --frames 300 --input 30:key:60:1,33:key:60:0 --expect 'ALL 3 TONE VOICES' \
        --psg 262@18,294@18,330@18,349@18,392@18,440@18,494@18,523@18
    play music --frames 120 --expect SAW --expect 'SPEAKER  RIGHT' --io 1500=fd --io 1501=11 --io 1504=21 --io 1401=00 \
        --input 30:key:5:1,33:key:5:0,40:key:65:1,43:key:65:0,50:key:54:1,53:key:54:0,60:key:54:1,63:key:54:0,80:key:12:1
    play music --frames 400 --sd $c/card.img --sound $c/SONG.WAV --rate 44100 \
        --input 30:key:3:1,33:key:3:0,40:key:59:1,43:key:59:0 --expect 'SONG FINISHED'
    play music --frames 1100 --sd $c/card.img --midi $c/TUNE.BLOB \
        --input 30:key:3:1,33:key:3:0,40:key:8:1,43:key:8:0 --expect 'SONG FINISHED'
    play music --frames 500 --sd $c/card.img --expect 'NOT ON THE CARD: SONG.MP3' \
        --input 30:key:3:1,33:key:3:0,40:key:56:1,43:key:56:0
    # A minute of making its world, then right, up and fire. Too slow to emulate at -O0.
    # --beam: it leaves by a reset, not in text mode.
    [ "$opt" != -O2 ] || play world --steps 50001 --frames 1800 --beam 1 --expect 'BEACONS 0  FRAMES 1' --expect 'LATE 0 ' \
        --input 1500:key:60:1,1504:key:60:0,1512:key:65:1,1512:key:7:1,1514:key:60:1,1630:key:60:0,1640:key:63:1,1648:key:63:0,1720:key:63:1
    # SPACE through the four scenes, then past midnight. Too slow to emulate at -O0.
    [ "$opt" != -O2 ] || play newyear --steps 60001 --frames 1900 --expect 'NEW YEAR DONE' --expect 'SCENE 4: ' --reject ': 0 PICT' --io 16a1=4c \
        --input 800:key:60:1,808:key:60:0,880:key:60:1,888:key:60:0,960:key:60:1,968:key:60:0,1060:key:60:1,1068:key:60:0,1800:key:63:1
    play game --frames 500 --sd $c/card.img --sound $c/K2TEST.MP3 \
        --expect 'TIME UP' --expect 'MUSIC: YES' --expect 'WORST: 1'
    for q in $sp; do wait $q || sr=1; done
    return $sr
}

# The examples that only draw, and those with pictures from the card.
demos() {   # -O?
    opt=$1 out=build/test$1-demos c=$card/plain; mkdir -p $out
    dp= dr=0
    for n in beach picture snapshot sprites tiles twopics; do
        mkdir -p $out/$n
        { K2_OUT=$PWD/$out/$n ./build.sh $opt examples/$n/$n.c >$out/$n.log 2>&1 || { cat $out/$n.log; false; }; } & dp="$dp $!"
    done
    for q in $dp; do wait $q || dr=1; done
    [ $dr = 0 ] || return 1
    dp=
    show() { p=$1; shift; emu $out/$p/$p.pgz --steps 25001 "$@" & dp="$dp $!"; }
    show beach --sd $card/screens.img --frames 3000 --expect 'Both pictures displayed'
    show twopics --sd $card/screens.img --frames 3000 --expect 'Both images displayed'
    show twopics --sd $c/card.img --frames 3000 --expect 'Check SRAM, SD card and SCREENS.RAW'
    show snapshot --frames 400 --input 300:key:63:1 --expect 'Background restored'
    show picture --frames 240 --sd $c/card.img --input 150:key:59:1 --picture $c/TESTCARD.K2P
    # Right through four coins, then STOP. Down until the ground pushes back, then STOP.
    show sprites --frames 400 --input 60:joy:3:1,130:joy:3:0,140:key:63:1 --expect 'COINS: 4'
    show tiles --frames 500 --input 60:joy:1:1,240:joy:1:0,300:key:63:1 --expect 'GROUND: TOUCHED'
    for q in $dp; do wait $q || dr=1; done
    return $dr
}

# k2lib's made-up WizFi360. P prints, any key, then L leaves the network.
wifi() {    # -O?
    opt=$1 out=build/test$1-wifi; mkdir -p $out/t $out/p
    K2_OUT=$PWD/$out/t ./build.sh $opt tests/wifitest.c >$out/t.log 2>&1 || { cat $out/t.log; return 1; }
    K2_OUT=$PWD/$out/p ./build.sh $opt examples/printer/printer.c >$out/p.log 2>&1 || { cat $out/p.log; return 1; }
    wr=0
    emu $out/t/wifitest.pgz --steps 9001 --frames 5000 --wifi $out/sent.bin --expect 'WIFITEST PASSED' & w1=$!
    emu $out/t/wifitest.pgz --steps 9001 --frames 2500 --expect 'NO MODULE: ERROR 5' & w2=$!
    emu $out/p/printer.pgz --steps 25001 --frames 1750 --wifi $out/page.bin --expect DONE \
        --input 200:key:41:1,203:key:41:0,1640:key:41:1,1643:key:41:0,1700:key:42:1,1703:key:42:0 & w3=$!
    for q in $w1 $w2 $w3; do wait $q || wr=1; done
    python3 -c "import sys; sys.exit(open('$out/sent.bin', 'rb').read() != bytes(i * 7 & 255 for i in range(70000)))" ||
        { echo "[FAIL] wifitest: other bytes arrived"; wr=1; }
    python3 $k2lib/tests/checkpage.py $out/page.bin $out/page.png || wr=1
    return $wr
}

# Made-up printers that know IPP, one PART of the test at a time.
ipp() {     # -O?
    opt=$1 out=build/test$1-ipp; mkdir -p $out; ir=0 ipids=
    for part in 1 2 3; do (
        mkdir -p $out/$part
        { echo "#define PART $part"; cat tests/ipptest.c; } >$out/$part/ipp$part.c
        K2_OUT=$PWD/$out/$part ./build.sh $opt $out/$part/ipp$part.c >$out/$part.log 2>&1 || { cat $out/$part.log; exit 1; }
        python3 tests/run_emu.py $out/$part/ipp$part.pgz --quiet --steps 6001 --frames 5000 \
            --wifi $out/$part.bin --expect 'IPPTEST PASSED' --reject 'BAD ' &&
            python3 $k2lib/tests/checkipp.py $out/$part.bin $out/page$part $part
        ) & ipids="$ipids $!"
    done
    K2_OUT=$PWD/$out/find ./build.sh $opt tests/findtest.c >$out/find.log 2>&1 || { cat $out/find.log; ir=1; }
    python3 tests/run_emu.py $out/find/findtest.pgz --quiet --steps 9001 --frames 2500 --wifi $out/find.bin --expect 'FOUND 3 IN' --expect 'Inky Colour 5100 [A1], 192.168.1.101, COLOUR' \
        --expect 'Grey Laser, 192.168.1.102, GREY' --expect 'Caf?, 192.168.1.110:8631, GREY' \
        --expect 'ONLY 1: Inky' --expect 'OPEN: 0' --expect 'FINDTEST DONE' || ir=1
    K2_OUT=$PWD/$out/find ./build.sh $opt examples/find/find.c >$out/find.log 2>&1 || { cat $out/find.log; ir=1; }
    python3 tests/run_emu.py $out/find/find.pgz --quiet --steps 9001 --frames 2600 --wifi $out/findpage.bin \
        --input 1100:key:56:1,1103:key:56:0 --expect 'Caf?' --expect 'PRINTING ON Inky Colour 5100' --expect 'DONE: THE PRINTER HAS' --reject FAILED &&
        python3 $k2lib/tests/checkipp.py $out/findpage.bin $out/findpage 4 || ir=1
    K2_OUT=$PWD/$out/demo ./build.sh $opt examples/ipp/ipp.c >$out/demo.log 2>&1 || { cat $out/demo.log; ir=1; }
    for q in $ipids; do wait $q || ir=1; done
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
    sounds $opt & pids="$pids $!"
    demos $opt & pids="$pids $!"
    wifi $opt & pids="$pids $!"
    ipp $opt & pids="$pids $!"
done
bad=0
for p in $pids; do wait $p || bad=1; done
[ $bad = 0 ] && echo "all passed"
exit $bad
