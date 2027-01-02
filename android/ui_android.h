#pragma once

/* Internals shared by source/android/ui.c (framebuffer, shapes, text) and
 * source/android/ui_art.c (art loading, images, textures, pictures). */

#include <stdbool.h>
#include <stdint.h>

#include "ui.h"
#include "ui_internal.h"
#include "ui_vita.h"

#define FB_WIDTH 960
#define FB_HEIGHT 544
#define MAX_FB_PIXELS (FB_WIDTH * FB_HEIGHT)

extern u32 g_fb[MAX_FB_PIXELS];
extern bool g_ui_present;
extern float g_ox, g_oy, g_scale, g_dx, g_dy;
extern bool g_on_bottom, g_backdrop_drawn;
extern int g_clip_x0, g_clip_y0, g_clip_x1, g_clip_y1;

#define TX(x) (g_ox + ((x) + g_dx) * g_scale)
#define TY(y) (g_oy + ((y) + g_dy) * g_scale)
#define TS(v) ((v) * g_scale)

static inline unsigned chan(u32 c, int shift) { return (c >> shift) & 0xFF; }

/* Blends color (UI_RGBA, alpha in its top byte) at coverage 0..255. */
void blend_px(int x, int y, u32 color, unsigned coverage);
static inline unsigned cov8(float v) { return v <= 0.0f ? 0 : v >= 1.0f ? 255 : (unsigned)(v * 255.0f + 0.5f); }

u32 android_white(float alpha);

/* Loads/frees the embedded PNG art and wallpapers (ui_art.c). */
bool ui_art_load(void);
void ui_art_free(void);
