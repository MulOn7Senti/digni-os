# Digni Flip notes

Dated log, oldest first: later entries correct earlier ones. Dumps hold the IMEI and personal data: keep them private.

## Confirmed
- Boot ROM connection works as USB `0e8d:0003`. BROM 0x05, HW 6261:8000, SW CB01:0001. Owner reports using the hang-up (red) key; confirm whether that was held for the USB connection or only for normal power-on.
- Reading speed is about 120 KB/s (4 MB in about 35 s). `dump.sh NAME [SIZE]` is the checked wrapper.
- `dump1.bin` and `dump2.bin` (4 MB each) are identical, battery pulled between them:
  `0866f39d60de1d5b46782b2b8e89ee8093a561f7203831d0163b5a52c881fdad`
- Flash is 4 MB: an 0x800000 read returned dump1 twice, byte for byte. Three separate reads agree, so the backup is complete.
- Phone boots normally after the reads (owner confirmed 2026-12-29).
- Second storage location for the backup: owner declined (2026-12-29). The only copy is in this workspace and is lost if the session is deleted.
- Firmware name: `Q16_KYT_T22_WZ_LT_PCB01_gsm_MT6261_S00.KYT_T22_BALTIC_NTC_V0_9.bin`, built 2025/09/28 15:11.
- MediaTek base: `FARSIGHTED61M_CN_11C`, `11CW1352MP`.

| Offset | What |
|---|---|
| 0x000000 | `SF_BOOT` flash header |
| 0x000800 | bootloader, loads to 0x70006000, length 0x1b50 |
| 0x002400 | second bootloader, length 0x7a14 |
| 0x00a000 | main ROM, length 0xc30fc |
| 0x096590-0x0c44ee | LZMA resources, includes UI languages |
| 0x0cd4fc | compressed (VIVA) image, length 0x21a67c |
| 0x0cd560-0x1640eb | large packed block, 0x13115c unpacked. **Not unpacked** |
| 0x164228-0x183384 | 7 LZMA code/data blocks |
| 0x183384 | `ALICE_2` app code, unpacks to 0x1bb580 |
| 0x350000-0x39ffff | erased (all FF) |
| 0x3a9800 onward | FAT12 file systems (settings and user data). Never write |

## Likely, not confirmed
- Main LCD is one of ILI9341, GC9306, ST7789V, NV3029G; outer LCD one of GC9102D, GC9106, NV3021. The firmware has drivers for all of them, so the names alone do not say which is fitted.
- MRE (`.vxp`): no trace in the parts that were unpacked, but the large block at 0xcd560 is unread. A real `.vxp` on the phone is the test.

## Unknown
Exact NVRAM/calibration bounds, IMEI location, image checksums or signatures, keypad matrix, PSRAM size.

Scripts: `analysis/unpack.py` (ALICE), `analysis/unlzma.py`, `analysis/find.py`. Run from this folder with `python3 -I`.

## .vxp research (2026-12-29)
- No `vxp`, `vm_main` or `vm_get_sym_entry` (the MRE entry points) in any unpacked part. Block 0xcd560 still unread.
- A search summary of a "MAUI knowledge base (MT6261 edition)" says MT6261 firmware lacks MRE and J2ME. Page itself could not be opened.
- Best test candidate: `Calcp.vxp`, 31,115 bytes, 240x320, source at https://github.com/RDZDX/calcp. IMSI signing is documented for Nokia phones only.
- Game Boy emulator for later, only if Calcp runs: https://github.com/gtrxAC/peanut.vxp (118 KB).
- SD card (1 GB, FAT, UUID 003F-005C) read via dock reader on 2026-12-29. Corrupted entry: `.Trash-1000/files/sdcard (1)c`, beside a readable `sdcard(1)`. All 352 readable files copied to `sdcard-backup/`. 77 MB is marked used but only 8 MB is readable; the rest is probably lost clusters. Kernel log shows directory corruption, no hardware read errors. Card not modified.
- 2026-12-29: with owner's OK, card reformatted as FAT32 (label DIGNI, UUID 8498-9C5C). Restored 5 photos and added `Calcp.vxp` (sha256 4f075ce5c2dff643c28934990c41efeee337db0117b91830c3120bcb108c9383) to the root. On-phone result (owner): the file manager offers no way to run it. With no MRE names found in the firmware, treat `.vxp` as unsupported. Next route: code from RAM.

## RAM test (2026-12-29)
- `ramtest/`: `payload.c` runs at 0x70009000, `host.c` is the PC side, `build.sh` builds, the `-sim` programs test the PC side against a fake phone. **Ran on the real phone 2026-12-29: owner reports SUCCESS** (USB log shows the phone connecting 5 s after the test started; full output not captured).
- From the MAXVI X10i notes (same SoC, unconfirmed here): SRAM ends at 0x7000AFFF; BROM keeps USB state at 0x70006000-0x70006598; BROM mangles the last uploaded byte, so pad; 4 MB PSRAM works after setup. That project has a buildable Doom port.

## Screen and backlight (2026-12-29)
From this phone's own ROM (VA = 0x10000000 + dump offset):
- LCD controller at 0xA0450000. Main panel command/data registers 0xA0450F80/F90, a second pair at 0xA0450FA0/FB0 used by the outer-panel drivers. Panel reset: bit 0 of 0xA0450010. Hardware chip select: bit 24 of 0xA0450028.
- Driver table around 0x100CB2C8 (function, name, number). Main: ILI9341, ST7789V, NV3029G, GC9306. Outer: NV3021, GC9102D, GC9106.
- Panel ID routines: 0x1002A618 (outer), 0x1002A694 (GC9106 outer), 0x1002A758 (GC9306 main), 0x1002A820 (ILI9341 main; accepts 0x9300 and a second value). They toggle a chip-select GPIO whose number is held in RAM, so the pin is not known yet.
- Backlight current sinks: 0xA0700C00 bit 0 = mode; channel 1 = 0xA0700C10, channel 2 = 0xA0700C20; bit 0 = on, bits 6:4 = level 0-7. Bit 3 (bias) is from the X10i project, not confirmed here.
From the MAXVI X10i project (same SoC, worked on that phone): LCD pins 45-49 in mode 1, 4-wire serial, clock setup before use.

Plan, all from RAM, one test each:
1. `lighttest`: which channel lights which screen. **Done 2026-12-29:** channels 1 and 2 each light the MAIN screen (levels 2 and 4 tried). Neither lights the outer screen or keys. 0xA0700C00 read 0x00A1 with bit 0 set, so 0x00A0 is probably its boot value.
2. Set up the LCD controller and read the panel IDs. Shows which drivers this phone needs.
3. Extract that driver's init table from this ROM, fill the main screen with one colour.
4. Keypad scan, then PSRAM. After that a launcher or the X10i Doom port becomes realistic.

## Main screen test (2026-12-29)
- Boot-time pin table in ROM at 0x10095624 (direction, pulls, outputs, then 7 mode words at 0x1009564C). Pins 45-49 are mode 1 outputs = main LCD bus, 45 high at boot. Pin 44 is an input.
- GPIO1 is the chip-select variable (0x10095669 = 0x81): firmware drives it low for outer-panel work, high for main-panel work.
- Expected IDs: GC9306 = 0x9306; ILI9341 = 0x9341 or 0x9300; outer GC9102D = 0x9102, GC9106 = 0x9106.
- `ramtest/screentest`: four bars (red, green, blue, white) using standard MIPI commands only, then reads IDs. Every write logged offline: LCD, LCD clock, GPIO1, pins 45-49, backlight, plus the X10i PLL setup. No flash or memory-controller access. **Ran on phone 2026-12-29: owner saw red, green, blue, white top to bottom.** So pins, timing, clock, RGB order, MADCTL 0 and generic init all work. ID lines not received yet.

## Keypad test (2026-12-29)
- Keypad registers 0xA00D0004-0xA00D0014, five 16-bit words (this ROM references 0xA00D0000 at 0x1001F31C). X10i: a cleared bit means pressed. Its key map does not carry over; this phone's map must be measured.
- `ramtest/keytest`: PC-driven. Phone program draws text and returns raw key registers, the PC asks for each key in turn. Simulated only. **Pending on phone.** The red key is left out because it is also the power key.
- First `keytest` run (photo): text drawn correctly but mirrored left-right, and yellow showed as cyan, so red and blue are swapped. **Correction:** MADCTL must be 0x48, not 0. This ROM uses 0x48 in its ILI9341 driver (0x100292BE) and in the driver at 0x1002F09C (next to the GC9306 name). Fixed in `screen.h`; not yet confirmed on the phone. The owner's earlier "rgb then white" was a tentative reading.
- Buttons (owner's photos): inside: two dash soft keys, 4 arrows + middle, green, red/power, camera, envelope, music, 1-9 * 0 #. Outside, under the outer screen: green and red. `keytest` prompts now use these names; edges: volume up, volume down, torch. The outside red key is asked last; the inside red (power) key is left out.
- **keytest passed on the phone 2026-12-29:** text readable, colours correct with MADCTL 0x48. 28 keys mapped, all distinct: `ramtest/keymap.h`.
- **Main screen is a GC9306** (ID 0x9306 from two of the three reads; the ILI9341 read returned nothing useful).
- Inside red key = hang up + power. On the X10i it is not in the key matrix, so it should come from the power chip.

## Memory (PSRAM)
- This phone's bootloader: PSRAM setup at 0x70006D28 (dump 0x1528), parameters from the table at dump 0x8C4: GENA 0x11, RDCT 0x1, IOA/IOB 0x10001, DSRAM 0x5000, 0xA0050158 = 0x1001, ARBA 0x5431, ARBB 0x5009, ARBC 0x5046. Fallback if the X10i sequence fails.
- `ramtest/memtest`: X10i PSRAM sequence, two full 4 MB write/verify passes, then watches power-chip registers read-only for the red key. Refuses to write unless flash has been mapped away from address 0. **Passed on the phone 2026-12-29:** both passes clean over the full 4 MB. Red key = 0xA0700A80 bit 14, 0 while held.

## Menu and Doom port (`digni/`, started 2026-12-29)
- Copy of the MAXVI X10i loader (MIT, Doom engine GPL-2.0), changed for this phone: GC9306 init and timing, GPIO1, key map, red key (menu: restart phone; Doom: back to menu), USB through the boot ROM table instead of fixed addresses. SD controller address and pins 31-36 match this phone's firmware. SD card itself not tested yet.
- `digni/digni/menu stage1.bin loader_shell.bin [program.elf]` starts it. **Ran on the phone 2026-12-29:** menu shown and the card's `Photos` folder listed, so SD reading works. Folders look empty because only `.elf` files and folders are listed.
- Menu build works (16,084 bytes, 1,160 bytes of stack left). Doom build needs `arm-none-eabi-newlib`. Doom also needs `doom1.wad` (shareware) and `DOOM.ELF` in the card's main folder. No sound; no saving.
- Doom built 2026-12-29: `digni/build/phone/doom.elf`, 317,304 bytes, 355 KB of its 1 MB window free. The enum-size linker warnings come from newlib. **Runs on the phone (owner, 2026-12-29).** Speed and controls not assessed yet. Needs `doom1.wad` (shareware 1.9 is 4,196,020 bytes, MD5 f0cefca49926d00903cf57551d901abe) in the card's main folder.
- Doom views (2026-12-29): arrows and the 1-9 block now turn with the picture. Envelope key cycles sideways / sideways other way (panel MADCTL 0x88) / upright 240x180. Key and picture logic tested on the PC; not yet on the phone. New `doom.elf` is 318,604 bytes; the card still has the older one.
- First cable upload of Doom failed on the phone (`usb_send ... TIMEOUT`): the PC sent data while the phone was still printing, and the boot ROM's USB output blocks until read. `host.c` now sends only after a finished log line; the fake phone now enforces this and reproduces the old failure. **Fix confirmed on the phone:** 318,604 bytes sent, Doom started and a level loaded.
- Owner wants Doom upright (portrait), so view 2 is now the default; envelope cycles upright, sideways, sideways other way.
- First speed figures (sideways view): 10 frames drawn to the screen in 1079 ms (108 ms each), 10 title frames in 2064 ms, 10 level frames in 2680 ms, so about 4 frames per second in a level. Drawing to the screen is about 40% of that.

## Starting without the PC (2026-12-29)
Upright Doom confirmed by the owner. Study and staged plan in `PLAN-start-without-pc.md`. No flash writes made.
- First upright build on the phone: 151 ms to draw a frame (108 ms sideways), because the conversion ran from slow PSRAM. A level measured 7685 ms for 10 frames, but one sample may include other work. Upright drawing moved into the menu program (on-chip RAM), straight to the panel, 240x180 only: `digni/digni/upright.h`, requested with height -200. **The menu and `doom.elf` must be used together from now on**: this doom.elf (318,528 bytes) shows nothing upright with an older menu. Menu is 16,252 bytes, 992 bytes of stack left. PC tests pass; speed not yet measured on the phone.

## Snake and PC-free menu (2026-12-29)
- `digni/apps/snake.c` -> `build/phone/snake.elf` (3,124 bytes). Rules tested on the PC over 1.9 million steps, full-board wins included. New apps go in `digni/apps/`, built with `apps/build_apps.py`, then copied to the card.
- `build/phone/loader_flash.bin`: menu that never waits for USB. Red key restarts the phone; no card offers a retry.
- `boot/boot.c`: start-up check, 332 bytes. `boot/make_images.py` writes two blocks as files: A (20 KB at 0x348000, empty area) and B (4 KB at 0xA000, where only bytes 0xA5D0-0xA5D2 change), plus the original of B for restoring. It refuses to run unless the backup checksum matches. **Nothing written to the phone.** No flash-writing tool has been prepared yet.
- Owner reports Snake and the PC-free menu both work on the phone (RAM only, 2026-12-29).

## Test write (run 2026-12-29: owner reports SUCCESS)
- `flashtest/writetest payload.bin ../dumps/dump1.bin`: checks the flash chip and compares 0-0x3A8FFF with the backup, then asks for the word WRITE, writes a pattern to the empty block 0x350000-0x350FFF, reads it back, erases it, and compares everything again. All program and erase calls go through `guard()`, which refuses any other address.
- Simulated: normal run, answer no, different phone, block in use, wrong chip, write-protected chip, chip stops answering, other data changed. All behaved as intended.
- Owner decided 2026-12-29 to go ahead without a second backup copy, after being told the risk. USB mode: phone switched off, just plug in, no key. The system log shows the test started at 23:25:27 and the phone connected 8 s later; its output was not captured.

## Installer (2026-12-29)
Run inside `flashtest/`: `sudo ./install menu | start | restore | remove`. Each mode may only touch its own range (menu area 0x348000-0x34CFFF, or the 4 KB block at 0xA000), reads the phone first, stops unless the rest of 0-0x3A8FFF equals the backup, asks for a typed word, verifies, and compares everything again.
- Simulated: menu, repeat, start (only 3 bytes change), restore, remove (ends identical to the backup), wrong word, different phone, protected chip, a bad write retried, and power loss with the start-up block erased followed by a full recovery.
- Status on the phone: **menu installed 2026-12-29** (SUCCESS seen in the terminal: five blocks verified, rest of the system area identical to the backup). Rehearsal from flash passed on the PC side. `install start` run 2026-12-29 with the owner typing START: block 0x00A000 verified. **Confirmed by the owner:** the phone starts normally, and CAMERA held at power-on opens the menu without a PC.
- Bug found by the owner 2026-12-29: the menu restarted at once because POWER (= inside red key) was still held from switching on. Fixed: the red key only counts after it has been released for about 50 ms, and needs about 30 ms of steady press. New `loader_flash.bin` is 13,488 bytes.
- `install menu` can now update the stored menu while CAMERA start is active: it writes 0x349000-0x34CFFF only, never the start-up check or 0xA000. An interrupted update leaves the phone starting normally (checksum). **Update installed on the phone 2026-12-29** (SUCCESS seen in the terminal). Owner has not yet confirmed that the menu stays open.
- The bootloader contains a power-hold routine (0x10006480), so releasing POWER should not switch the phone off.
- Owner 2026-12-29: with POWER held the menu now stays, but the phone switched off when POWER was let go. Cause: the power-hold flag is set by the normal software later than our menu starts. `digni/digni/power.h` repeats the phone's own steps (RTC unlock, BBPU |= 0x430C, check bit 2); the menu shows "POWER NOT HELD" if it does not stick. PC-free menu only. Tested against a model. **Confirmed on the phone 2026-12-29: it stays on.**

## DigniOS 1.0 (written 2026-12-29 while the owner was away; PC-tested only)
- `digni/os/`: home screen, 6 drawn wallpapers (or WALL.JPG / a photo), Photos, Pages (offline HTML/text reader), Files, Snake, Blocks, 2048, Bricks, Mines, Doom, Calc, Watch, Light, Settings, Phone (restart), Off. Built by `apps/build_apps.py` into `build/phone/os.elf` (about 61 KB), copied to the card as `OS.ELF` with `Pages/`.
- Not possible here: calls, texts and internet. They need the radio software inside the normal firmware.
- Simulator: `os/host/sim.c` runs scripts and saves screenshots. 16,000 damaged photos and pages tried without a crash.
- New menu for the phone (`loader_flash.bin`, 14,140 bytes): starts `/OS.ELF` by itself (hold * to skip), can launch programs for the OS and return to it, has a fast partial screen update (ABI 1.4), and restores the right screen direction after an app (was 0, must be 0x48).
- Start button is now MUSIC (register 4 bit 15) instead of CAMERA. This changes the start-up check, so it needs `install upgrade` (one run: button off, new version, button on). Simulated with interruptions at four points; every one recovered. **Not yet run on the phone: the phone still has the CAMERA version.**
- Unproven on the phone: clock registers (read only), year base 2000, switching off from the OS, the OS's own SD access, screen speed.
- 2026-12-30: owner reports the power-hold problem again with the CAMERA menu. Likely cause: the clock chip's power keys (0xA0710050 = 0xA357, 0xA0710054 = 0x67D2) are lost when the battery is out for a while (it was out to move the SD card), and without them the hold does not stick. The normal phone writes them back at start. `power.h` now also does the reload and the keys, sets a default time only if the keys were lost and the clock is nonsense, and retries up to 1000 times like the firmware. Included in the pending `install upgrade` (menu 14,364 bytes). Tested against a model. **`install upgrade` run on the phone 2026-12-30: all blocks verified. Owner confirms DigniOS opens with MUSIC + power and stays on.** Workaround: start the normal phone once first.

## Boot menu and videos (2026-12-30, PC-tested only)
- Boot menu (`digni/digni/choose.h`) appears when POWER is still held as the phone starts: 1 Phone, 2 DigniOS, 3 Simple menu. Starts the phone after 5 seconds. Restarts, alarms and the charger do not hold POWER, so they go straight to the phone; the menu's Phone choice works the same way (wait for release, then restart). MUSIC + power still goes straight to DigniOS. Needs `install upgrade`. Simulated.
- Risk to check on the phone: whether POWER still reads as held that early. If not, the menu simply never appears; MUSIC still works.
- Videos app: `.dgv` (160 wide, 256 colours, made with `digni/tools/make_video.py`) and Motion-JPEG `.avi`. No sound. 48 damaged videos tried without a crash. Speed on the phone unknown.
- Not feasible now: audio, FM radio, camera, filming (no drivers); calls and Bluetooth (closed radio software).

## Flashlight search (2026-12-30)
- Pin table variables at 0x10095668. The "lights" routine at 0x10033560 uses pin 0 for device 1 (probably the outer screen backlight) and pin 2 for device 2. Pin 3 is set by three small on/off functions (maybe the speaker amplifier), pin 8 by one (0x1005CFF2). Unknown which is the flashlight.
- `ramtest/lightfind`: switches pins 2, 0, 8, 3 high and low one at a time and restores them. RAM only. **Run on the phone 2026-12-30, corrected by the owner: pin 3 = flashlight, pin 2 = small light, pin 0 = outer screen backlight, pin 8 = nothing visible.** All on when high.
- DigniOS now has flashlight, small light and outer screen light (Light app; TORCH button works everywhere, also with the screen dark). Copied to the SD card and verified 2026-12-30; not yet confirmed on the phone.
- Boot menu: `install upgrade` run on the phone 2026-12-30, all blocks verified. Owner confirms all three choices work, and the flashlight and videos too.

## Outer screen (2026-12-30)
- 128x160. Same LCD controller: commands 0xA0450FA0, data 0xA0450FB0, chip select = GPIO1 low, light = GPIO0 high, reset shared with the main screen. Panel ID from registers DB/DC (0x9102 or 0x9106).
- Full start-up tables for GC9102D, GC9106 and NV3021 extracted by `analysis/outer.py` into `ramtest/outer_tables.h`. Directions used by the firmware: C0, D0, 90.
- `ramtest/outertest`: reads the ID, starts the panel with its table, draws four stripes and 12:34. RAM only. Checked against a model panel. **Works on the phone 2026-12-30: ID 0x9106 = GC9106, picture, direction and colours all right first time.**
- DigniOS 1.1 (2026-12-30): `digni/os/outer.c`, clock on the outer screen (Digital, Analog, Big numbers, Off; Settings -> Outer clock). Redrawn once a minute. Outside green or red key lights it for 8 seconds, also with the main screen dark. Shows "BUSY" while Doom runs. `os.elf` 71,952 bytes. PC-tested; copied to the SD card. Owner confirms it works on the phone (2026-12-30).

## Battery and flip sensor (2026-12-30)
- Owner: the outer clock works with the outside buttons but does not light by itself when the flip closes (DigniOS cannot see the flip yet). Also wants a battery indicator on both screens.
- Battery converter, from this ROM: clock 0xA0730010 = 4 (off: 0xA073000C = 4), sensing switch 0xA0700A28 bits 6:4 = 7 (0x1000F43C via field table 0x10088C38), set-up 0xA079000C = 0x300, read: 0xA0790004 = 0 then 1 << channel, wait for 0xA079000C bit 0 = 0, value (10 bit) at 0xA0790010 + 4 * channel. 0xA0700094 high byte = 0x64 in the firmware's set-up; meaning unknown.
- GPIO input levels at 0xA0020400/410 (assumed from the register spacing). Pull registers 0xA0020100/110 and 0xA0020500/510, values 0x1F400 / 0x10113F.
- `ramtest/sensetest`: reads channels 0-8, then finds which pin, key or power-chip bit follows the flip over two open/close rounds. RAM only, restores what it changes. **Run on the phone 2026-12-30:** channel 0 = 695.3 (battery, about 3.80 V at 5600 mV / 1024), 1 = 709.0 (charge current side), 2 = 185.1 (charger voltage, cable in). **Flip sensor = pin 52: 1 open, 0 closed** (with its pull-up on).
- DigniOS 1.2 (2026-12-30): battery percentage and icon on the home screen, app menu and outer clock (blue = plugged in). Percentage is an estimate from the voltage, not calibrated for this battery. Closing the flip turns the main screen off and lights the outer clock for 8 seconds; opening goes on where it was, also in games and videos. The sensor only counts after it has reported "open" once. Not in Doom. PC-tested; copied to the SD card. Owner confirms it works on the phone (2026-12-30).

## Where things stand (end of 2026-12-30)
- On the phone: boot menu (Phone / DigniOS / Simple menu), MUSIC + power straight to DigniOS. Undo: `flashtest/install restore`, then `install remove`.
- On the SD card: DigniOS 1.2, Snake, Doom, pages, videos.
- Ideas not started: remember settings and high scores (needs writing to the card), faster Doom (cache), sound, a DigniOS shortcut inside the normal phone.
- The only backup of the phone is `dumps/` in this workspace.

## Boot fault diagnosis (started after 2026-12-30; NO flash writes without the owner's yes)
- Symptoms (owner): normal phone starts rarely, charging screen sometimes, MUSIC + POWER also black. No pattern. Nothing written since `install upgrade` at 00:31 on 2026-12-30.
- Installer ranges confirmed: 0x00A000-0x00AFFF (3 bytes differ from original: 0xA5D0-0xA5D2) and 0x348000-0x34CFFF. `writetest` also wrote and erased 0x350000-0x350FFF. Expected image sha256 (original data area) b152a369915dfe532bd82070713a7bd26ac882c489a864728e4b6a06e3757f24.
- dump1/dump2 still match SHA256SUMS.
- Code faults found so far, neither proven to be the cause: (1) DigniOS has no low-battery cut-off, keeps the CPU running with the screen dark, and Off was never confirmed; (2) `power.h` writes the clock chip's power keys (0xA357/0x67D2) if missing, but the normal firmware uses those keys to decide whether the clock chip still needs its first-time set-up, so it may skip it. That state can survive restarts.
- Next: owner runs `dump.sh after1` and `dump.sh after2`.
- `after1` (2026-12-30 13:35, sha256 8372f2e7...): everything from 0x000000 to 0x3A9FFF and the last 8 KB is exactly the expected installed image. Only the phone data area differs (46,117 bytes in 46 of 84 blocks, 0x3AA000-0x3FDFFF). USB connection stable for the whole dump. Compare with `analysis/compare_after.py NAME`.
- `after2` is identical to `after1`; the originals still match. Flash contents ruled out as the cause as far as a read can show. Boot-sector marks in the data area: 6 before and 6 now, no obvious structural damage (contents not examined).
- Confirmed in the ROM (0x1001F9A4, 0x100202D8): the normal firmware reports "first power-up" only if the clock-chip keys are missing. Our `power_hold()` writes them first, so after a full loss the firmware's first-time clock set-up can be skipped. To fix: do not write the keys.
- Since the boot menu, every hand-started boot goes: start-up check -> our menu (both backlights at full) -> watchdog restart -> normal phone. That adds load and a restart to each start.
- Earlier battery reading was taken while charging: charge side 709 against battery 695 on the converter, so 3.80 V was higher than the resting voltage.
- `ramtest/powercheck`: battery voltage at rest and under load, clock-chip registers (read only), then a live voltage display that keeps running with the cable out while POWER is held. RAM only. **Pending on phone.**
- `powercheck` on the phone, cable in (2026-12-30): battery 3942 mV, 3922 mV with all lights on (20 mV drop), charge side about 77 mV above the battery. Clock-chip keys present, power latch register 0x0000, phone clock 2023-01-01 09:26:10, so the clock had been reset at some point (our code would have set 2027). Unplugged part: waiting for the owner.
- Unplugged part: owner says it went black when they let go of the red key, i.e. it stayed on from the battery while held (voltages not reported).
- **New leading suspect: our stored menu can hang before the screen starts.** boot.c switches the watchdog off, power_hold() latches the power on, then set_plls() reprograms clocks that may already be running and enable_psram() has two waits with no time limit (EMI_CTRL_DLLV). A hang there = black screen, power button does nothing, battery drains until it is taken out. Not proven on the phone.
- `install restore` rehearsed on after1: changes only 0xA5D0-0xA5D2, phone data untouched, also recovers after an interruption. **Run 2026-12-30 with the owner's yes: SUCCESS seen in the terminal.** The original start-up block is back; our menu is still stored at 0x348000 but nothing starts it. Waiting for the five-start test.
- (Written before the music-only version below.) Do NOT run `install start` or `install upgrade` with the old menu. Fix first: keep the watchdog on until the menu is running, put a time limit on every wait, do not reprogram clocks and memory that the bootloader has already started, do not write the clock-chip keys, switch off at low battery. Then test from RAM.

## Music-only start, freeze-proof (prepared 2026-12-30, PC only, NOT installed)
- Owner asked for the hold-music start instead of the boot menu. Power alone, charger, alarms and restarts never run our menu.
- `boot.c`: only MUSIC; watchdog set to 10 s and ON (0xA0030004 = 640 << 5 | 8, 0xA0030008 = 0x1971, 0xA0030000 = 0x2205). Menu: time limits on both memory waits, memory check, power latched only after the screen works, clock-chip keys only checked, watchdog off once the menu runs. Clocks and memory are still set up again: a freeze is still possible, but should now end in a restart.
- DigniOS 1.3 (`os.elf` 75,336 bytes, not on the card yet): switches off after about 30 s below 3.5 V unplugged, or after 20 minutes dark. Doom has no cut-off. Off itself is still unconfirmed on the phone.
- Tests now live in `digni/tests/` (boot_test.c, power_test.py, os_test.sh). Install rehearsed on after1 + restore: `install menu`, then `install start`; `install restore` undoes it.
- Order: five-start test, RAM test of the new menu over USB, then ask for a yes for each write.
- **Five of five normal starts worked after restore (owner, 2026-12-30).** Strong evidence that our start-up menu caused the boot fault. The exact freeze was never caught.
- RAM test of the new menu, run 1 (owner): DigniOS opened and stayed on without the cable. The Phone icon switched the phone OFF instead of restarting it; holding power afterwards is the way back. So the 0x1209 restart does not always end in a running phone. The same may happen when the 10-second watchdog fires: off, not stuck.
- `install menu` with the freeze-proof menu run 2026-12-30 with the owner's yes: SUCCESS, five blocks verified. Start-up block still original, so nothing starts it. `install start` NOT run; needs a separate yes.
- DigniOS 1.3 (75,408 bytes) copied to the SD card and verified 2026-12-30. Its battery cut-offs have not run on the phone yet.
- `install start` run 2026-12-30 with the owner's yes: SUCCESS, 0x00A000 verified. MUSIC + power opens the freeze-proof menu; power alone starts the phone. Normal starts worked before this write. Waiting for five normal and five music starts. If a normal start fails: `install restore`.

### Result of the start test (2026-12-30)
Asked for five normal starts (power) and five music starts (music + power), no cable, SD card in.
Owner's answer: "everrything works". No failures reported.
Still unconfirmed: starts after a night switched off, the DigniOS Off button, the 1.3 battery
cut-offs, and whether the battery charges while DigniOS runs. Doom has no battery cut-off.
Undo if normal starts ever fail again: `sudo ./install restore` in flashtest/.
