#include "platform.h"
#include "desktop.h"

#include <stdio.h>

/* The console system keyboard is not wired on the desktop yet: the text
 * fields that need it stay closed and the menus keep working. */

bool desktop_keyboard(const char *hint, const char *initial, unsigned max_length, bool numbers,
                      bool predictive, char *out, size_t out_size)
{
    (void)hint;
    (void)initial;
    (void)max_length;
    (void)numbers;
    (void)predictive;
    (void)out;
    (void)out_size;
    return false;
}

bool plat_keyboard(const PlatKeyboard *keyboard, char *text, size_t size)
{
    if (!keyboard || !text || size < 2) return false;
    char typed[512] = "";
    if (!desktop_keyboard(keyboard->hint ? keyboard->hint : "", text,
                          keyboard->max_length ? keyboard->max_length : 255, keyboard->numbers,
                          keyboard->predictive, typed, sizeof(typed)))
        return false;
    snprintf(text, size, "%s", typed);
    return true;
}
