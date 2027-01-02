#include "render.h"
#include "android_app.h"
#include "app_paths.h"
#include "diagnostic.h"
#include "platform.h"
#include "ui.h"
#include "ui_android.h"
#include "ui_vita.h"
#include "webrtc_transport.h"

#include <android/native_window.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* The Android screen: one SurfaceView showing the 960x544 UI framebuffer that
 * source/android/ui.c draws (the same single-screen layout as the Vita's
 * screens.c). render() composes the app's screens and, while streaming, the
 * decoded video underneath. */

/* Where screens.c puts the game's keyboard (twice its 3DS size). */
#define KEYBOARD_X 160
#define KEYBOARD_Y 32
#define KEYBOARD_SCALE 2

static PlatLock g_window_lock = PLAT_LOCK_INIT;
static ANativeWindow *g_window;
static int g_window_width, g_window_height;

static unsigned g_shown_frames;
static bool g_screenshot_requested;
static const char *g_notice;
static bool g_keyboard;

/* Where the last frame went, in screen pixels: touches click there. */
static UiRect g_video_rect;
static void draw_gamepad(void);

UiRect render_video_rect(void) { return g_video_rect; }

void android_present_attach(void *window)
{
    plat_lock(&g_window_lock);
    if (g_window) ANativeWindow_release(g_window);
    g_window = (ANativeWindow *)window;
    if (g_window) ANativeWindow_acquire(g_window);
    g_window_width = g_window_height = 0;
    plat_unlock(&g_window_lock);
}

void android_present_framebuffer(const u32 *pixels, int width, int height)
{
    if (!pixels || width <= 0 || height <= 0) return;
    plat_lock(&g_window_lock);
    ANativeWindow *window = g_window;
    if (!window) {
        plat_unlock(&g_window_lock);
        return;
    }
    if (g_window_width != width || g_window_height != height) {
        ANativeWindow_setBuffersGeometry(window, width, height, WINDOW_FORMAT_RGBA_8888);
        g_window_width = width;
        g_window_height = height;
    }
    ANativeWindow_Buffer buffer;
    if (ANativeWindow_lock(window, &buffer, NULL) == 0) {
        const int copy_w = width < buffer.width ? width : buffer.width;
        const int copy_h = height < buffer.height ? height : buffer.height;
        for (int y = 0; y < copy_h; ++y)
            memcpy((u32 *)buffer.bits + (size_t)y * buffer.stride, pixels + (size_t)y * width,
                   (size_t)copy_w * sizeof(u32));
        ANativeWindow_unlockAndPost(window);
    }
    plat_unlock(&g_window_lock);
}

void render(const App *app, bool draw_ui)
{
    (void)draw_ui;
    const bool streaming = app->view == VIEW_STREAM;
    g_keyboard = streaming && app->keyboard_open;
    ui_frame_begin();
    if (streaming) {
        /* Frames are only looked at under the transport lock: the decoder
         * can be rebuilt from the media thread for a new stream size. */
        webrtc_transport_lock();
        /* Decoded video is drawn on the UI surface during the streaming
         * work; the menus below stay usable meanwhile. */
        webrtc_transport_unlock();
    }
    screens_draw_top(app);
    const bool gamepad = streaming && !app->keyboard_open && !app->stream_menu && !app->controls_open;
    android_input_set_gamepad(gamepad);
    if (gamepad) draw_gamepad();
    ui_screen();
    ui_frame_finish();
    ui_frame_end();
}

/* The virtual mobile controls: left stick, L/R, Start/Select, A/B/X/Y. */
static void draw_gamepad(void)
{
    const u32 held = android_input_gamepad_held();
    float kx = 0.0f, ky = 0.0f;
    android_input_gamepad_stick(&kx, &ky);
    ui_screen();
    const u32 idle = UI_RGBA(0xEE, 0xEA, 0xE2, 0x22);
    const u32 idle_line = UI_RGBA(0xEE, 0xEA, 0xE2, 0x55);
    const u32 on = ui_with_alpha(UI_ACCENT, 0xB0);
    const u32 ink = UI_RGBA(0xEE, 0xEA, 0xE2, 0xC0);

    /* Shoulders. */
    ui_rounded(8, 8, 130, 48, 12, (held & PLAT_KEY_L) ? on : idle);
    ui_rounded(822, 8, 130, 48, 12, (held & PLAT_KEY_R) ? on : idle);
    ui_text(8 + 65, 8 + 12, 22, ink, UI_ALIGN_CENTER, "L");
    ui_text(822 + 65, 8 + 12, 22, ink, UI_ALIGN_CENTER, "R");

    /* Start / Select. */
    ui_rounded(404, 12, 64, 36, 10, (held & PLAT_KEY_SELECT) ? on : idle);
    ui_rounded(492, 12, 64, 36, 10, (held & PLAT_KEY_START) ? on : idle);
    ui_text(404 + 32, 12 + 11, 13, ink, UI_ALIGN_CENTER, "SELECT");
    ui_text(492 + 32, 12 + 11, 13, ink, UI_ALIGN_CENTER, "START");

    /* Left stick. */
    ui_circle(150, 395, 90, idle);
    ui_circle(150, 395, 88, UI_RGBA(0, 0, 0, 0x00));
    ui_outline(150 - 90, 395 - 90, 180, 180, 2.0f, idle_line);
    ui_circle(150.0f + kx * 56.0f, 395.0f - ky * 56.0f, 32, UI_RGBA(0xEE, 0xEA, 0xE2, 0x70));

    /* Face buttons. */
    static const struct { float x, y; const char *label; u32 bit; } B[4] = {
        { 913, 420, "A", PLAT_KEY_A },
        { 855, 478, "B", PLAT_KEY_B },
        { 855, 362, "X", PLAT_KEY_X },
        { 797, 420, "Y", PLAT_KEY_Y },
    };
    for (int i = 0; i < 4; ++i) {
        ui_circle(B[i].x, B[i].y, 30, (held & B[i].bit) ? on : idle);
        ui_text(B[i].x, B[i].y - 11, 22, ink, UI_ALIGN_CENTER, B[i].label);
    }
}

PlatTouch render_map_touch(PlatTouch touch)
{
    if (!g_keyboard) return touch;
    /* The keyboard reads touches in its own 320x240. */
    PlatTouch out = touch;
    out.x = (s16)floorf((float)(touch.x - KEYBOARD_X) / KEYBOARD_SCALE);
    out.y = (s16)floorf((float)(touch.y - KEYBOARD_Y) / KEYBOARD_SCALE);
    return out;
}

unsigned render_shown_frames(void) { return g_shown_frames; }
void render_request_screenshot(void) { g_screenshot_requested = true; }

const char *render_take_notice(void)
{
    (void)g_screenshot_requested;
    const char *notice = g_notice;
    g_notice = NULL;
    return notice;
}

void render_note_loop(unsigned loop_ms) { (void)loop_ms; }
