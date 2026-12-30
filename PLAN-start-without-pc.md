# Starting Doom without the PC

Status 2026-12-30: **Step A is installed and works (MUSIC + power opens DigniOS from the SD card).** Undo: `flashtest/install restore`, then `install remove`. Step B (key inside the normal phone) not started. Every further write needs the owner's yes.

## What the owner gets
1. **Step A:** hold a chosen key while switching the phone on, and the Doom menu starts instead of the normal phone.
2. **Step B:** hold a chosen key in the normal phone, and it restarts into the Doom menu.
3. **A real icon in the phone's menu: not planned.** The menu's app table has not been found, on this phone or by the X10i project.

In all cases Doom takes over the whole phone. Calls, texts and alarms do not work until it is closed, and closing it restarts the phone.

## Why it looks possible
| Finding | Evidence |
|---|---|
| The main firmware carries no signature | its header at 0xA000 has signature type 0 and length 0. Only the two bootloaders have one, and we would not touch them |
| The chip runs our unsigned code over USB | every RAM test so far |
| 388 KB of flash is empty | 0x348000-0x3A8FFF is all FF. The firmware's own table puts storage at 0x3AA000, length 0x54000. The menu needs 16 KB |
| The startup code is readable | reset pointer at 0xA5D0 holds 0x1000A670 (ARM code) |
| The key-reading code is readable | one function, 0x1001F31C, reads the keypad registers |

## Not proven yet
- That the bootloader or firmware does not check the main code some other way.
- That nothing ever writes to the empty area.
- That the menu starts cleanly after the bootloader has switched on the cache (0xA0530000) and memory protection (0xA0540000). They were off in all our tests, and the menu uses the same on-chip RAM. The bootloader has its own routine that turns both off (0x10002BE4); the start-up check repeats those steps.
- That the key registers are already readable that early after switching on.
- Flash writing and restoring on this phone. Never tried.

## Order of work
1. Second copy of `dumps/` on another drive, checked against `SHA256SUMS`. **Owner.**
2. Confirm which key gets the phone into USB mode. **Owner.** That is the way back if a change fails.
3. ~~Build the silent menu and the start-up check. PC only.~~ **Done 2026-12-29**, tested on the PC only. Start key: CAMERA. **Rehearsal passed:** owner reports the silent menu (and Snake) work on the phone, started from RAM.
4. **First write, asks first:** one 4 KB block inside the empty area. Read it back, erase it, compare the whole flash with the backup. Proves writing and restoring without touching the phone's software.
5. **Second write, asks first:** put the menu in the empty area. The phone still starts as before, because nothing points to it.
6. **Third write, asks first:** change the reset pointer (4 bytes at 0xA5D0; the whole 4 KB block at 0xA000 must be erased and rewritten). This is the risky one: if it is wrong, the phone will not start until that block is restored over USB.
7. Step B, the same way, only after Step A has worked for a while.

## Never written
Bootloaders (0x0-0x9FFF), and everything from 0x3A9000 up (settings, calibration, IMEI, personal data).
