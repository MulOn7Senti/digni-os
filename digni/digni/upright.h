/* Upright Doom picture: 320x200 palette indices -> 240x180, sent straight to the panel (rows 70..249).
 * Runs from on-chip RAM and skips the framebuffer.  line = 320-byte buffer and pal = 256 colours, both on-chip. */
static void digni_show_upright(const uint8_t *src, const uint16_t *pal, uint8_t *line)
{
    int y, x, i, ninth = 0;

    lcd_set_window(0, 70, 239, 249);
    for (y = 0; y < 180; y++) {
        const uint32_t *sw = (const uint32_t *)src;
        const uint8_t *p = line;

        for (i = 0; i < 80; i++) {
            ((uint32_t *)line)[i] = sw[i];
        }
        for (x = 0; x < 80; x++) {              /* 4 source pixels -> 3 on screen */
            for (i = 0; i < 3; i++) {
                unsigned c = pal[*p++];

                lcd_dat((uint8_t)(c >> 8));
                lcd_dat((uint8_t)c);
            }
            p++;
        }
        src += 320;
        if (++ninth == 9) {                     /* 200 rows -> 180: skip every tenth */
            ninth = 0;
            src += 320;
        }
    }
}
