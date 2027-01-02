/* Host test for the Game Boy player: run a ROM for a few frames and write
 * the last frame as a PNG so the picture can be checked.
 *
 *   gcc -O2 -Wall -Wextra -Iinclude -Ivendor/stb tests/gb_player_test.c source/gb_player.c -o /tmp/gb_player_test
 *   /tmp/gb_player_test game.gb out.png game.sav
 */
#include "gb_player.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

static unsigned char rgb[GB_PLAYER_WIDTH * GB_PLAYER_HEIGHT * 3];

static void dump(const char *path)
{
    const uint32_t *fb = gb_player_framebuffer();
    for (int i = 0; i < GB_PLAYER_WIDTH * GB_PLAYER_HEIGHT; ++i) {
        const uint32_t p = fb[i];
        rgb[i * 3 + 0] = (unsigned char)((p >> 24) & 0xFF);
        rgb[i * 3 + 1] = (unsigned char)((p >> 16) & 0xFF);
        rgb[i * 3 + 2] = (unsigned char)((p >> 8) & 0xFF);
    }
    stbi_write_png(path, GB_PLAYER_WIDTH, GB_PLAYER_HEIGHT, 3, rgb, GB_PLAYER_WIDTH * 3);
}

int main(int argc, char **argv)
{
    const char *rom = argc > 1 ? argv[1] : "2048.gb";
    const char *out = argc > 2 ? argv[2] : "frame.png";
    const char *sav = argc > 3 ? argv[3] : "test.sav";
    const int frames = argc > 4 ? atoi(argv[4]) : 240;
    const int press_start = argc > 5 ? atoi(argv[5]) : 1;
    if (!gb_player_load(rom, sav)) {
        printf("load failed: %s\n", gb_player_error());
        return 1;
    }
    printf("title: [%s]\n", gb_player_title());
    for (int f = 0; f < frames; ++f) {
        /* Press Start around frame 60, then A, to get past a title screen. */
        uint8_t buttons = 0xFF;
        if (press_start && f >= 60 && f < 66) buttons &= (uint8_t)~0x08; /* Start */
        if (press_start && f >= 100 && f < 108) buttons &= (uint8_t)~0x01; /* A */
        gb_player_set_buttons(buttons);
        gb_player_run_frame();
    }
    dump(out);
    gb_player_flush_save();
    gb_player_close();
    printf("wrote %s\n", out);
    return 0;
}
