# Handoff: modding an eStar Digni Flip (MT6261D)

For: Claude Code, running on the owner's Linux x64 PC.
Written: 2026-12-29. Nothing has been done to the phone yet: no USB connection tried, no dump taken.

## Goal

The owner wants to mod their own phone. No specific mod has been picked. In rough order of payoff:

1. Find out if `.vxp` apps run (no flashing)
2. Full, verified flash backup
3. Run our own code from RAM, up to a launcher or Doom (no flashing)
4. Change boot logo, icons, sounds, or the outer screen, which only offers Analog/Digital clock in the stock menu

Ask the owner which one they want most once the backup exists.

## Rules

- **Do not write or erase flash until there are two identical full dumps**, stored in two places, and the owner has said yes to that specific write.
- Prefer RAM-only work. It is undone by a reboot or battery pull.
- Never write the bootloader or the NVRAM/calibration area. The offsets differ per phone, so work them out from this phone's own dump. Do not copy offsets from the projects below.
- Do not alter the IMEI.
- Dumps contain the IMEI and personal data (contacts, SMS). Keep them out of git, uploads and pasted logs. Add `*.bin` to `.gitignore`.
- The owner may be using this phone daily. Save contacts elsewhere before any flash write.

## The phone

| Item | Value | Source |
|---|---|---|
| Model | eStar Digni Flip, black, `DIGNIFLIPB` | shop listings |
| SoC | MediaTek MT6261D | eStar site, shops |
| Main screen | 2.4", 240x320 | eStar site |
| Outer screen | 1.77" QQVGA (likely 128x160) | eStar site |
| Storage | 32 MB listed. Could mean 32 Mbit = 4 MB of flash | **unverified, check** |
| Card | microSD up to 32 GB | eStar site |
| Network | 2G only, no Wi-Fi listed | eStar site |
| USB | Charges by cable. eStar says USB-C, shops say micro USB | look at the port |
| Battery | 1000 mAh | eStar site |

Unknown: flash chip and size, display controllers, keypad matrix, PSRAM size, whether boot ROM security is on, whether there is an MRE runtime.

SD card: it is recognised, but it has two folders with the same name and deleting either hangs on "deleting". Probably file system corruption. Back up what the owner wants, then run `fsck.vfat` or reformat as FAT32. **Confirm the device with `lsblk` and ask before formatting.**

## Step 1: try a .vxp app

MRE is MediaTek's old app runtime for these phones. Copy a small `.vxp` to the card and open it in the phone's file manager.

- Expect it may fail. Some MT6261 phones cap apps at 64 kB, and some block them.
- The MAXVI X10i, also MT6261D, has no MRE runtime at all.
- Use only `.vxp` files with source or from a trusted origin.
- Record the exact on-screen message.

## Step 2: back up the flash (read-only)

Tool: https://github.com/ilyakurdyukov/mediatek_flash (supports MT6260/MT6261)

```sh
# needs: git, a C compiler, make, libusb-1.0 development headers
git clone https://github.com/ilyakurdyukov/mediatek_flash
cd mediatek_flash
make
sudo ./mtk_dump --wait 120 connect show_flash 1 read32 0 0x400000 dump1.bin
```

Start the command, then connect the phone **switched off**, with the battery in and a data-capable cable.

- Expected USB ID in boot ROM mode: `0e8d:0003`. Watch with `sudo dmesg -w` or `lsusb`.
- If it only charges, hold a key while plugging in. Others report **0** or **\*** (Lava A3) and the **green call key** (MAXVI X10i). The right key here is unknown, so try each key, including the side keys.
- If USB never shows up, suspect the cable first, then try without the dock.

Fallback without libusb: `make clean && make LIBUSB=0`, then once per boot:

```sh
sudo modprobe ftdi_sio
echo 0e8d 0003 | sudo tee /sys/bus/usb-serial/drivers/generic/new_id
```

The owner was earlier given these two lines together with a plain `make`. They are only needed for the `LIBUSB=0` build.

### Verify

1. Pull the battery, reconnect, dump again to `dump2.bin`.
2. `sha256sum dump1.bin dump2.bin` must match. If they differ only in the last part, the phone may have written user data between dumps. Dump twice without booting it in between.
3. Check the size. If the second half repeats the first, the flash is smaller. If data runs to the very end, try `0x800000` and see whether it repeats.
4. Reject a dump that is all `00` or `FF`.
5. Boot the phone normally and confirm it still works.
6. Store copies in two places.

## Step 3: analyse the dump

- `strings` for the build name, project name, LCD driver names, and `MRE`, `vxp`, `ALICE`, `VIVA`.
- Map the regions: bootloader, ROM, VIVA (compressed), file system, NVRAM.
- ALICE decompressor: https://github.com/donnm/mtk_fw_tools
- Look for images near 240x320 and 128x160, probably RGB565 or a MediaTek format.
- Write findings to `NOTES.md`, marking what is confirmed and what is a guess.

## Step 4: run code from RAM

Closest reference: https://github.com/teuchezh/maxvi-x10i-elf-loader (README in Russian)

Same SoC. Loads an ELF launcher over USB into RAM, with screen, keypad and microSD working, and leaves the flash untouched. Two caveats:

- It has to be started from a PC each time. It is not integrated into the phone's own menus.
- Its README lists the Doom port as a next step, so check `docs/doom.md` for the current state before promising Doom.

Porting to the Digni Flip needs its LCD controller and pins, keypad matrix and PSRAM setup. Start with something harmless such as reading the chip ID or USB serial output, then the backlight, then the LCD. **Do not run its board-specific display or power code unchanged on this phone.**

Other references:

- https://github.com/BlueTheBoss/re-mt6261 : bare-metal firmware for the Lava A3, with register maps
- https://github.com/xobs/fernly : MT6260 reverse engineering
- https://github.com/Elahirad/mtkflash : for locked Nokia 105 phones (`0421:069c`). Useful for understanding MT6261 flash access if this phone turns out to be locked. Its safe write window is for that Nokia only

## Step 5: flash changes (only if wanted)

Before proposing any write, have ready:

- Two matching dumps, and a map of this phone's regions
- The exact offset range, and a diff showing only the intended bytes change
- A check for checksums or signatures over that region
- A tested way back into boot ROM mode, and the restore command written out

Then ask the owner. Change the smallest thing first, such as one image of the same size.

## PC notes

- Linux x64, hostname `larpmachine`
- There are `esp` and `.espressif` folders in the home directory, so ESP-IDF may be installed. It is not the toolchain for this phone, which is ARM7EJ-S and needs `arm-none-eabi-gcc`
- Claude's chat session could not reach the phone over USB. Claude Code can, if it runs directly on this PC

## First things to do

1. Ask the owner to look at the USB port and find a data cable
2. Build `mtk_dump`
3. Get the phone to show up as `0e8d:0003` and note which key worked
4. Take and verify two dumps
5. Report back before going further
