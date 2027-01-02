#include "ui.h"
#include "ui_internal.h"
#include "ui_vita.h"
#include "android_app.h"
#include "diagnostic.h"
#include "i18n.h"
#include "platform.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui_android.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

/* Software renderer for the Android UI: everything ui_common.c and the
 * screens draw through ui.h / ui_vita.h ends up in one 960x544 framebuffer of
 * UI_RGBA words (the layout of Android's RGBA_8888), which render.c copies
 * into the SurfaceView. Text uses an embedded TrueType font; the images are
 * drawn by ui_art.c. */

#define FONT_ASCENT 0.80f

u32 g_fb[MAX_FB_PIXELS] __attribute__((aligned(16)));

/* When false, the UI framebuffer is not copied to the Surface, so the
 * MediaCodec-decoded video (which renders to the same Surface) stays
 * visible. Set by render.c while streaming without an open menu. */
bool g_ui_present = true;

/* ---- Regions ------------------------------------------------------------- */

float g_ox, g_oy, g_scale = 1.0f;
float g_dx, g_dy;
bool g_on_bottom, g_backdrop_drawn;
int g_clip_x0, g_clip_y0, g_clip_x1 = FB_WIDTH, g_clip_y1 = FB_HEIGHT;

static int clamp_int(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void set_clip(int x0, int y0, int x1, int y1)
{
    g_clip_x0 = clamp_int(x0, 0, FB_WIDTH);
    g_clip_y0 = clamp_int(y0, 0, FB_HEIGHT);
    g_clip_x1 = clamp_int(x1, 0, FB_WIDTH);
    g_clip_y1 = clamp_int(y1, 0, FB_HEIGHT);
}

void ui_region(float ox, float oy, float scale, float w, float h, bool lower)
{
    g_ox = ox;
    g_oy = oy;
    g_scale = scale;
    g_dx = g_dy = 0.0f;
    g_on_bottom = lower;
    g_backdrop_drawn = false;
    set_clip((int)floorf(ox), (int)floorf(oy), (int)ceilf(ox + w * scale), (int)ceilf(oy + h * scale));
}

void ui_screen(void)
{
    g_ox = g_oy = g_dx = g_dy = 0.0f;
    g_scale = 1.0f;
    g_on_bottom = false;
    set_clip(0, 0, FB_WIDTH, FB_HEIGHT);
}

void ui_offset(float dx, float dy)
{
    g_dx = dx;
    g_dy = dy;
}

/* ---- Pixels -------------------------------------------------------------- */

void blend_px(int x, int y, u32 color, unsigned coverage)
{
    if (x < g_clip_x0 || x >= g_clip_x1 || y < g_clip_y0 || y >= g_clip_y1) return;
    const unsigned a = (unsigned)((((u64)coverage) * (color >> 24)) / 255u);
    if (!a) return;
    u32 *d = &g_fb[(size_t)y * FB_WIDTH + x];
    if (a >= 255) {
        *d = color | 0xFF000000u;
        return;
    }
    const u32 dst = *d;
    const unsigned inv = 255 - a;
    const unsigned r = ((color & 0xFF) * a + (dst & 0xFF) * inv + 127) / 255;
    const unsigned g = (((color >> 8) & 0xFF) * a + ((dst >> 8) & 0xFF) * inv + 127) / 255;
    const unsigned b = (((color >> 16) & 0xFF) * a + ((dst >> 16) & 0xFF) * inv + 127) / 255;
    *d = r | (g << 8) | (b << 16) | 0xFF000000u;
}

/* ---- Shapes -------------------------------------------------------------- */

void ui_rect(float x, float y, float w, float h, u32 color)
{
    if (w <= 0.0f || h <= 0.0f) return;
    const int x0 = (int)floorf(TX(x) + 0.5f), x1 = (int)floorf(TX(x + w) + 0.5f);
    const int y0 = (int)floorf(TY(y) + 0.5f), y1 = (int)floorf(TY(y + h) + 0.5f);
    if (x1 <= x0 || y1 <= y0) return;
    const bool opaque = (color >> 24) == 0xFF;
    for (int py = y0; py < y1; ++py) {
        for (int px = x0; px < x1; ++px) {
            if (opaque) {
                if (px >= g_clip_x0 && px < g_clip_x1 && py >= g_clip_y0 && py < g_clip_y1)
                    g_fb[(size_t)py * FB_WIDTH + px] = color;
            } else {
                blend_px(px, py, color, 255);
            }
        }
    }
}

void ui_gradient_corners(float x, float y, float w, float h, u32 top_left, u32 top_right,
                         u32 bottom_left, u32 bottom_right)
{
    if (w <= 0.0f || h <= 0.0f) return;
    const int x0 = (int)floorf(TX(x) + 0.5f), x1 = (int)floorf(TX(x + w) + 0.5f);
    const int y0 = (int)floorf(TY(y) + 0.5f), y1 = (int)floorf(TY(y + h) + 0.5f);
    if (x1 <= x0 || y1 <= y0) return;
    for (int py = y0; py < y1; ++py) {
        const float v = ((float)(py - y0) + 0.5f) / (float)(y1 - y0);
        for (int px = x0; px < x1; ++px) {
            const float u = ((float)(px - x0) + 0.5f) / (float)(x1 - x0);
            u32 out = 0;
            for (int shift = 0; shift < 32; shift += 8) {
                const float top = (float)chan(top_left, shift) * (1.0f - u) + (float)chan(top_right, shift) * u;
                const float bottom =
                    (float)chan(bottom_left, shift) * (1.0f - u) + (float)chan(bottom_right, shift) * u;
                const float value = top * (1.0f - v) + bottom * v;
                out |= (u32)(value + 0.5f) << shift;
            }
            blend_px(px, py, out, 255);
        }
    }
}

void ui_gradient(float x, float y, float w, float h, u32 top, u32 bottom)
{
    ui_gradient_corners(x, y, w, h, top, top, bottom, bottom);
}

void ui_circle(float cx, float cy, float r, u32 color)
{
    if (r <= 0.0f) return;
    const float pcx = TX(cx), pcy = TY(cy), pr = TS(r);
    const int x0 = (int)floorf(pcx - pr - 1.0f), x1 = (int)ceilf(pcx + pr + 1.0f);
    const int y0 = (int)floorf(pcy - pr - 1.0f), y1 = (int)ceilf(pcy + pr + 1.0f);
    for (int py = y0; py < y1; ++py) {
        for (int px = x0; px < x1; ++px) {
            const float dx = (float)px + 0.5f - pcx, dy = (float)py + 0.5f - pcy;
            const float coverage = pr - sqrtf(dx * dx + dy * dy) + 0.5f;
            if (coverage > 0.0f) blend_px(px, py, color, cov8(coverage));
        }
    }
}

void ui_line(float x0, float y0, float x1, float y1, float thickness, u32 color)
{
    const float ax = TX(x0), ay = TY(y0), bx = TX(x1), by = TY(y1);
    const float half = TS(thickness) * 0.5f;
    if (half <= 0.0f) return;
    const float dx = bx - ax, dy = by - ay;
    const float length2 = dx * dx + dy * dy;
    const int min_x = (int)floorf((ax < bx ? ax : bx) - half - 1.0f);
    const int max_x = (int)ceilf((ax > bx ? ax : bx) + half + 1.0f);
    const int min_y = (int)floorf((ay < by ? ay : by) - half - 1.0f);
    const int max_y = (int)ceilf((ay > by ? ay : by) + half + 1.0f);
    for (int py = min_y; py < max_y; ++py) {
        for (int px = min_x; px < max_x; ++px) {
            const float fx = (float)px + 0.5f - ax, fy = (float)py + 0.5f - ay;
            float t = length2 > 0.0f ? (fx * dx + fy * dy) / length2 : 0.0f;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            const float nx = fx - dx * t, ny = fy - dy * t;
            const float coverage = half - sqrtf(nx * nx + ny * ny) + 0.5f;
            if (coverage > 0.0f) blend_px(px, py, color, cov8(coverage));
        }
    }
}

void ui_triangle(float x0, float y0, float x1, float y1, float x2, float y2, u32 color)
{
    const float ax = TX(x0), ay = TY(y0), bx = TX(x1), by = TY(y1), cx = TX(x2), cy = TY(y2);
    const float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    if (fabsf(area) < 0.01f) return;
    const float sign = area > 0.0f ? 1.0f : -1.0f;
    const float l0 = hypotf(bx - ax, by - ay), l1 = hypotf(cx - bx, cy - by), l2 = hypotf(ax - cx, ay - cy);
    if (l0 <= 0.0f || l1 <= 0.0f || l2 <= 0.0f) return;
    const float min_xf = fminf(ax, fminf(bx, cx)), max_xf = fmaxf(ax, fmaxf(bx, cx));
    const float min_yf = fminf(ay, fminf(by, cy)), max_yf = fmaxf(ay, fmaxf(by, cy));
    const int min_x = (int)floorf(min_xf) - 1, max_x = (int)ceilf(max_xf) + 1;
    const int min_y = (int)floorf(min_yf) - 1, max_y = (int)ceilf(max_yf) + 1;
    for (int py = min_y; py < max_y; ++py) {
        for (int px = min_x; px < max_x; ++px) {
            const float fx = (float)px + 0.5f, fy = (float)py + 0.5f;
            const float d0 = sign * ((bx - ax) * (fy - ay) - (by - ay) * (fx - ax)) / l0;
            const float d1 = sign * ((cx - bx) * (fy - by) - (cy - by) * (fx - bx)) / l1;
            const float d2 = sign * ((ax - cx) * (fy - cy) - (ay - cy) * (fx - cx)) / l2;
            const float inside = fminf(d0, fminf(d1, d2)) + 0.5f;
            if (inside > 0.0f) blend_px(px, py, color, cov8(inside));
        }
    }
}

/* ---- Text ---------------------------------------------------------------- */

/* The embedded TrueType font. Sizes are glyph heights in view units, like
 * the consoles' system fonts; the line height becomes that size. */
extern const unsigned char _binary_font_ttf_start[];
extern const unsigned char _binary_font_ttf_end[];

static stbtt_fontinfo g_font;
static bool g_font_ready;

typedef struct Glyph {
    u64 key;
    int w, h, xoff, yoff;
    unsigned char *bitmap;
    struct Glyph *next;
} Glyph;

#define GLYPH_BUCKETS 1024
static Glyph *g_glyphs[GLYPH_BUCKETS];

static size_t glyph_hash(u64 key)
{
    return (size_t)(((key * 1099511628211ull) >> 54) & (GLYPH_BUCKETS - 1));
}

static const Glyph *glyph_get(int codepoint, float scale)
{
    const u64 key = ((u64)(u32)codepoint << 32) | (u64)(unsigned)(scale * 100000.0f + 0.5f);
    const size_t bucket = glyph_hash(key);
    for (const Glyph *g = g_glyphs[bucket]; g; g = g->next)
        if (g->key == key) return g;
    Glyph *g = calloc(1, sizeof(*g));
    if (!g) return NULL;
    g->key = key;
    if (stbtt_FindGlyphIndex(&g_font, codepoint) != 0) {
        int xoff = 0, yoff = 0;
        g->bitmap = stbtt_GetCodepointBitmap(&g_font, 0.0f, scale, codepoint, &g->w, &g->h, &xoff, &yoff);
        g->xoff = xoff;
        g->yoff = yoff;
    }
    g->next = g_glyphs[bucket];
    g_glyphs[bucket] = g;
    return g;
}

static int decode_utf8(const char **text, int *codepoint)
{
    const unsigned char *p = (const unsigned char *)*text;
    unsigned c = *p++;
    if (!c) return 0;
    if (c >= 0xF0 && p[0] && p[1] && p[2]) {
        c = ((c & 0x07) << 18) | ((p[0] & 0x3F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        p += 3;
    } else if (c >= 0xE0 && p[0] && p[1]) {
        c = ((c & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F);
        p += 2;
    } else if (c >= 0xC0 && p[0]) {
        c = ((c & 0x1F) << 6) | (p[0] & 0x3F);
        p += 1;
    }
    *text = (const char *)p;
    *codepoint = (int)c;
    return 1;
}

bool ui_has_japanese(void) { return false; }

float ui_text_width(const char *text, float size)
{
    if (!text || !g_font_ready) return 0.0f;
    text = i18n_text(text);
    const float scale = stbtt_ScaleForPixelHeight(&g_font, TS(size));
    float width = 0.0f, max_width = 0.0f;
    for (const char *p = text; *p;) {
        if (*p == '\n') {
            ++p;
            if (width > max_width) max_width = width;
            width = 0.0f;
            continue;
        }
        int codepoint = 0;
        if (decode_utf8(&p, &codepoint) <= 0) break;
        int advance = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&g_font, codepoint, &advance, &lsb);
        width += (float)advance * scale;
    }
    if (width > max_width) max_width = width;
    return max_width / g_scale;
}

float ui_text(float x, float y, float size, u32 color, UiAlign align, const char *text)
{
    if (!text || !text[0] || !g_font_ready) return 0.0f;
    text = i18n_text(text);
    const float width = ui_text_width(text, size);
    if (align == UI_ALIGN_CENTER) x -= width / 2.0f;
    else if (align == UI_ALIGN_RIGHT) x -= width;
    const float pixel_size = TS(size);
    const float scale = stbtt_ScaleForPixelHeight(&g_font, pixel_size);
    float pen = TX(x);
    const float baseline = floorf(TY(y) + pixel_size * FONT_ASCENT + 0.5f);
    for (const char *p = text; *p;) {
        int codepoint = 0;
        if (decode_utf8(&p, &codepoint) <= 0) break;
        if (codepoint == '\n') continue;
        const Glyph *g = glyph_get(codepoint, scale);
        if (g && g->bitmap && g->w > 0 && g->h > 0) {
            const int gx = (int)floorf(pen) + g->xoff;
            const int gy = (int)baseline + g->yoff;
            for (int row = 0; row < g->h; ++row) {
                const unsigned char *line = g->bitmap + (size_t)row * g->w;
                for (int col = 0; col < g->w; ++col)
                    if (line[col]) blend_px(gx + col, gy + row, color, line[col]);
            }
        }
        int advance = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&g_font, codepoint, &advance, &lsb);
        pen += (float)advance * scale;
    }
    return width;
}

/* ---- Frames -------------------------------------------------------------- */

static u64 g_frame_started;

void ui_frame_begin(void)
{
    g_frame_started = plat_ticks();
    /* Transparent background so the decoded video (on the surface below)
     * shows through; menus draw their own opaque backgrounds. */
    for (size_t i = 0; i < (size_t)MAX_FB_PIXELS; ++i) g_fb[i] = 0x00000000u;
    ui_screen();
    ui_frame_tick();
}

void ui_frame_finish(void) {}

void ui_frame_end(void)
{
    android_present_framebuffer(g_fb, FB_WIDTH, FB_HEIGHT);
    /* The consoles wait for their display's vblank; here each frame is paced
     * to 60 a second from its start, so drawing time is not added on top
     * (the old sleep after present made every frame longer than 16.7 ms). */
    const u64 elapsed = plat_ticks() - g_frame_started;
    if (elapsed < 16667) plat_sleep_ns((s64)(16667 - elapsed));
}

bool ui_init(void)
{
    const int font_size = (int)(_binary_font_ttf_end - _binary_font_ttf_start);
    if (font_size > 0 &&
        stbtt_InitFont(&g_font, _binary_font_ttf_start, stbtt_GetFontOffsetForIndex(_binary_font_ttf_start, 0)))
        g_font_ready = true;
    else
        diagnostic_log("UI", "embedded font failed to load");
    ui_art_load();
    ui_common_init();
    return g_font_ready;
}

void ui_exit(void)
{
    ui_art_free();
    for (size_t b = 0; b < GLYPH_BUCKETS; ++b) {
        for (Glyph *g = g_glyphs[b]; g;) {
            Glyph *next = g->next;
            if (g->bitmap) stbtt_FreeBitmap(g->bitmap, NULL);
            free(g);
            g = next;
        }
        g_glyphs[b] = NULL;
    }
    g_font_ready = false;
}
