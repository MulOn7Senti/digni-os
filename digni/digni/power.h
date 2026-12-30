/* Keep the phone switched on after POWER is let go. Same steps as this phone's own code:
 * unlock 0x100067a8 (0x586A, 0x9136), reload 0x100066cc (0x4320), latch 0x10006480 (BBPU |= 0x430C until bit 2 reads back).
 * The clock chip's two power keys are only CHECKED here. The normal phone uses them to see whether the chip needs its first
 * set-up, so writing them ourselves could make it skip that. */
#ifndef DIGNI_POWER_H
#define DIGNI_POWER_H
#include <stdint.h>
#ifndef RTC16
#define RTC16(o) (*(volatile uint16_t *)(0xA0710000u + (o)))
#endif
static void rtc_commit(void)
{
    uint32_t i;

    RTC16(0x74) = 1;
    for (i = 0; i < 200000u && (RTC16(0) & 0x40u) != 0u; i++) {
    }
}
static int power_keys_ok(void)          /* 0 = the clock chip lost power: only the normal phone may set it up again */
{
    return RTC16(0x50) == 0xA357u && RTC16(0x54) == 0x67D2u;
}
static int power_hold(void)             /* 1 = the phone stays on */
{
    volatile uint32_t w;
    int t;

    RTC16(0x68) = 0x586A;
    rtc_commit();
    RTC16(0x68) = 0x9136;
    rtc_commit();
    RTC16(0) = (uint16_t)((RTC16(0) & 0xFFu) | 0x4320u);
    rtc_commit();
    for (w = 0; w < 4000u; w++) {
    }
    for (t = 0; t < 1000; t++) {
        RTC16(0) = (uint16_t)((RTC16(0) & 0xFFu) | 0x430Cu);
        rtc_commit();
        for (w = 0; w < 4000u; w++) {
        }
        if ((RTC16(0) & 4u) != 0u) {
            return 1;
        }
    }
    return 0;
}
#endif
