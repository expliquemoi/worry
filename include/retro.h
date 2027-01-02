#pragma once

/* Retro consoles module for Worry.
 *
 * Status: skeleton only. No console streams yet. The first planned data
 * source is the Homebrew Hub (hh.gbdev.io), for licensed homebrew titles.
 * Network fetch, download and save handling are stubs until verified on
 * real hardware. Playback and saves are deliberately out of scope here. */

#include <stdbool.h>
#include <stddef.h>

/* A retro console that Worry may list. None of these stream yet. */
typedef enum {
    RETRO_CONSOLE_NONE = 0,
    /* Nintendo */
    RETRO_CONSOLE_NES,
    RETRO_CONSOLE_SNES,
    RETRO_CONSOLE_GB,
    RETRO_CONSOLE_GBC,
    RETRO_CONSOLE_GBA,
    RETRO_CONSOLE_DS,
    RETRO_CONSOLE_N64,
    RETRO_CONSOLE_GAMECUBE,
    RETRO_CONSOLE_WIIU,
    /* Sony */
    RETRO_CONSOLE_PS1,
    RETRO_CONSOLE_PS2,
    RETRO_CONSOLE_PS3,
    RETRO_CONSOLE_PSP,
    /* Sega */
    RETRO_CONSOLE_SMS,
    RETRO_CONSOLE_GAMEGEAR,
    RETRO_CONSOLE_GENESIS,
    RETRO_CONSOLE_SATURN,
    RETRO_CONSOLE_DREAMCAST,
    /* Others */
    RETRO_CONSOLE_NEOGEO,
    RETRO_CONSOLE_PCENGINE,
    RETRO_CONSOLE_ATARI2600,
    RETRO_CONSOLE_COUNT
} RetroConsole;

/* One game offered by a data source. Fields are plain C strings owned by
 * the catalog; callers must not free them. */
typedef struct {
    const char *id;          /* source-specific id (e.g. Homebrew Hub slug) */
    const char *title;       /* display title */
    RetroConsole console;    /* which console it targets */
    const char *author;      /* author / publisher, may be NULL */
    const char *license;     /* license string, may be NULL */
    const char *download_url;/* direct file URL, may be NULL until fetched */
    bool verified;           /* license and rights checked by the source */
} RetroGame;

/* A console entry shown in the Retro menu. */
typedef struct {
    RetroConsole console;
    const char *name;        /* short display name */
    const char *status;      /* "coming soon", "planned", etc. */
    bool available;          /* true only when playback is actually wired */
} RetroConsoleInfo;

/* Lifecycle. */
void retro_init(void);
void retro_shutdown(void);

/* Selection state (used by the hub). */
void retro_select(bool on);
bool retro_selected(void);

/* Account hooks (stubs: retro consoles do not sign in yet). */
bool retro_load_login(void *client);
bool retro_begin_login(void *client);
void retro_sign_out(void);
bool retro_available(void);

/* Catalog for one console. Returns the number of games now stored, or -1
 * on error / not implemented. Network access is a stub until verified. */
int retro_fetch_catalog(RetroConsole console);

/* Read-only access to the last fetched catalog. */
int retro_game_count(void);
const RetroGame *retro_game_at(int index);

/* Console metadata for the menu. */
int retro_console_count(void);
const RetroConsoleInfo *retro_console_at(int index);

/* Every listed console's name, comma-separated, for the menus. The string
 * lives in the module and must not be freed. */
const char *retro_console_list(void);

/* Download a game's file to the SD card. Stub until verified. */
bool retro_download(const RetroGame *game);

/* Save handling: local only for now, no cloud sync. */
bool retro_save_exists(const RetroGame *game);
bool retro_load_save(const RetroGame *game);
bool retro_store_save(const RetroGame *game);

/* Human-readable status line for the UI. */
const char *retro_status_line(void);
