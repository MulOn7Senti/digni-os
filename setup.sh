#!/bin/bash
# Downloads the two outside projects this one builds on, at the versions it was tested with.
set -eu; cd "$(dirname "$0")"
get() { # folder url commit
	[ ! -e "$1" ] || { echo "$1 is already there, left alone"; return 0; }
	git clone -q "$2" "$1"; git -C "$1" checkout -q "$3"; echo "$1 ready"
}
mkdir -p vendor
get mediatek_flash https://github.com/ilyakurdyukov/mediatek_flash ecbd68ccff7a53b12b3b14d10ae28c6f4ed999f3
get vendor/maxvi-x10i-elf-loader https://github.com/teuchezh/maxvi-x10i-elf-loader b71f57a2d5609585c1d027ae48c505104bcfcde2
make -C mediatek_flash
