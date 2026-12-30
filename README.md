# DigniOS

A small home-made system for the eStar Digni Flip, a flip phone with a MediaTek MT6261D chip.
Hold **music + power** to open it. Hold **power** alone and the normal phone starts as usual.

![DigniOS screens](DigniOS-screens.png)

It has photos, videos (no sound), offline pages, a file list, Snake, Blocks, 2048, Bricks, Mines, Doom,
a calculator, a stopwatch, the flashlight, a battery indicator and a clock on the outer screen.
Calls, texts, Bluetooth, internet, sound, radio and the camera do not work in it.

## Warning

This can break a phone. The addresses were worked out from **one phone and one firmware version**.
Do not use them on another phone. The installer needs a full backup of the phone (`dumps/dump1.bin`)
and stops if the phone's system area does not match it.

Dumps hold the IMEI, contacts and messages. They are ignored by git: never add or share them.

## Folders

| Folder | What is in it |
|---|---|
| `digni/os/` | DigniOS itself, and a PC simulator in `host/` |
| `digni/apps/` | Programs for the SD card, such as Snake |
| `digni/boot/` | The start-up check stored in the phone |
| `digni/digni/` | Runs the menu over the USB cable, without storing it |
| `digni/doom/` | Doom |
| `digni/tests/` | Tests that run on the PC |
| `flashtest/` | The installer, and a fake phone to rehearse it on |
| `ramtest/` | Small hardware tests that run from memory only |
| `analysis/` | Scripts for studying a dump |
| `NOTES.md` | The full log: what was tried, found and confirmed |

## Building

Needs `git`, `make`, `gcc`, `arm-none-eabi-gcc`, `arm-none-eabi-newlib`, `libusb` and Python 3.

```bash
./setup.sh
./ramtest/build.sh
./flashtest/build.sh
cd digni
python3 tools/build_phone_stage2.py
DIGNI_STANDALONE=1 python3 tools/build_phone_stage2.py
python3 apps/build_apps.py
python3 tools/build_doom.py
```

The results land in `digni/build/phone/`. Copy `os.elf` to the SD card as `OS.ELF`, and `snake.elf` and
`doom.elf` as `SNAKE.ELF` and `DOOM.ELF`. Doom also needs the shareware `doom1.wad`, which is not included.

## Undo

Take the battery out for 10 seconds, put it back, run this in `flashtest/`, then plug in the switched-off phone:

```bash
sudo ./install restore
```

## Credits and licences

- `digni/` started as a copy of [maxvi-x10i-elf-loader](https://github.com/teuchezh/maxvi-x10i-elf-loader) (MIT, see `digni/LICENSE`). Its own `README.md` and `docs/` describe that phone, not this one.
- `digni/doom/` is the Doom engine (GPL-2.0, see `digni/doom/LICENSE`).
- `digni/third_party/fernly6261_stage1/` is from Fernly (see its `LICENSE`).
- [mediatek_flash](https://github.com/ilyakurdyukov/mediatek_flash) (public domain) talks to the phone. `setup.sh` downloads it.
