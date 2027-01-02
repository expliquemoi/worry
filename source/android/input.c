#include "platform.h"
#include "android_app.h"

#include <android/keycodes.h>
#include <math.h>
#include <string.h>

/* Android's controls: the touch screen (fed from Java's MotionEvents), an
 * optional Bluetooth/USB gamepad and the BACK key. Buttons keep the 3DS's
 * positions: Android's bottom face button (A) is Nintendo's B, its right
 * one (B) is A. The touch screen's edge buttons stand in for L2 / R2 / L3 /
 * R3 during a game, as on the Vita. */

#define STICK_DIRECTION 60

static PlatInput g_input;
static PlatExtraButtons g_extra = PLAT_EXTRA_OFF;
static u32 g_key_bits;
static float g_stick_lx, g_stick_ly, g_stick_rx, g_stick_ry;
static u32 g_repeat_delay = 18, g_repeat_interval = 5;
static unsigned g_held_frames[32];

typedef struct {
    bool active;
    int id;
    s16 x, y;
    u32 gkey;    /* virtual pad button held by this finger, 0 if none */
    bool stick;  /* this finger drives the virtual left stick */
} TouchSlot;

static TouchSlot g_touches[PLAT_TOUCH_MAX];

/* ---- Virtual mobile gamepad (960x544 surface pixels) ------------------- */
#define PAD_JOY_X 220.0f
#define PAD_JOY_Y 395.0f
#define PAD_JOY_R 90.0f
#define PAD_BTN_R 30.0f
#define PAD_A_X 913.0f
#define PAD_A_Y 420.0f
#define PAD_B_X 855.0f
#define PAD_B_Y 478.0f
#define PAD_X_X 855.0f
#define PAD_X_Y 375.0f
#define PAD_Y_X 797.0f
#define PAD_Y_Y 420.0f

static bool g_gamepad_on;
static float g_vstick_x, g_vstick_y;
static bool g_vstick_active;

static bool in_rect(float x, float y, float rx, float ry, float rw, float rh)
{
    return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

static bool in_circle(float x, float y, float cx, float cy, float r)
{
    const float dx = x - cx, dy = y - cy;
    return dx * dx + dy * dy <= r * r;
}

static void stick_update(TouchSlot *slot, float x, float y)
{
    float dx = (x - PAD_JOY_X) / PAD_JOY_R, dy = (y - PAD_JOY_Y) / PAD_JOY_R;
    const float d = sqrtf(dx * dx + dy * dy);
    if (d > 1.0f) { dx /= d; dy /= d; }
    g_vstick_x = dx;
    g_vstick_y = -dy; /* the phone's Y points down */
    g_vstick_active = true;
    (void)slot;
}

/* True when the touch landed on a pad control and was consumed. */
static bool gamepad_touch(TouchSlot *slot, float x, float y, bool fresh)
{
    if (!g_gamepad_on) return false;
    /* The on-screen L2 / R2 / L3 / R3 (Settings > Controls > Touch screen)
     * take priority over the pad, even where their rectangles overlap the
     * stick or the face buttons, so they still fire. */
    if (g_extra == PLAT_EXTRA_FRONT) {
        static const struct { float x, y, w, h; } FRONT_RECTS[4] = {
            { 0.0f, 120.0f, 112.0f, 104.0f },
            { 0.0f, 240.0f, 112.0f, 104.0f },
            { 848.0f, 120.0f, 112.0f, 104.0f },
            { 848.0f, 240.0f, 112.0f, 104.0f },
        };
        for (int i = 0; i < 4; ++i)
            if (x >= FRONT_RECTS[i].x && x < FRONT_RECTS[i].x + FRONT_RECTS[i].w &&
                y >= FRONT_RECTS[i].y && y < FRONT_RECTS[i].y + FRONT_RECTS[i].h)
                return false;
    }
    if (slot->stick) {
        stick_update(slot, x, y);
        return true;
    }
    if (slot->gkey) return true;
    if (in_circle(x, y, PAD_JOY_X, PAD_JOY_Y, PAD_JOY_R)) {
        slot->stick = true;
        stick_update(slot, x, y);
        return true;
    }
    u32 key = 0;
    if (in_circle(x, y, PAD_A_X, PAD_A_Y, PAD_BTN_R)) key = PLAT_KEY_A;
    else if (in_circle(x, y, PAD_B_X, PAD_B_Y, PAD_BTN_R)) key = PLAT_KEY_B;
    else if (in_circle(x, y, PAD_X_X, PAD_X_Y, PAD_BTN_R)) key = PLAT_KEY_X;
    else if (in_circle(x, y, PAD_Y_X, PAD_Y_Y, PAD_BTN_R)) key = PLAT_KEY_Y;
    else if (in_rect(x, y, 8, 8, 130, 48)) key = PLAT_KEY_L;
    else if (in_rect(x, y, 822, 8, 130, 48)) key = PLAT_KEY_R;
    else if (in_rect(x, y, 404, 12, 64, 36)) key = PLAT_KEY_SELECT;
    else if (in_rect(x, y, 492, 12, 64, 36)) key = PLAT_KEY_START;
    if (key) {
        slot->gkey = key;
        return true;
    }
    return !fresh; /* a moving finger that started elsewhere is left alone */
}

static void gamepad_clear(void)
{
    g_vstick_x = g_vstick_y = 0.0f;
    g_vstick_active = false;
    for (int i = 0; i < PLAT_TOUCH_MAX; ++i) {
        if (g_touches[i].active && (g_touches[i].gkey || g_touches[i].stick)) {
            g_touches[i].active = false;
            g_touches[i].gkey = 0;
            g_touches[i].stick = false;
        }
    }
}

void android_input_set_gamepad(bool on)
{
    if (!on && g_gamepad_on) gamepad_clear();
    g_gamepad_on = on;
}

u32 android_input_gamepad_held(void)
{
    u32 held = 0;
    for (int i = 0; i < PLAT_TOUCH_MAX; ++i)
        if (g_touches[i].active && g_touches[i].gkey) held |= g_touches[i].gkey;
    return held;
}

void android_input_gamepad_stick(float *x, float *y)
{
    if (x) *x = g_vstick_x;
    if (y) *y = g_vstick_y;
}

void android_input_reset(void)
{
    memset(g_touches, 0, sizeof(g_touches));
    g_key_bits = 0;
    g_stick_lx = g_stick_ly = g_stick_rx = g_stick_ry = 0.0f;
    g_vstick_x = g_vstick_y = 0.0f;
    g_vstick_active = false;
}

void android_input_touch(int action, int id, float x, float y)
{
    int slot = -1, free_slot = -1;
    for (int i = 0; i < PLAT_TOUCH_MAX; ++i) {
        if (g_touches[i].active && g_touches[i].id == id) {
            slot = i;
            break;
        }
        if (!g_touches[i].active && free_slot < 0) free_slot = i;
    }
    if (action == 2) { /* up */
        if (slot >= 0) {
            g_touches[slot].active = false;
            g_touches[slot].gkey = 0;
            g_touches[slot].stick = false;
        }
        return;
    }
    if (slot < 0) slot = free_slot;
    if (slot < 0) return;
    const bool fresh = !g_touches[slot].active;
    if (fresh) {
        g_touches[slot].gkey = 0;
        g_touches[slot].stick = false;
    }
    g_touches[slot].active = true;
    g_touches[slot].id = id;
    if (gamepad_touch(&g_touches[slot], x, y, fresh)) return;
    int px = (int)(x + 0.5f), py = (int)(y + 0.5f);
    if (px < 0) px = 0;
    if (px >= PLAT_TOUCH_WIDTH) px = PLAT_TOUCH_WIDTH - 1;
    if (py < 0) py = 0;
    if (py >= PLAT_TOUCH_HEIGHT) py = PLAT_TOUCH_HEIGHT - 1;
    g_touches[slot].x = (s16)px;
    g_touches[slot].y = (s16)py;
}

static u32 key_for(int keycode)
{
    switch (keycode) {
    case AKEYCODE_BUTTON_A: return PLAT_KEY_B; /* bottom face button */
    case AKEYCODE_BUTTON_B: return PLAT_KEY_A; /* right face button */
    case AKEYCODE_BUTTON_X: return PLAT_KEY_Y; /* left face button */
    case AKEYCODE_BUTTON_Y: return PLAT_KEY_X; /* top face button */
    case AKEYCODE_BUTTON_L1: return PLAT_KEY_L;
    case AKEYCODE_BUTTON_R1: return PLAT_KEY_R;
    case AKEYCODE_BUTTON_L2: return PLAT_KEY_ZL;
    case AKEYCODE_BUTTON_R2: return PLAT_KEY_ZR;
    case AKEYCODE_BUTTON_THUMBL: return PLAT_KEY_L3;
    case AKEYCODE_BUTTON_THUMBR: return PLAT_KEY_R3;
    case AKEYCODE_BUTTON_START: return PLAT_KEY_START;
    case AKEYCODE_BUTTON_SELECT: return PLAT_KEY_SELECT;
    case AKEYCODE_DPAD_UP: return PLAT_KEY_DUP;
    case AKEYCODE_DPAD_DOWN: return PLAT_KEY_DDOWN;
    case AKEYCODE_DPAD_LEFT: return PLAT_KEY_DLEFT;
    case AKEYCODE_DPAD_RIGHT: return PLAT_KEY_DRIGHT;
    case AKEYCODE_BACK: return PLAT_KEY_B;
    case AKEYCODE_ENTER: return PLAT_KEY_A;
    default: return 0;
    }
}

void android_input_key(int keycode, bool down)
{
    const u32 key = key_for(keycode);
    if (!key) return;
    if (down) g_key_bits |= key;
    else g_key_bits &= ~key;
}

void android_input_stick(float lx, float ly, float rx, float ry)
{
    /* Android's Y axis points down; the console's points up. */
    g_stick_lx = lx;
    g_stick_ly = -ly;
    g_stick_rx = rx;
    g_stick_ry = -ry;
}

static s16 to_reach(float value, int reach)
{
    if (value > 1.0f) value = 1.0f;
    if (value < -1.0f) value = -1.0f;
    const float scaled = value * (float)reach;
    return (s16)(scaled > 127.0f ? 127 : scaled < -127.0f ? -127 : scaled);
}

/* ---- Touch screen buttons for L2 / R2 / L3 / R3 ------------------------- */

#define FRONT_W 112
#define FRONT_H 104
static const struct {
    s16 x, y;
    u32 key;
} FRONT[4] = {
    { 0, 120, PLAT_KEY_ZL },
    { 0, 120 + FRONT_H + 16, PLAT_KEY_L3 },
    { PLAT_TOUCH_WIDTH - FRONT_W, 120, PLAT_KEY_ZR },
    { PLAT_TOUCH_WIDTH - FRONT_W, 120 + FRONT_H + 16, PLAT_KEY_R3 },
};

static u32 g_front_held;

void plat_input_set_extra_buttons(PlatExtraButtons where) { g_extra = where; }

/* Takes the touches on the front buttons out of the list. */
static u32 front_buttons(PlatInput *in)
{
    if (g_extra != PLAT_EXTRA_FRONT) return 0;
    u32 keys = 0;
    unsigned kept = 0;
    for (unsigned i = 0; i < in->touch_count; ++i) {
        const PlatTouch t = in->touch[i];
        bool on_button = false;
        for (unsigned b = 0; b < 4; ++b) {
            if (t.x >= FRONT[b].x && t.x < FRONT[b].x + FRONT_W && t.y >= FRONT[b].y &&
                t.y < FRONT[b].y + FRONT_H) {
                keys |= FRONT[b].key;
                on_button = true;
            }
        }
        if (!on_button) in->touch[kept++] = t;
    }
    in->touch_count = (u8)kept;
    return keys;
}

bool plat_input_extra_button(unsigned index, PlatExtraButton *out)
{
    if (g_extra != PLAT_EXTRA_FRONT || index >= 4) return false;
    out->x = FRONT[index].x;
    out->y = FRONT[index].y;
    out->w = FRONT_W;
    out->h = FRONT_H;
    out->key = FRONT[index].key;
    out->held = (g_front_held & FRONT[index].key) != 0;
    return true;
}

/* ---- Scan --------------------------------------------------------------- */

void plat_input_scan(void)
{
    PlatInput *in = &g_input;
    u32 held = g_key_bits & ~PLAT_KEY_TOUCH;

    if (g_vstick_active) {
        in->lstick_x = to_reach(g_vstick_x, PLAT_LSTICK_REACH);
        in->lstick_y = to_reach(g_vstick_y, PLAT_LSTICK_REACH);
    } else {
        in->lstick_x = to_reach(g_stick_lx, PLAT_LSTICK_REACH);
        in->lstick_y = to_reach(g_stick_ly, PLAT_LSTICK_REACH);
    }
    in->rstick_x = to_reach(g_stick_rx, PLAT_RSTICK_REACH);
    in->rstick_y = to_reach(g_stick_ry, PLAT_RSTICK_REACH);
    if (in->lstick_x > STICK_DIRECTION) held |= PLAT_KEY_CPAD_RIGHT;
    if (in->lstick_x < -STICK_DIRECTION) held |= PLAT_KEY_CPAD_LEFT;
    if (in->lstick_y > STICK_DIRECTION) held |= PLAT_KEY_CPAD_UP;
    if (in->lstick_y < -STICK_DIRECTION) held |= PLAT_KEY_CPAD_DOWN;
    if (in->rstick_x > STICK_DIRECTION) held |= PLAT_KEY_CSTICK_RIGHT;
    if (in->rstick_x < -STICK_DIRECTION) held |= PLAT_KEY_CSTICK_LEFT;
    if (in->rstick_y > STICK_DIRECTION) held |= PLAT_KEY_CSTICK_UP;
    if (in->rstick_y < -STICK_DIRECTION) held |= PLAT_KEY_CSTICK_DOWN;

    in->touch_count = 0;
    for (unsigned i = 0; i < PLAT_TOUCH_MAX; ++i) {
        if (!g_touches[i].active) continue;
        if (g_touches[i].gkey) { held |= g_touches[i].gkey; continue; }
        if (g_touches[i].stick) continue;
        in->touch[in->touch_count++] =
            (PlatTouch){ g_touches[i].x, g_touches[i].y, (u8)g_touches[i].id };
    }
    g_front_held = front_buttons(in);
    held |= g_front_held;
    if (in->touch_count) held |= PLAT_KEY_TOUCH;
    in->rear_count = 0;

    const u32 previous = in->held;
    in->held = held;
    in->down = held & ~previous;
    in->up = previous & ~held;
    /* Repeats, counted in scans like the 3DS's HID: first after delay, then
     * every interval. */
    in->repeat = in->down;
    for (unsigned bit = 0; bit < 32; ++bit) {
        if (!(held & (1u << bit))) {
            g_held_frames[bit] = 0;
            continue;
        }
        const unsigned frames = ++g_held_frames[bit];
        if (frames > g_repeat_delay &&
            (frames - g_repeat_delay) % (g_repeat_interval ? g_repeat_interval : 1) == 0)
            in->repeat |= 1u << bit;
    }
    in->slider_3d = 0.0f;
}

const PlatInput *plat_input(void) { return &g_input; }

void plat_input_set_repeat(u32 delay, u32 interval)
{
    g_repeat_delay = delay;
    g_repeat_interval = interval;
}

/* No gyroscope yet: the phone's sensors need Java's SensorManager. */
bool plat_gyro_enable(bool on)
{
    (void)on;
    return false;
}

void plat_gyro_read(float *yaw_dps, float *pitch_dps)
{
    if (yaw_dps) *yaw_dps = 0.0f;
    if (pitch_dps) *pitch_dps = 0.0f;
}
