/* Boot menu, shown when the phone is switched on by hand. Uses only drawing, keys and a clock, so it works without a card.
 * Returns 0 phone, 1 DigniOS, 2 simple menu. Starts the phone by itself after 5 seconds: that must stay the default,
 * because only the normal phone can make calls. */
static int boot_choose(void)
{
    static const char *const name[3] = { "Phone", "DigniOS", "Simple menu" }, *const info[3] = { "Calls, texts, alarms", "Games, photos, pages", "Start any .ELF file" };
    int sel = 0, counting = 1, i, key, last = -1, draw = 1;
    uint32_t t0 = CH_MS();

    for (;;) {
        int left = 5 - (int)((CH_MS() - t0) / 1000u);

        if (counting && left <= 0) {
            return 0;
        }
        if (draw || (counting && left != last)) {
            static char s[] = "Phone starts in 0";

            last = left;
            s[16] = (char)('0' + left);
            CH_FILL(0, 0, 240, 320, 0x0862);
            CH_TEXT(12, 14, 2, "DIGNI FLIP", 0xFFFF, 0x0862);
            CH_TEXT(12, 38, 1, "Choose what to start", 0x8C71, 0x0862);
            for (i = 0; i < 3; i++) {
                uint16_t bg = i == sel ? 0x2C99 : 0x2147;
                static char n[2];

                n[0] = (char)('1' + i);

                CH_FILL(10, 64 + i * 62, 220, 54, bg);
                CH_TEXT(20, 80 + i * 62, 2, n, 0xFEC7, bg);
                CH_TEXT(48, 74 + i * 62, 2, name[i], 0xFFFF, bg);
                CH_TEXT(48, 98 + i * 62, 1, info[i], 0xC618, bg);
            }
            CH_TEXT(12, 268, 1, counting ? s : "MIDDLE = start", 0xFEC7, 0x0862);
            CH_TEXT(12, 288, 1, "UP/DOWN or 1 2 3", 0x8C71, 0x0862);
            CH_SHOW();
            draw = 0;
        }
        key = CH_KEY();
        if (key != MV_KEY_NONE) {
            counting = 0;
            draw = 1;
        }
        if (key == MV_KEY_UP) {
            sel = sel == 0 ? 2 : sel - 1;
        } else if (key == MV_KEY_DOWN) {
            sel = sel == 2 ? 0 : sel + 1;
        } else if (key == MV_KEY_OK || key == MV_KEY_SOFT1) {
            return sel;
        } else if (key >= MV_KEY_1 && key <= MV_KEY_3) {
            return key - MV_KEY_1;
        }
        CH_WAIT(5);
    }
}
