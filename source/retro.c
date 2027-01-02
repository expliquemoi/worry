#include "retro.h"
#include "gb_player.h"
#include "retro_ui.h"

#include <stdio.h>
#include <string.h>

/* Auto-init/shutdown so the Retro service is wired at startup without
 * editing main.c (which is large and lives in the upstream tree). */
__attribute__((constructor)) static void retro_auto_init(void) { retro_init(); }
__attribute__((destructor)) static void retro_auto_shutdown(void) { retro_shutdown(); }

/* ---- Console table ------------------------------------------------------- */

/* Grouped by maker, the order the Retro menu lists them in. Every entry is
 * "coming soon": none of these consoles streams yet, so available stays
 * false until a real playback path exists. */
static const RetroConsoleInfo CONSOLES[] = {
    /* Nintendo */
    { RETRO_CONSOLE_NES,       "NES",           "coming soon", false },
    { RETRO_CONSOLE_SNES,      "SNES",          "coming soon", false },
    { RETRO_CONSOLE_GB,        "GB",            "coming soon", false },
    { RETRO_CONSOLE_GBC,       "GBC",           "coming soon", false },
    { RETRO_CONSOLE_GBA,       "GBA",           "coming soon", false },
    { RETRO_CONSOLE_DS,        "DS",            "coming soon", false },
    { RETRO_CONSOLE_N64,       "N64",           "coming soon", false },
    { RETRO_CONSOLE_GAMECUBE,  "GameCube",      "coming soon", false },
    { RETRO_CONSOLE_WIIU,      "Wii U",         "coming soon", false },
    /* Sony */
    { RETRO_CONSOLE_PS1,       "PS1",           "coming soon", false },
    { RETRO_CONSOLE_PS2,       "PS2",           "coming soon", false },
    { RETRO_CONSOLE_PS3,       "PS3",           "coming soon", false },
    { RETRO_CONSOLE_PSP,       "PSP",           "coming soon", false },
    /* Sega */
    { RETRO_CONSOLE_SMS,       "Master System", "coming soon", false },
    { RETRO_CONSOLE_GAMEGEAR,  "Game Gear",     "coming soon", false },
    { RETRO_CONSOLE_GENESIS,   "Genesis",       "coming soon", false },
    { RETRO_CONSOLE_SATURN,    "Saturn",        "coming soon", false },
    { RETRO_CONSOLE_DREAMCAST, "Dreamcast",     "coming soon", false },
    /* Others */
    { RETRO_CONSOLE_NEOGEO,    "Neo Geo",       "coming soon", false },
    { RETRO_CONSOLE_PCENGINE,  "PC Engine",     "coming soon", false },
    { RETRO_CONSOLE_ATARI2600, "Atari 2600",    "coming soon", false },
};

/* ---- Catalog state ------------------------------------------------------- */

#define RETRO_CATALOG_MAX 256

static RetroGame g_catalog[RETRO_CATALOG_MAX];
static int g_catalog_count = 0;
static bool g_selected = false;

/* ---- Lifecycle ----------------------------------------------------------- */

void retro_init(void)
{
    g_catalog_count = 0;
    memset(g_catalog, 0, sizeof(g_catalog));
}

void retro_shutdown(void)
{
    gb_player_close();
    g_catalog_count = 0;
}

/* The two consoles the Retro menu plays today, with Homebrew Hub. */
const char *retro_play_console_name(int console)
{
    return console == 1 ? "Game Boy Color" : "Game Boy";
}

const char *retro_play_console_platform(int console)
{
    return console == 1 ? "GBC" : "GB";
}

const char *retro_play_console_tagline(int console)
{
    return console == 1 ? "Game Boy Color homebrew, shown in the same four-shade green screen. Sound is off for now."
                        : "The original brick. Free homebrew Game Boy games, downloaded once from Homebrew Hub.";
}

void retro_select(bool on) { g_selected = on; }
bool retro_selected(void) { return g_selected; }

bool retro_load_login(void *client) { (void)client; return false; }
bool retro_begin_login(void *client) { (void)client; return false; }
void retro_sign_out(void) { }
bool retro_available(void) { return false; }

/* ---- Console metadata ---------------------------------------------------- */

int retro_console_count(void)
{
    return (int)(sizeof(CONSOLES) / sizeof(CONSOLES[0]));
}

const RetroConsoleInfo *retro_console_at(int index)
{
    if (index < 0 || index >= retro_console_count()) return NULL;
    return &CONSOLES[index];
}

const char *retro_console_list(void)
{
    static char list[256];
    list[0] = '\0';
    for (int i = 0; i < retro_console_count(); ++i) {
        const RetroConsoleInfo *info = retro_console_at(i);
        if (!info || !info->name) continue;
        const size_t used = strlen(list);
        if (used >= sizeof(list) - 1) break;
        snprintf(list + used, sizeof(list) - used, "%s%s", used ? ", " : "", info->name);
    }
    return list;
}

/* ---- Catalog (network is a stub) ---------------------------------------- */

int retro_fetch_catalog(RetroConsole console)
{
    (void)console;
    /* Homebrew Hub fetch is not implemented yet. Returning -1 keeps the UI
     * honest: no games are shown until a real fetch exists. */
    return -1;
}

int retro_game_count(void)
{
    return g_catalog_count;
}

const RetroGame *retro_game_at(int index)
{
    if (index < 0 || index >= g_catalog_count) return NULL;
    return &g_catalog[index];
}

/* ---- Download / saves (stubs) ------------------------------------------- */

bool retro_download(const RetroGame *game)
{
    (void)game;
    return false;
}

bool retro_save_exists(const RetroGame *game)
{
    (void)game;
    return false;
}

bool retro_load_save(const RetroGame *game)
{
    (void)game;
    return false;
}

bool retro_store_save(const RetroGame *game)
{
    (void)game;
    return false;
}

const char *retro_status_line(void)
{
    return "Retro: not available yet";
}
