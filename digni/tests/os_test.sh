#!/bin/bash
# DigniOS in the PC simulator: battery cut-off, forgotten phone, normal use. Run from the digni folder.
T=$(mktemp -d); trap 'rm -rf $T' EXIT; mkdir -p $T/card; cp -r os/card/Pages $T/card/; export ASAN_OPTIONS=detect_leaks=0
gcc -g -O1 -w -fsanitize=address,undefined -Iloader/include -std=gnu99 os/apps.c os/games.c os/gfx.c os/jpeg.c os/video.c os/outer.c os/main.c os/host/sim.c loader/src/mv_font8x8.c -o $T/sim || exit 1
r() { local want=$1 name=$2; shift 2; local o; o=$(env "${@:2}" timeout 50 $T/sim $T/card "$1" $T/x_ 2>&1); local l; l=$(tail -1 <<<"$o"); grep -q "$want" <<<"$l" && ! grep -qE 'ERROR|runtime' <<<"$o" && echo "ok    $name: ${l:0:40}" || echo "WRONG $name: $l"; }
r 'SWITCH OFF' 'battery low' "w400 w60000 w1000" BAT=3440 & r done 'battery low but plugged in' "w400 w60000 w1000" BAT=3440 PLUG=1 &
r done 'one low reading only' "w400 w15000" BAT=3440 & r 'SWITCH OFF' 'forgotten 20 minutes' "w400 w1400000 w1000" A=1 &
r 'SWITCH OFF' 'closed 20 minutes' "w400 CLOSE w1400000 w1000" A=1 & r done 'flashlight left on' "w400 torch w200 w1400000 torch w300" A=1 &
r done 'normal use' "w400 ok w300 down w80 red w200 music w300 ok w900 red w200" A=1 & wait
