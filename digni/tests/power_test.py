"""Turns digni/power.h into explicit reads/writes and runs it on a model of the clock chip."""
import re, subprocess, os, tempfile
s = open('digni/power.h').read(); s = re.sub(r'#ifndef RTC16.*?#endif\n', '', s, flags=re.S); s = re.sub(r'(?m)^(\s*)RTC16\(([^)]*)\) = (.*?);', r'\1wr(\2, \3);', s).replace('RTC16(', 'rd(')
C = r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint16_t live[64], sh[64]; static uint8_t pend[64]; static int st, busy, sc, stray;
static uint16_t rd(int o) { if (busy > 0) busy--; return o == 0 ? (live[0] & ~0x40) | (busy > 0 ? 0x40 : 0) : live[o / 2]; }
static void wr(int o, uint16_t v) { if (o == 0x74) { busy = 5; if (pend[0x34]) { st = sh[0x34] == 0x586a ? 1 : sh[0x34] == 0x9136 && st == 1 ? 2 : 0; } if (pend[0] && st == 2 && sh[0] >> 8 == 0x43 && sc != 2) live[0] = sh[0] & 0xdf; memset(pend, 0, sizeof pend); return; } if (o != 0 && o != 0x68) stray++; sh[o / 2] = v; pend[o / 2] = 1; }
%s
int main(void) { const char *n[] = { "normal", "clock chip lost power", "latch refuses" }; int want[] = { 1, 2, 0 }, bad = 0; uint16_t was[64];
 for (sc = 0; sc < 3; sc++) { memset(live, 0, sizeof live); st = busy = stray = 0; live[0] = 1; live[0x28] = sc == 1 ? 0x1234 : 0xa357; live[0x2a] = 0x67d2; live[14] = 14; memcpy(was, live, sizeof was);
  int r = power_keys_ok() ? power_hold() : 2, same = !memcmp(was + 1, live + 1, sizeof was - 2), ok = r == want[sc] && same && !stray && (r != 1 || (live[0] & 4)); bad += !ok;
  printf("%%-22s -> %%s, keys and time untouched %%s\n", n[sc], r == 2 ? "start the phone first" : r ? "stays on" : "warning", ok ? "ok" : "WRONG"); } return bad; }
''' % s
with tempfile.TemporaryDirectory() as t:
    open(t + '/a.c', 'w').write(C); subprocess.run(['gcc', '-w', '-O1', '-o', t + '/a', t + '/a.c'], check=True); raise SystemExit(subprocess.run([t + '/a'], timeout=40).returncode)
