#include "retro_ui.h"

/* Fallback Retro UI hooks for builds that do not use the 3DS screens
 * (Android, PS Vita). The real versions live in source/3ds/screens.c; the
 * weak attribute lets the 3DS linker pick those strong definitions there. */

__attribute__((weak)) int screens_touched_retro(void)
{
    return -1;
}

__attribute__((weak)) void screens_retro_picture_update(void)
{
}

__attribute__((weak)) void screens_retro_picture_free(void)
{
}
