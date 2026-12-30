"""Builds the two flash blocks from the verified backup and proves nothing else would change. Writes files only."""
import struct, hashlib, os
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(H))
d = open(R + '/dumps/dump1.bin', 'rb').read()
assert hashlib.sha256(d).hexdigest() == '0866f39d60de1d5b46782b2b8e89ee8093a561f7203831d0163b5a52c881fdad'
boot = open(H + '/boot.bin', 'rb').read(); m = open(R + '/digni/build/phone/loader_flash.bin', 'rb').read()
m += bytes(-len(m) % 4); s = 0
for (w,) in struct.iter_unpack('<I', m): s = ((s << 1 | s >> 31) & 0xffffffff) ^ w
assert len(boot) <= 0x1000 and len(m) <= 0x4500
a = boot.ljust(0x1000, b'\xff') + b'DIGM' + struct.pack('<II', len(m), s) + m
a = a.ljust(-(-len(a) // 0x1000) * 0x1000, b'\xff')
assert set(d[0x348000:0x348000 + len(a)]) == {255}, 'target area is not empty'
b = bytearray(d[0xa000:0xb000]); assert struct.unpack_from('<I', b, 0x5d0)[0] == 0x1000a670
struct.pack_into('<I', b, 0x5d0, 0x10348000)
open(H + '/A_menu_at_0x348000.bin', 'wb').write(a); open(H + '/B_start_at_0x00a000.bin', 'wb').write(b)
open(H + '/B_original_at_0x00a000.bin', 'wb').write(d[0xa000:0xb000])
n = bytearray(d); n[0x348000:0x348000 + len(a)] = a; n[0xa000:0xb000] = b
diff = [i for i in range(len(d)) if d[i] != n[i]]; low = [hex(i) for i in diff if i < 0x348000]
print('A: %d bytes, 0x348000-0x%x' % (len(a), 0x348000 + len(a) - 1)); print('B: bytes that change below the empty area:', low)
assert all(0xa5d0 <= i < 0xa5d4 or 0x348000 <= i < 0x348000 + len(a) for i in diff) and 0x348000 + len(a) <= 0x3a9000
print('nothing outside these two places changes')
