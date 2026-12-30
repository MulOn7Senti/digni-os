#!/bin/bash
set -eu; cd "$(dirname "$0")"; P=../mediatek_flash/payload; mkdir -p obj
for f in entry.c start.s; do arm-none-eabi-gcc -Os -Wall -fPIE -ffreestanding -march=armv5te -mthumb -fno-strict-aliasing -fno-jump-tables -fno-tree-loop-distribute-patterns -c $P/$f -o obj/${f%.*}.o; done
arm-none-eabi-gcc -nostartfiles -nodefaultlibs -nostdlib -Wl,-T,$P/simple.ld -Wl,-z,notext obj/start.o obj/entry.o -o obj/payload.elf
arm-none-eabi-objcopy -O binary -R .bss obj/payload.elf payload.bin
while [ $(( $(stat -c %s payload.bin) % 4 )) != 0 ]; do printf '\0' >> payload.bin; done; head -c 8 /dev/zero >> payload.bin
F="-O2 -std=gnu99 -DUSE_LIBUSB=1 -Wall -Wno-unused-function -Wno-old-style-declaration"
gcc $F writetest.c -o writetest -lusb-1.0; gcc -w $F writetest.c fakephone.c -o writetest-sim
gcc $F install.c -o install -lusb-1.0; gcc -w $F install.c fakephone.c -o install-sim
