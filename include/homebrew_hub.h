#pragma once

/* Homebrew Hub (https://hh.gbdev.io, API https://hh3.gbdev.io/api) client
 * for Worry's Retro service: one page of free homebrew Game Boy and Game
 * Boy Color games, and their ROM download to the SD card. */

#include <stdbool.h>
#include <stddef.h>

#define HB_PAGE_MAX 10

typedef struct {
    char slug[48];
    char title[80];
    char author[48];
    char file[96];      /* default ROM filename (may hold a folder, "files/...") */
    char basepath[24];  /* "database-gb": the folder that holds the entry's files */
} HbGame;

/* Fetch one page (1-based) of entries for a platform ("GB" or "GBC").
 * query, when not empty, keeps only titles that contain it (Homebrew Hub's
 * "title" filter). Returns the number of entries kept, or -1 on failure
 * (see hb_error()). */
int hb_fetch(const char *platform, const char *query, int page);
int hb_count(void);
const HbGame *hb_at(int index);
int hb_page(void);
int hb_pages(void);
int hb_total(void);

/* Where the entry's ROM lives on the SD card, and whether it is there. */
bool hb_rom_path(int index, char *out, size_t size);
bool hb_rom_exists(int index, char *out, size_t size);

/* Download the entry's ROM to the SD card. On success the path is copied to
 * out_path (when given) and hb_last_path() holds it too. */
bool hb_download(int index, char *out_path, size_t out_size);
const char *hb_last_path(void);

/* Why the last call failed ("" when it worked). */
const char *hb_error(void);
