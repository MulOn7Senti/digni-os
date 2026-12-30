"""Builds the .elf apps in this folder."""
import os, sys
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(os.path.dirname(H), 'tools'))
import build_phone_stage2 as bp
g = bp.find_gcc(); os.makedirs(bp.OUT, exist_ok=True)
bp.build_app(g, 'snake', os.path.join(H, 'snake.c'))
import subprocess
o = os.path.join(os.path.dirname(H), 'os'); R = os.path.dirname(H); full = os.path.join(bp.OUT, 'os_full.elf'); out = os.path.join(bp.OUT, 'os.elf')
cmd = [g, '-march=armv5te', '-mfloat-abi=soft', '-mno-unaligned-access', '-marm', '-O2', '-std=gnu99', '-ffreestanding', '-fno-builtin', '-fno-common', '-fno-stack-protector', '-fno-strict-aliasing',
       '-fsigned-char', '-fwrapv', '-Wall', '-Wno-misleading-indentation', '-Wno-parentheses', '-Wno-array-bounds', '-DSD_BUF_BASE=0x300000u', '-I' + os.path.join(R, 'loader/include'), '-I' + os.path.join(R, 'tools/stage2'),
       '-T', os.path.join(R, 'sdk/ld/app_compact.ld'), '-nostdlib', '-nostartfiles', '-Wl,--build-id=none', '-Wl,-e,_start', '-Wl,--defsym=IMAGE_BASE=0x00200000', '-Wl,-n', os.path.join(R, 'sdk/crt0/crt0.S')]
cmd += [os.path.join(o, f) for f in ('apps.c', 'games.c', 'gfx.c', 'jpeg.c', 'video.c', 'outer.c', 'main.c', 'hw_phone.c')] + [os.path.join(R, f) for f in ('tools/stage2/fat_ro.c', 'tools/stage2/sd_x10i.c', 'loader/src/mv_font8x8.c', 'loader/src/mv_string.c')] + ['-lgcc', '-o', full]
r = subprocess.run(cmd, capture_output=True, text=True); sys.stderr.write(r.stderr[-3000:]); assert r.returncode == 0
for s in bp.load_segments(g, full): assert s['vaddr'] >= 0x200000 and s['vaddr'] + s['memsz'] <= 0x300000; print('  os LOAD 0x%x..0x%x' % (s['vaddr'], s['vaddr'] + s['memsz']))
bp.run([bp.tool(g, 'arm-none-eabi-objcopy'), '--strip-all', full, out]); b = bp.normalize_empty_phdrs(open(out, 'rb').read()); open(out, 'wb').write(b); print('os.elf: %d bytes' % len(b))
