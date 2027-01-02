#include "platform.h"
#include "desktop.h"

#include <GLFW/glfw3.h>
#include <math.h>
#include <string.h>

/* Desktop input: keyboard and the first standard gamepad (USB or Bluetooth)
 * mapped to the same PLAT_KEY_* bits as the consoles. The mouse acts as the
 * touch screen on the 960x544 picture. */

#define STICK_DIRECTION 45

static PlatInput g_input;
static u32 g_key_bits;
static u32 g_repeat_delay = 18, g_repeat_interval = 5;
static unsigned g_held_frames[32];
static bool g_mouse_down;
static float g_mouse_x, g_mouse_y;

static u32 key_bit(int key)
{
    switch (key) {
    case GLFW_KEY_X: return PLAT_KEY_A;
    case GLFW_KEY_Z: return PLAT_KEY_B;
    case GLFW_KEY_ESCAPE: return PLAT_KEY_B;
    case GLFW_KEY_SPACE: return PLAT_KEY_A;
    case GLFW_KEY_S: return PLAT_KEY_X;
    case GLFW_KEY_A: return PLAT_KEY_Y;
    case GLFW_KEY_Q: return PLAT_KEY_L;
    case GLFW_KEY_E: return PLAT_KEY_R;
    case GLFW_KEY_ENTER: return PLAT_KEY_START;
    case GLFW_KEY_TAB: return PLAT_KEY_SELECT;
    case GLFW_KEY_UP: return PLAT_KEY_DUP;
    case GLFW_KEY_DOWN: return PLAT_KEY_DDOWN;
    case GLFW_KEY_LEFT: return PLAT_KEY_DLEFT;
    case GLFW_KEY_RIGHT: return PLAT_KEY_DRIGHT;
    default: return 0;
    }
}

static void key_callback(GLFWwindow *win, int key, int scancode, int action, int mods)
{
    (void)win;
    (void)scancode;
    (void)mods;
    const u32 bit = key_bit(key);
    if (!bit) return;
    if (action == GLFW_PRESS) g_key_bits |= bit;
    else if (action == GLFW_RELEASE) g_key_bits &= ~bit;
}

static void map_mouse(GLFWwindow *win, double *fx, double *fy)
{
    int ww = 960, wh = 544;
    glfwGetWindowSize(win, &ww, &wh);
    if (ww <= 0 || wh <= 0) {
        *fx = *fy = 0.0f;
        return;
    }
    *fx = (float)(g_mouse_x * 960.0 / (double)ww);
    *fy = (float)(g_mouse_y * 544.0 / (double)wh);
}

static void mouse_button_callback(GLFWwindow *win, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double cx = 0.0, cy = 0.0;
    glfwGetCursorPos(win, &cx, &cy);
    g_mouse_x = (float)cx;
    g_mouse_y = (float)cy;
    if (action == GLFW_PRESS) g_mouse_down = true;
    else if (action == GLFW_RELEASE) g_mouse_down = false;
}

static void cursor_callback(GLFWwindow *win, double x, double y)
{
    (void)win;
    g_mouse_x = (float)x;
    g_mouse_y = (float)y;
}

void desktop_input_install(void)
{
    GLFWwindow *win = desktop_window();
    if (!win) return;
    glfwSetKeyCallback(win, key_callback);
    glfwSetMouseButtonCallback(win, mouse_button_callback);
    glfwSetCursorPosCallback(win, cursor_callback);
}

static u32 read_gamepad(s16 *lx, s16 *ly, s16 *rx, s16 *ry)
{
    *lx = *ly = *rx = *ry = 0;
    for (int j = GLFW_JOYSTICK_1; j <= GLFW_JOYSTICK_LAST; ++j) {
        if (!glfwJoystickPresent(j) || !glfwJoystickIsGamepad(j)) continue;
        GLFWgamepadstate st;
        if (!glfwGetGamepadState(j, &st)) continue;
        const unsigned char *b = st.buttons;
        u32 pad = 0;
        if (b[GLFW_GAMEPAD_BUTTON_B]) pad |= PLAT_KEY_A;       /* right face button */
        if (b[GLFW_GAMEPAD_BUTTON_A]) pad |= PLAT_KEY_B;       /* bottom face button */
        if (b[GLFW_GAMEPAD_BUTTON_Y]) pad |= PLAT_KEY_X;       /* top face button */
        if (b[GLFW_GAMEPAD_BUTTON_X]) pad |= PLAT_KEY_Y;       /* left face button */
        if (b[GLFW_GAMEPAD_BUTTON_LEFT_BUMPER]) pad |= PLAT_KEY_L;
        if (b[GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER]) pad |= PLAT_KEY_R;
        if (b[GLFW_GAMEPAD_BUTTON_BACK]) pad |= PLAT_KEY_SELECT;
        if (b[GLFW_GAMEPAD_BUTTON_START]) pad |= PLAT_KEY_START;
        if (b[GLFW_GAMEPAD_BUTTON_LEFT_THUMB]) pad |= PLAT_KEY_L3;
        if (b[GLFW_GAMEPAD_BUTTON_RIGHT_THUMB]) pad |= PLAT_KEY_R3;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_UP]) pad |= PLAT_KEY_DUP;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_DOWN]) pad |= PLAT_KEY_DDOWN;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_LEFT]) pad |= PLAT_KEY_DLEFT;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_RIGHT]) pad |= PLAT_KEY_DRIGHT;
        if (st.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] > 0.5f) pad |= PLAT_KEY_ZL;
        if (st.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] > 0.5f) pad |= PLAT_KEY_ZR;
        float ax = st.axes[GLFW_GAMEPAD_AXIS_LEFT_X], ay = st.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];
        float bx = st.axes[GLFW_GAMEPAD_AXIS_RIGHT_X], by = st.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y];
        if (fabsf(ax) < 0.15f) ax = 0.0f;
        if (fabsf(ay) < 0.15f) ay = 0.0f;
        if (fabsf(bx) < 0.15f) bx = 0.0f;
        if (fabsf(by) < 0.15f) by = 0.0f;
        *lx = (s16)(ax * PLAT_LSTICK_REACH);
        *ly = (s16)(-ay * PLAT_LSTICK_REACH); /* GLFW's Y points down */
        *rx = (s16)(bx * PLAT_RSTICK_REACH);
        *ry = (s16)(-by * PLAT_RSTICK_REACH);
        return pad;
    }
    return 0;
}

void plat_input_scan(void)
{
    glfwPollEvents();
    PlatInput *in = &g_input;
    u32 held = g_key_bits;
    s16 lx, ly, rx, ry;
    const u32 pad = read_gamepad(&lx, &ly, &rx, &ry);
    held |= pad;
    if (lx > STICK_DIRECTION) held |= PLAT_KEY_CPAD_RIGHT;
    if (lx < -STICK_DIRECTION) held |= PLAT_KEY_CPAD_LEFT;
    if (ly > STICK_DIRECTION) held |= PLAT_KEY_CPAD_UP;
    if (ly < -STICK_DIRECTION) held |= PLAT_KEY_CPAD_DOWN;
    if (rx > STICK_DIRECTION) held |= PLAT_KEY_CSTICK_RIGHT;
    if (rx < -STICK_DIRECTION) held |= PLAT_KEY_CSTICK_LEFT;
    if (ry > STICK_DIRECTION) held |= PLAT_KEY_CSTICK_UP;
    if (ry < -STICK_DIRECTION) held |= PLAT_KEY_CSTICK_DOWN;
    in->lstick_x = lx;
    in->lstick_y = ly;
    in->rstick_x = rx;
    in->rstick_y = ry;

    in->touch_count = 0;
    in->rear_count = 0;
    if (g_mouse_down) {
        GLFWwindow *win = desktop_window();
        float fx = 0.0f, fy = 0.0f;
        if (win) map_mouse(win, &fx, &fy);
        int px = (int)(fx + 0.5f), py = (int)(fy + 0.5f);
        if (px < 0) px = 0;
        if (px >= PLAT_TOUCH_WIDTH) px = PLAT_TOUCH_WIDTH - 1;
        if (py < 0) py = 0;
        if (py >= PLAT_TOUCH_HEIGHT) py = PLAT_TOUCH_HEIGHT - 1;
        in->touch[0] = (PlatTouch){ (s16)px, (s16)py, 0 };
        in->touch_count = 1;
        held |= PLAT_KEY_TOUCH;
    }

    const u32 previous = in->held;
    in->held = held;
    in->down = held & ~previous;
    in->up = previous & ~held;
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

void plat_input_set_extra_buttons(PlatExtraButtons where) { (void)where; }
bool plat_input_extra_button(unsigned index, PlatExtraButton *out)
{
    (void)index;
    (void)out;
    return false;
}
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
