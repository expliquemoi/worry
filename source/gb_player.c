#include "gb_player.h"

#include "../vendor/peanut-gb/peanut_gb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GB_MAX_ROM (8u * 1024u * 1024u)
#define GB_MIN_ROM 0x8000u

/* The four shades of the original Game Boy's screen, lightest first. The
 * same green palette is used for all three hardware palettes (background,
 * OBJ0, OBJ1): Game Boy Color games render in these four shades for now. */
static const uint32_t GB_SHADES[4] = {
    0x9BBC0F00u | 0xFFu, /* r 0x9B, g 0xBC, b 0x0F */
    0x8BAC0F00u | 0xFFu,
    0x30623000u | 0xFFu,
    0x0F380F00u | 0xFFu,
};

static struct gb_s g_gb;
static bool g_loaded;
static uint8_t *g_rom;
static uint32_t g_rom_mask;
static uint8_t *g_ram;
static size_t g_ram_size;
static bool g_ram_dirty;
static char g_save_path[512];
static char g_title[32];
static char g_error[96];
static uint32_t g_fb[GB_PLAYER_WIDTH * GB_PLAYER_HEIGHT];

static uint8_t cb_rom_read(struct gb_s *gb, const uint_fast32_t addr)
{
    (void)gb;
    return g_rom ? g_rom[addr & g_rom_mask] : 0xFF;
}

static uint8_t cb_cart_ram_read(struct gb_s *gb, const uint_fast32_t addr)
{
    (void)gb;
    return (g_ram && g_ram_size) ? g_ram[addr % g_ram_size] : 0xFF;
}

static void cb_cart_ram_write(struct gb_s *gb, const uint_fast32_t addr, const uint8_t val)
{
    (void)gb;
    if (!g_ram || !g_ram_size) return;
    g_ram[addr % g_ram_size] = val;
    g_ram_dirty = true;
}

static void cb_error(struct gb_s *gb, const enum gb_error_e err, const uint16_t addr)
{
    (void)gb;
    if (!g_error[0])
        snprintf(g_error, sizeof(g_error), "Game Boy error %d at %04X", (int)err, (unsigned)addr);
}

static void cb_lcd_draw_line(struct gb_s *gb, const uint8_t *pixels, const uint_fast8_t line)
{
    (void)gb;
    if (line >= GB_PLAYER_HEIGHT) return;
    uint32_t *row = g_fb + (size_t)line * GB_PLAYER_WIDTH;
    for (int x = 0; x < GB_PLAYER_WIDTH; ++x) row[x] = GB_SHADES[pixels[x] & 0x03];
}

/* The picture buffer starts blank (the lightest shade) so the first frame
 * never shows stale memory. */
static void clear_framebuffer(void)
{
    for (size_t i = 0; i < sizeof(g_fb) / sizeof(g_fb[0]); ++i) g_fb[i] = GB_SHADES[0];
}

bool gb_player_load(const char *rom_path, const char *save_path)
{
    gb_player_close();
    g_error[0] = '\0';
    g_title[0] = '\0';
    clear_framebuffer();
    if (!rom_path || !rom_path[0]) {
        snprintf(g_error, sizeof(g_error), "No ROM file");
        return false;
    }
    FILE *f = fopen(rom_path, "rb");
    if (!f) {
        snprintf(g_error, sizeof(g_error), "Can't open the ROM file");
        return false;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        snprintf(g_error, sizeof(g_error), "Can't read the ROM file");
        return false;
    }
    const long size = ftell(f);
    if (size < 0x150 || (unsigned long)size > GB_MAX_ROM) {
        fclose(f);
        snprintf(g_error, sizeof(g_error), "Not a Game Boy ROM");
        return false;
    }
    uint32_t cap = GB_MIN_ROM;
    while (cap < (uint32_t)size) cap <<= 1;
    g_rom = calloc(1, cap);
    if (!g_rom) {
        fclose(f);
        snprintf(g_error, sizeof(g_error), "Not enough memory for the ROM");
        return false;
    }
    rewind(f);
    const size_t got = fread(g_rom, 1, (size_t)size, f);
    fclose(f);
    if (got != (size_t)size) {
        free(g_rom);
        g_rom = NULL;
        snprintf(g_error, sizeof(g_error), "Can't read the ROM file");
        return false;
    }
    g_rom_mask = cap - 1;

    const enum gb_init_error_e rc = gb_init(&g_gb, cb_rom_read, cb_cart_ram_read, cb_cart_ram_write,
                                            cb_error, NULL);
    if (rc != GB_INIT_NO_ERROR) {
        free(g_rom);
        g_rom = NULL;
        snprintf(g_error, sizeof(g_error), rc == GB_INIT_CARTRIDGE_UNSUPPORTED ? "Unsupported cartridge"
                                                                              : "Invalid cartridge header");
        return false;
    }

    size_t ram = 0;
    if (gb_get_save_size_s(&g_gb, &ram) == 0 && ram > 0 && ram <= 0x20000) {
        g_ram = calloc(1, ram);
        if (g_ram) {
            g_ram_size = ram;
            if (save_path && save_path[0]) {
                FILE *sf = fopen(save_path, "rb");
                if (sf) {
                    if (fread(g_ram, 1, ram, sf) != ram) memset(g_ram, 0, ram);
                    fclose(sf);
                }
            }
        }
    }
    g_save_path[0] = '\0';
    if (save_path) snprintf(g_save_path, sizeof(g_save_path), "%s", save_path);

    gb_init_lcd(&g_gb, cb_lcd_draw_line);
    g_gb.direct.joypad = 0xFF;
    g_loaded = true;

    char name[32] = "";
    const char *header = gb_get_rom_name(&g_gb, name);
    snprintf(g_title, sizeof(g_title), "%s", header && header[0] ? header : "");
    return true;
}

void gb_player_flush_save(void)
{
    if (!g_loaded || !g_ram || !g_ram_size || !g_save_path[0] || !g_ram_dirty) return;
    FILE *f = fopen(g_save_path, "wb");
    if (!f) return;
    const bool ok = fwrite(g_ram, 1, g_ram_size, f) == g_ram_size;
    if (fclose(f) == 0 && ok) g_ram_dirty = false;
}

void gb_player_close(void)
{
    if (g_loaded) gb_player_flush_save();
    g_loaded = false;
    free(g_ram);
    g_ram = NULL;
    g_ram_size = 0;
    g_ram_dirty = false;
    free(g_rom);
    g_rom = NULL;
    g_rom_mask = 0;
    g_save_path[0] = '\0';
}

bool gb_player_active(void) { return g_loaded; }

void gb_player_run_frame(void)
{
    if (!g_loaded) return;
    gb_run_frame(&g_gb);
}

void gb_player_set_buttons(uint8_t buttons)
{
    if (g_loaded) g_gb.direct.joypad = buttons;
}

const uint32_t *gb_player_framebuffer(void) { return g_fb; }
const char *gb_player_title(void) { return g_title; }
const char *gb_player_error(void) { return g_error; }
