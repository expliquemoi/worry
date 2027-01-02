#include "platform.h"
#include "android_app.h"

#include <stdio.h>
#include <string.h>

/* The system keyboard: Java's text dialog over the app (MainActivity's
 * keyboardDialog), the Android counterpart of the Vita's IME dialog. */

static bool blank(const char *text)
{
    for (; *text; ++text)
        if (*text != ' ') return false;
    return true;
}

bool plat_keyboard(const PlatKeyboard *keyboard, char *text, size_t size)
{
    if (!keyboard || !text || size < 2) return false;
    unsigned max = keyboard->max_length ? keyboard->max_length : 256;
    if (max > 255) max = 255;
    if (max > size - 1) max = (unsigned)(size - 1);
    char typed[512] = "";
    if (!android_call_show_keyboard(keyboard->hint ? keyboard->hint : "", text, max, keyboard->numbers,
                                    keyboard->predictive, typed, sizeof(typed)))
        return false;
    if (blank(typed)) return false;
    snprintf(text, size, "%s", typed);
    return true;
}
