#include "retro.h"

#include <stdio.h>
#include <string.h>

/* Auto-init/shutdown so the Retro service is wired at startup without
 * editing main.c (which is large and lives in the upstream tree). */
__attribute__((constructor)) static void retro_auto_init(void) { retro_init(); }
__attribute__((destructor)) static void retro_auto_shutdown(void) { retro_shutdown(); }

/* ---- Console table ------------------------------------------------------- */

static const RetroConsoleInfo CONSOLES[] = {
    { RETRO_CONSOLE_NES,       "NES",        "coming soon", false },
    { RETRO_CONSOLE_SNES,      "SNES",       "coming soon", false },
    { RETRO_CONSOLE_GB,        "Game Boy",   "coming soon", false },
    { RETRO_CONSOLE_GBC,       "Game Boy Color", "coming soon", false },
    { RETRO_CONSOLE_GBA,       "Game Boy Advance", "coming soon", false },
    { RETRO_CONSOLE_GENESIS,   "Genesis / Mega Drive", "coming soon", false },
    { RETRO_CONSOLE_N64,       "Nintendo 64", "coming soon", false },
    { RETRO_CONSOLE_PS1,       "PlayStation 1", "coming soon", false },
    { RETRO_CONSOLE_PS2,       "PlayStation 2", "coming soon", false },
    { RETRO_CONSOLE_PS3,       "PlayStation 3", "coming soon", false },
    { RETRO_CONSOLE_WIIU,      "Wii U",     "coming soon", false },
    { RETRO_CONSOLE_GAMECUBE,  "GameCube",   "coming soon", false },
    { RETRO_CONSOLE_DREAMCAST, "Dreamcast",  "coming soon", false },
    { RETRO_CONSOLE_SATURN,    "Saturn",     "coming soon", false },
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
    g_catalog_count = 0;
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
