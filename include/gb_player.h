#pragma once

/* Game Boy / Game Boy Color player for Worry's Retro service.
 *
 * Wraps Peanut-GB (vendor/peanut-gb, MIT) with a small front-end: a ROM
 * file on the SD card, a 160x144 RGBA8 framebuffer for the screen, the
 * joypad bits, and a .sav file next to the ROM. No sound yet. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Load a ROM file. save_path may be NULL (no saves). False on failure; the
 * reason is in gb_player_error(). */
bool gb_player_load(const char *rom_path, const char *save_path);
void gb_player_close(void);
bool gb_player_active(void);

/* Advance the emulator by one frame (about 16.7 ms of game time). */
void gb_player_run_frame(void);

/* Buttons down this frame: the Peanut-GB JOYPAD_* bits (0x01 A, 0x02 B,
 * 0x04 Select, 0x08 Start, 0x10 Right, 0x20 Left, 0x40 Up, 0x80 Down). */
void gb_player_set_buttons(uint8_t buttons);

/* 160x144 pixels, packed as RGBA8 for ui_picture_set(). */
const uint32_t *gb_player_framebuffer(void);
#define GB_PLAYER_WIDTH 160
#define GB_PLAYER_HEIGHT 144

/* Cartridge title from its header ("" when none), and the last error. */
const char *gb_player_title(void);
const char *gb_player_error(void);

/* Write the cartridge RAM to its .sav file when it changed since the last
 * write. Called on exit and by the player every few seconds. */
void gb_player_flush_save(void);
