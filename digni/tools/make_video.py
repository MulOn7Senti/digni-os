#!/usr/bin/env python3
"""Turn any video into a .dgv file for DigniOS (no sound). Needs ffmpeg.
usage: make_video.py input.mp4 [output.dgv] [frames per second, default 8]"""
import os, struct, subprocess, sys, tempfile
if len(sys.argv) < 2: sys.exit(__doc__)
src = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 else os.path.splitext(src)[0] + '.dgv'; fps = float(sys.argv[3]) if len(sys.argv) > 3 else 8
if not os.path.isfile(src): sys.exit('no such file: ' + src)
if not 1 <= fps <= 25: sys.exit('frames per second must be 1 to 25')
q = ['ffmpeg', '-v', 'error', '-y', '-i', src]
flt = "fps=%g,scale=160:-2:flags=lanczos,crop=160:'min(ih,160)'" % fps
with tempfile.TemporaryDirectory() as t:
    pal = os.path.join(t, 'p.png')
    subprocess.run(q + ['-vf', flt + ',palettegen=max_colors=256:reserve_transparent=0', '-frames:v', '1', '-update', '1', pal], check=True)
    prgb = subprocess.run(['ffmpeg', '-v', 'error', '-i', pal, '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], check=True, capture_output=True).stdout[:768].ljust(768, b'\0')
    size = subprocess.run(q + ['-vf', flt, '-frames:v', '1', '-f', 'rawvideo', '-pix_fmt', 'gray', '-'], check=True, capture_output=True).stdout
    h = len(size) // 160
    p = subprocess.Popen(q + ['-i', pal, '-lavfi', flt + '[v];[v][1:v]paletteuse=dither=bayer:bayer_scale=3', '-f', 'rawvideo', '-pix_fmt', 'pal8', '-'], stdout=subprocess.PIPE)
    n = 0
    with open(out, 'wb') as f:
        f.write(b'DGV1' + struct.pack('<HHII', 160, h, round(1e6 / fps), 0))
        idx = None
        while True:
            d = p.stdout.read(160 * h + 1024)               # ffmpeg's pal8 raw video: indices, then a BGRA palette
            if len(d) < 160 * h + 1024: break
            if idx is None:
                b = d[160 * h:]; f.write(b''.join(struct.pack('<H', (b[i*4+2] & 0xf8) << 8 | (b[i*4+1] & 0xfc) << 3 | b[i*4] >> 3) for i in range(256))); idx = 1
            f.write(d[:160 * h]); n += 1
        f.seek(12); f.write(struct.pack('<I', n))
    if p.wait() or not n: sys.exit('ffmpeg could not convert this file')
print('%s: %d frames, %.0f seconds, 160x%d, %.1f MB' % (out, n, n / fps, h, os.path.getsize(out) / 1e6))
