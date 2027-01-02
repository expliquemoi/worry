#include "ui_android.h"
#include "android_app.h"
#include "diagnostic.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* stb_image's implementation is compiled once, in game_art.c. */
#include "stb_image.h"

/* Art side of the Android software renderer: the same PNGs the other consoles
 * embed are decoded into textures and drawn into the UI framebuffer. */

/* ---- Art ----------------------------------------------------------------- */

#define PNG(name) \
    extern const unsigned char _binary_##name##_png_start[]; \
    extern const unsigned char _binary_##name##_png_end[];
PNG(hero) PNG(mist) PNG(enso) PNG(seal) PNG(seal40) PNG(seal16) PNG(lantern) PNG(discord)
PNG(sec_controls) PNG(sec_picture) PNG(sec_sound) PNG(sec_network) PNG(sec_system) PNG(sec_account)
PNG(no_cover) PNG(grid) PNG(look_ring) PNG(look_dot) PNG(svc_gfn) PNG(svc_xbox) PNG(svc_steam)
PNG(icon_gfn) PNG(icon_xbox) PNG(icon_steam) PNG(cover_bigpicture) PNG(cover_desktop) PNG(hub_backdrop)
PNG(bg_seiji) PNG(bg_sakura) PNG(bg_kin) PNG(bg_ai) PNG(bg_fuji)
PNG(bg_beni) PNG(bg_matcha) PNG(bg_kaki) PNG(bg_sumi) PNG(bg_shiro) PNG(bg_yuki)
PNG(glass_seiji) PNG(glass_sakura) PNG(glass_kin) PNG(glass_ai) PNG(glass_fuji)
PNG(glass_beni) PNG(glass_matcha) PNG(glass_kaki) PNG(glass_sumi) PNG(glass_shiro) PNG(glass_yuki)

typedef struct {
    unsigned width, height, stride;
    u32 *pixels;
} Tex;

static const unsigned char *const ART[UI_IMAGE_COUNT] = {
    _binary_hero_png_start, _binary_mist_png_start, _binary_enso_png_start, _binary_seal_png_start,
    _binary_seal40_png_start, _binary_seal16_png_start, _binary_lantern_png_start, _binary_discord_png_start,
    _binary_sec_controls_png_start, _binary_sec_picture_png_start, _binary_sec_sound_png_start,
    _binary_sec_network_png_start, _binary_sec_system_png_start, _binary_sec_account_png_start,
    _binary_no_cover_png_start, _binary_grid_png_start, _binary_look_ring_png_start, _binary_look_dot_png_start,
    _binary_svc_gfn_png_start, _binary_svc_xbox_png_start, _binary_svc_steam_png_start,
    _binary_icon_gfn_png_start, _binary_icon_xbox_png_start, _binary_icon_steam_png_start,
    _binary_cover_bigpicture_png_start, _binary_cover_desktop_png_start, _binary_hub_backdrop_png_start,
};
static const unsigned char *const ART_END[UI_IMAGE_COUNT] = {
    _binary_hero_png_end, _binary_mist_png_end, _binary_enso_png_end, _binary_seal_png_end,
    _binary_seal40_png_end, _binary_seal16_png_end, _binary_lantern_png_end, _binary_discord_png_end,
    _binary_sec_controls_png_end, _binary_sec_picture_png_end, _binary_sec_sound_png_end,
    _binary_sec_network_png_end, _binary_sec_system_png_end, _binary_sec_account_png_end,
    _binary_no_cover_png_end, _binary_grid_png_end, _binary_look_ring_png_end, _binary_look_dot_png_end,
    _binary_svc_gfn_png_end, _binary_svc_xbox_png_end, _binary_svc_steam_png_end,
    _binary_icon_gfn_png_end, _binary_icon_xbox_png_end, _binary_icon_steam_png_end,
    _binary_cover_bigpicture_png_end, _binary_cover_desktop_png_end, _binary_hub_backdrop_png_end,
};

static const unsigned char *const WALLPAPERS[UI_THEME_COUNT][2] = {
    { _binary_bg_seiji_png_start, _binary_glass_seiji_png_start },
    { _binary_bg_sakura_png_start, _binary_glass_sakura_png_start },
    { _binary_bg_kin_png_start, _binary_glass_kin_png_start },
    { _binary_bg_ai_png_start, _binary_glass_ai_png_start },
    { _binary_bg_fuji_png_start, _binary_glass_fuji_png_start },
    { _binary_bg_beni_png_start, _binary_glass_beni_png_start },
    { _binary_bg_matcha_png_start, _binary_glass_matcha_png_start },
    { _binary_bg_kaki_png_start, _binary_glass_kaki_png_start },
    { _binary_bg_sumi_png_start, _binary_glass_sumi_png_start },
    { _binary_bg_shiro_png_start, _binary_glass_shiro_png_start },
    { _binary_bg_yuki_png_start, _binary_glass_yuki_png_start },
};
static const unsigned char *const WALLPAPERS_END[UI_THEME_COUNT][2] = {
    { _binary_bg_seiji_png_end, _binary_glass_seiji_png_end },
    { _binary_bg_sakura_png_end, _binary_glass_sakura_png_end },
    { _binary_bg_kin_png_end, _binary_glass_kin_png_end },
    { _binary_bg_ai_png_end, _binary_glass_ai_png_end },
    { _binary_bg_fuji_png_end, _binary_glass_fuji_png_end },
    { _binary_bg_beni_png_end, _binary_glass_beni_png_end },
    { _binary_bg_matcha_png_end, _binary_glass_matcha_png_end },
    { _binary_bg_kaki_png_end, _binary_glass_kaki_png_end },
    { _binary_bg_sumi_png_end, _binary_glass_sumi_png_end },
    { _binary_bg_shiro_png_end, _binary_glass_shiro_png_end },
    { _binary_bg_yuki_png_end, _binary_glass_yuki_png_end },
};

static Tex *g_art[UI_IMAGE_COUNT];
static Tex *g_mask[UI_IMAGE_COUNT];
static Tex *g_backdrop, *g_glass;
static int g_backdrop_theme = -1;
static Tex *g_retired[2];

static Tex *tex_load(const unsigned char *png, const unsigned char *end, unsigned cap_stride, bool white)
{
    int w = 0, h = 0, comp = 0;
    const int size = (int)(end - png);
    if (size <= 0) return NULL;
    unsigned char *rgba = stbi_load_from_memory(png, size, &w, &h, &comp, 4);
    if (!rgba || w <= 0 || h <= 0) {
        if (rgba) stbi_image_free(rgba);
        return NULL;
    }
    Tex *t = calloc(1, sizeof(*t));
    if (!t) {
        stbi_image_free(rgba);
        return NULL;
    }
    t->width = (unsigned)w;
    t->height = (unsigned)h;
    t->stride = cap_stride > (unsigned)w ? cap_stride : (unsigned)w;
    t->pixels = calloc((size_t)t->stride * t->height, sizeof(u32));
    if (!t->pixels) {
        free(t);
        stbi_image_free(rgba);
        return NULL;
    }
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const unsigned char *p = rgba + ((size_t)y * (size_t)w + (size_t)x) * 4;
            const u32 r = white ? 255 : p[0], g = white ? 255 : p[1], b = white ? 255 : p[2];
            t->pixels[(size_t)y * t->stride + (size_t)x] = r | (g << 8) | (b << 16) | ((u32)p[3] << 24);
        }
    }
    stbi_image_free(rgba);
    return t;
}

static void tex_free(Tex *t)
{
    if (!t) return;
    free(t->pixels);
    free(t);
}

static bool recolourable(UiImage image)
{
    return image == UI_IMAGE_SEAL || image == UI_IMAGE_SEAL_40 || image == UI_IMAGE_SEAL_16 ||
           image == UI_IMAGE_ENSO || image == UI_IMAGE_LANTERN;
}

void ui_load_wallpaper(UiTheme theme)
{
    if ((int)theme == g_backdrop_theme || theme >= UI_THEME_COUNT) return;
    for (int i = 0; i < 2; ++i)
        if (g_retired[i]) tex_free(g_retired[i]);
    g_retired[0] = g_backdrop;
    g_retired[1] = g_glass;
    g_backdrop = tex_load(WALLPAPERS[theme][0], WALLPAPERS_END[theme][0], 0, false);
    g_glass = tex_load(WALLPAPERS[theme][1], WALLPAPERS_END[theme][1], 0, false);
    g_backdrop_theme = (int)theme;
}

bool ui_glass_ready(void) { return g_on_bottom && g_glass && g_backdrop_drawn; }

u32 android_white(float alpha)
{
    const int a = (int)(alpha * 255.0f + 0.5f);
    return UI_RGBA(0xFF, 0xFF, 0xFF, a < 0 ? 0 : a > 255 ? 255 : a);
}

/* Bilinear sample of a texture at (u, v) in pixels. */
static u32 sample(const Tex *t, float u, float v)
{
    if (u < 0.0f) u = 0.0f;
    if (v < 0.0f) v = 0.0f;
    if (u > (float)(t->width - 1)) u = (float)(t->width - 1);
    if (v > (float)(t->height - 1)) v = (float)(t->height - 1);
    const unsigned x0 = (unsigned)u, y0 = (unsigned)v;
    const unsigned x1 = x0 + 1 < t->width ? x0 + 1 : x0;
    const unsigned y1 = y0 + 1 < t->height ? y0 + 1 : y0;
    const float fx = u - (float)x0, fy = v - (float)y0;
    const u32 p00 = t->pixels[(size_t)y0 * t->stride + x0];
    const u32 p10 = t->pixels[(size_t)y0 * t->stride + x1];
    const u32 p01 = t->pixels[(size_t)y1 * t->stride + x0];
    const u32 p11 = t->pixels[(size_t)y1 * t->stride + x1];
    u32 out = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        const float top = (float)chan(p00, shift) * (1.0f - fx) + (float)chan(p10, shift) * fx;
        const float bottom = (float)chan(p01, shift) * (1.0f - fx) + (float)chan(p11, shift) * fx;
        out |= (u32)(top * (1.0f - fy) + bottom * fy + 0.5f) << shift;
    }
    return out;
}

/* Draws source rect (tx, ty, tw, th) of tex stretched to tw*sx by th*sy at
 * (x, y) in view units, modulated by tint. */
static void draw_part(const Tex *t, float x, float y, float tx, float ty, float tw, float th, float sx, float sy,
                      u32 tint)
{
    if (!t || !t->pixels || tw <= 0.0f || th <= 0.0f || sx == 0.0f || sy == 0.0f) return;
    const int x0 = (int)floorf(TX(x) + 0.5f), x1 = (int)floorf(TX(x + tw * sx) + 0.5f);
    const int y0 = (int)floorf(TY(y) + 0.5f), y1 = (int)floorf(TY(y + th * sy) + 0.5f);
    if (x1 <= x0 || y1 <= y0) return;
    const float tr = (float)chan(tint, 0) / 255.0f, tg = (float)chan(tint, 8) / 255.0f;
    const float tb = (float)chan(tint, 16) / 255.0f, ta = (float)chan(tint, 24) / 255.0f;
    if (ta <= 0.0f) return;
    for (int py = y0; py < y1; ++py) {
        const float v = ((float)(py - y0) + 0.5f) / (float)(y1 - y0);
        for (int px = x0; px < x1; ++px) {
            const float u = ((float)(px - x0) + 0.5f) / (float)(x1 - x0);
            const u32 s = sample(t, tx + u * tw - 0.5f, ty + v * th - 0.5f);
            const unsigned a = (unsigned)((float)chan(s, 24) * ta + 0.5f);
            if (!a) continue;
            const unsigned r = (unsigned)((float)chan(s, 0) * tr + 0.5f);
            const unsigned g = (unsigned)((float)chan(s, 8) * tg + 0.5f);
            const unsigned b = (unsigned)((float)chan(s, 16) * tb + 0.5f);
            blend_px(px, py, r | (g << 8) | (b << 16) | (a << 24), 255);
        }
    }
}

/* Fading from alpha_top to alpha_bottom, upside down if flip. */
static void draw_fade(const Tex *t, float x, float y, float w, float h, float tx, float ty, float tw, float th,
                      float alpha_top, float alpha_bottom, bool flip)
{
    if (!t || !t->pixels || w <= 0.0f || h <= 0.0f) return;
    const int x0 = (int)floorf(TX(x) + 0.5f), x1 = (int)floorf(TX(x + w) + 0.5f);
    const int y0 = (int)floorf(TY(y) + 0.5f), y1 = (int)floorf(TY(y + h) + 0.5f);
    if (x1 <= x0 || y1 <= y0) return;
    for (int py = y0; py < y1; ++py) {
        const float v = ((float)(py - y0) + 0.5f) / (float)(y1 - y0);
        const float alpha = alpha_top + (alpha_bottom - alpha_top) * v;
        if (alpha <= 0.004f) continue;
        const float sv = flip ? ty + (1.0f - v) * th : ty + v * th;
        for (int px = x0; px < x1; ++px) {
            const float u = ((float)(px - x0) + 0.5f) / (float)(x1 - x0);
            const u32 s = sample(t, tx + u * tw - 0.5f, sv - 0.5f);
            const unsigned a = (unsigned)((float)chan(s, 24) * alpha + 0.5f);
            if (!a) continue;
            blend_px(px, py, (s & 0x00FFFFFFu) | (a << 24), 255);
        }
    }
}

bool ui_backdrop(void)
{
    if (!g_backdrop) return false;
    draw_part(g_backdrop, 0.0f, 0.0f, 0.0f, 0.0f, (float)g_backdrop->width, (float)g_backdrop->height, 1.0f, 1.0f,
              android_white(1.0f));
    g_backdrop_drawn = true;
    return true;
}

/* The glass image is the wallpaper at half size, blurred: take the part
 * under r and draw it back at twice the size, so it lines up. */
bool ui_glass(UiRect r)
{
    if (!g_glass || !g_on_bottom || !g_backdrop_drawn || r.w < 2.0f || r.h < 2.0f) return false;
    draw_part(g_glass, r.x, r.y, r.x / 2.0f, r.y / 2.0f, r.w / 2.0f, r.h / 2.0f, 2.0f, 2.0f, android_white(1.0f));
    return true;
}

bool ui_wallpaper(UiRect r)
{
    if (!g_backdrop || r.w < 1.0f || r.h < 1.0f) return false;
    draw_part(g_backdrop, r.x, r.y, r.x, r.y, r.w, r.h, 1.0f, 1.0f, android_white(1.0f));
    return true;
}

/* The video look filter is a 3DS GPU feature; Android's decoder output is
 * shown as it is. */
void ui_set_video_look(unsigned sharpen, unsigned color)
{
    (void)sharpen;
    (void)color;
}

bool ui_image(UiImage image, float x, float y, float scale, float alpha)
{
    if (image >= UI_IMAGE_COUNT || !g_art[image]) return false;
    /* The seal, ensō and lantern art is celadon with transparent cut-outs,
     * so other themes recolour it wholesale. */
    const bool recolour = ui_theme() != UI_THEME_SEIJI && recolourable(image) && g_mask[image];
    const Tex *tex = recolour ? g_mask[image] : g_art[image];
    const u32 tint = recolour ? ui_with_alpha(g_ui_accent, (u8)(alpha * 255.0f)) : android_white(alpha);
    draw_part(tex, floorf(x + 0.5f), floorf(y + 0.5f), 0.0f, 0.0f, (float)g_art[image]->width,
              (float)g_art[image]->height, scale, scale, tint);
    return true;
}

bool ui_image_rotated(UiImage image, float cx, float cy, float scale, float angle, float alpha)
{
    if (image >= UI_IMAGE_COUNT || !g_art[image]) return false;
    const bool recolour = ui_theme() != UI_THEME_SEIJI && image == UI_IMAGE_ENSO && g_mask[image];
    const Tex *t = recolour ? g_mask[image] : g_art[image];
    const u32 tint = recolour ? ui_with_alpha(g_ui_accent, (u8)(alpha * 255.0f)) : android_white(alpha);
    const float tr = (float)chan(tint, 0) / 255.0f, tg = (float)chan(tint, 8) / 255.0f;
    const float tb = (float)chan(tint, 16) / 255.0f, ta = (float)chan(tint, 24) / 255.0f;
    const float pcx = TX(cx), pcy = TY(cy), s = TS(scale);
    const float half_w = (float)t->width * s * 0.5f, half_h = (float)t->height * s * 0.5f;
    const float ext = sqrtf(half_w * half_w + half_h * half_h) + 1.0f;
    const int x0 = (int)floorf(pcx - ext), x1 = (int)ceilf(pcx + ext);
    const int y0 = (int)floorf(pcy - ext), y1 = (int)ceilf(pcy + ext);
    const float ca = cosf(angle), sa = sinf(angle);
    for (int py = y0; py < y1; ++py) {
        for (int px = x0; px < x1; ++px) {
            const float dx = (float)px + 0.5f - pcx, dy = (float)py + 0.5f - pcy;
            const float lx = (dx * ca + dy * sa) / s + (float)t->width * 0.5f;
            const float ly = (-dx * sa + dy * ca) / s + (float)t->height * 0.5f;
            if (lx < 0.0f || ly < 0.0f || lx >= (float)t->width || ly >= (float)t->height) continue;
            const u32 sp = sample(t, lx - 0.5f, ly - 0.5f);
            const unsigned a = (unsigned)((float)chan(sp, 24) * ta + 0.5f);
            if (!a) continue;
            const unsigned r = (unsigned)((float)chan(sp, 0) * tr + 0.5f);
            const unsigned g = (unsigned)((float)chan(sp, 8) * tg + 0.5f);
            const unsigned b = (unsigned)((float)chan(sp, 16) * tb + 0.5f);
            blend_px(px, py, r | (g << 8) | (b << 16) | (a << 24), 255);
        }
    }
    return true;
}

bool ui_image_fade(UiImage image, float x, float y, float w, float h, float alpha_top, float alpha_bottom,
                   bool flip)
{
    if (image >= UI_IMAGE_COUNT || !g_art[image] || w < 1.0f || h < 1.0f) return false;
    draw_fade(g_art[image], x, y, w, h, 0.0f, 0.0f, (float)g_art[image]->width, (float)g_art[image]->height,
              alpha_top, alpha_bottom, flip);
    return true;
}

bool ui_image_part(UiImage image, float x, float y, float w, float h, float u0, float v0, float u1, float v1,
                   float alpha)
{
    if (image >= UI_IMAGE_COUNT || !g_art[image] || w < 1.0f || h < 1.0f) return false;
    const float tw = (float)g_art[image]->width, th = (float)g_art[image]->height;
    const float pw = tw * (u1 - u0), ph = th * (v1 - v0);
    if (pw <= 0.0f || ph <= 0.0f) return false;
    draw_part(g_art[image], x, y, tw * u0, th * v0, pw, ph, w / pw, h / ph, android_white(alpha));
    return true;
}

bool ui_icon(UiImage image, float cx, float cy, float size, u32 color)
{
    if (image >= UI_IMAGE_COUNT || !g_art[image]) return false;
    const float scale = size / (float)g_art[image]->width;
    draw_part(g_art[image], cx - size / 2.0f, cy - size / 2.0f, 0.0f, 0.0f, (float)g_art[image]->width,
              (float)g_art[image]->height, scale, scale, color);
    return true;
}

bool ui_image_tint(UiImage image, float x, float y, float scale, u32 color)
{
    if (image >= UI_IMAGE_COUNT || !g_art[image]) return false;
    const Tex *tex = recolourable(image) && g_mask[image] ? g_mask[image] : g_art[image];
    draw_part(tex, floorf(x + 0.5f), floorf(y + 0.5f), 0.0f, 0.0f, (float)g_art[image]->width,
              (float)g_art[image]->height, scale, scale, color);
    return true;
}

/* A tiling texture anchored to the view, so it lines up wherever it is
 * drawn: the texture repeats, and its coordinates are the view's. */
void ui_texture(UiImage image, float x, float y, float w, float h, u32 color)
{
    if (image >= UI_IMAGE_COUNT || !g_art[image] || w < 1.0f || h < 1.0f) return;
    const Tex *t = g_art[image];
    const int x0 = (int)floorf(TX(floorf(x + 0.5f)) + 0.5f), x1 = (int)floorf(TX(floorf(x + 0.5f) + w) + 0.5f);
    const int y0 = (int)floorf(TY(floorf(y + 0.5f)) + 0.5f), y1 = (int)floorf(TY(floorf(y + 0.5f) + h) + 0.5f);
    if (x1 <= x0 || y1 <= y0) return;
    for (int py = y0; py < y1; ++py) {
        const float vy = (float)(py + 0.5f - g_oy) / g_scale - g_dy;
        float sv = fmodf(vy, (float)t->height);
        if (sv < 0.0f) sv += (float)t->height;
        for (int px = x0; px < x1; ++px) {
            const float vx = (float)(px + 0.5f - g_ox) / g_scale - g_dx;
            float su = fmodf(vx, (float)t->width);
            if (su < 0.0f) su += (float)t->width;
            const u32 sp = sample(t, floorf(su), floorf(sv));
            const unsigned a = (unsigned)((float)chan(sp, 24) * (float)chan(color, 24) / 255.0f + 0.5f);
            if (!a) continue;
            const unsigned r = (unsigned)((float)chan(sp, 0) * (float)chan(color, 0) / 255.0f + 0.5f);
            const unsigned g = (unsigned)((float)chan(sp, 8) * (float)chan(color, 8) / 255.0f + 0.5f);
            const unsigned b = (unsigned)((float)chan(sp, 16) * (float)chan(color, 16) / 255.0f + 0.5f);
            blend_px(px, py, r | (g << 8) | (b << 16) | (a << 24), 255);
        }
    }
}

/* ---- Pictures ------------------------------------------------------------ */

struct UiPicture {
    Tex tex;
    unsigned width, height;
};

UiPicture *ui_picture_create(unsigned width, unsigned height)
{
    if (!width || !height) return NULL;
    UiPicture *picture = calloc(1, sizeof(*picture));
    if (!picture) return NULL;
    picture->tex.width = width;
    picture->tex.height = height;
    picture->tex.stride = width;
    picture->tex.pixels = calloc((size_t)width * height, sizeof(u32));
    if (!picture->tex.pixels) {
        free(picture);
        return NULL;
    }
    return picture;
}

bool ui_picture_set(UiPicture *picture, const u32 *pixels, unsigned width, unsigned height, unsigned stride)
{
    if (!picture || !pixels || width > picture->tex.width || height > picture->tex.height) return false;
    /* 0xRRGGBBAA words to the texture's UI_RGBA layout. */
    for (unsigned y = 0; y < height; ++y) {
        for (unsigned x = 0; x < width; ++x) {
            const u32 p = pixels[(size_t)y * stride + x];
            picture->tex.pixels[(size_t)y * picture->tex.stride + x] =
                (p >> 24) | ((p >> 8) & 0xFF00) | ((p << 8) & 0xFF0000) | (p << 24);
        }
    }
    picture->width = width;
    picture->height = height;
    return true;
}

void ui_picture_free(UiPicture *picture)
{
    if (!picture) return;
    free(picture->tex.pixels);
    free(picture);
}

bool ui_picture_draw(const UiPicture *picture, float x, float y, float scale, float alpha)
{
    if (!picture || !picture->width) return false;
    draw_part(&picture->tex, x, y, 0.0f, 0.0f, (float)picture->width, (float)picture->height, scale, scale,
              android_white(alpha));
    return true;
}

bool ui_picture_draw_fade(const UiPicture *picture, float x, float y, float scale, float alpha_top,
                          float alpha_bottom, bool flip)
{
    if (!picture || !picture->width) return false;
    draw_fade(&picture->tex, x, y, (float)picture->width * scale, (float)picture->height * scale, 0.0f, 0.0f,
              (float)picture->width, (float)picture->height, alpha_top, alpha_bottom, flip);
    return true;
}

bool ui_art_load(void)
{
    bool ok = true;
    for (int i = 0; i < UI_IMAGE_COUNT; ++i) {
        g_art[i] = tex_load(ART[i], ART_END[i], 0, false);
        if (!g_art[i]) {
            ok = false;
            continue;
        }
        if (recolourable((UiImage)i)) g_mask[i] = tex_load(ART[i], ART_END[i], 0, true);
    }
    return ok;
}

void ui_art_free(void)
{
    for (int i = 0; i < UI_IMAGE_COUNT; ++i) {
        tex_free(g_art[i]);
        tex_free(g_mask[i]);
        g_art[i] = g_mask[i] = NULL;
    }
    for (int i = 0; i < 2; ++i) {
        tex_free(g_retired[i]);
        g_retired[i] = NULL;
    }
    tex_free(g_backdrop);
    tex_free(g_glass);
    g_backdrop = g_glass = NULL;
    g_backdrop_theme = -1;
}
