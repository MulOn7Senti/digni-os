#!/bin/bash
set -eu; cd "$(dirname "$0")"
A="arm-none-eabi-gcc -march=armv5te -marm -Os -Wall -Wextra -ffreestanding -fno-pic -fno-tree-loop-distribute-patterns -nostdlib -Wl,-T,payload.ld -Wl,--build-id=none"
H="gcc -O2 -Wall -Wno-unused-function -Wno-old-style-declaration -std=gnu99 -DUSE_LIBUSB=1"
one() { # name flags extra-phone-source
	$A $2 start.S payload.c $3 -o $1.elf; arm-none-eabi-objcopy -O binary $1.elf $1.bin
	$H $2 host.c -o $1 -lusb-1.0; $H $2 host.c fakephone.c -o $1-sim
}
one ramtest "" "" & p=$!; one lighttest -DLIGHT "" & q=$!; one screentest -DSCREEN "" & r=$!
one keytest -DKEYS ../vendor/maxvi-x10i-elf-loader/loader/src/mv_font8x8.c; one powercheck -DHEALTH ../vendor/maxvi-x10i-elf-loader/loader/src/mv_font8x8.c; one sensetest -DSENSE ""; one outertest -DOUTER ../vendor/maxvi-x10i-elf-loader/loader/src/mv_font8x8.c; one lightfind -DPINS ""; one boottest -DBOOTTEST ""; one memtest "-DKEYS -DMEM" ../vendor/maxvi-x10i-elf-loader/loader/src/mv_font8x8.c; wait $p; wait $q; wait $r
rm -f payload.bin payload.elf
