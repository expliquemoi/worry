/* Worry desktop core: shared window, OpenGL context and keyboard/gamepad
 * input layer for macOS and Windows. The input bits use the same layout as
 * include/platform.h (PLAT_KEY_*), so the shared engine can read them once
 * the rest of the platform layer is wired. */

#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_RIGHT  (1u << 4)
#define KEY_LEFT   (1u << 5)
#define KEY_UP     (1u << 6)
#define KEY_DOWN   (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)
#define KEY_X      (1u << 10)
#define KEY_Y      (1u << 11)

static unsigned g_keys;
static unsigned g_keys_new;

static void draw_rect(float x, float y, float w, float h, float r, float g, float b)
{
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

/* A small button pad on the lower screen area, lit when its key is held. */
static void draw_pad(float cx, float cy, unsigned bit)
{
    const int on = (g_keys & bit) != 0;
    if (on) draw_rect(cx - 26, cy - 26, 52, 52, 0.36f, 0.71f, 0.61f);
    else draw_rect(cx - 26, cy - 26, 52, 52, 0.09f, 0.09f, 0.11f);
    draw_rect(cx - 24, cy - 24, 48, 48, on ? 0.49f : 0.14f, on ? 0.82f : 0.14f, on ? 0.72f : 0.17f);
}

static void key_cb(GLFWwindow *win, int key, int scancode, int action, int mods)
{
    (void)win;
    (void)scancode;
    (void)mods;
    unsigned bit = 0;
    switch (key) {
    case GLFW_KEY_X: bit = KEY_A; break;
    case GLFW_KEY_Z: bit = KEY_B; break;
    case GLFW_KEY_S: bit = KEY_X; break;
    case GLFW_KEY_A: bit = KEY_Y; break;
    case GLFW_KEY_Q: bit = KEY_L; break;
    case GLFW_KEY_E: bit = KEY_R; break;
    case GLFW_KEY_ENTER: bit = KEY_START; break;
    case GLFW_KEY_TAB: bit = KEY_SELECT; break;
    case GLFW_KEY_RIGHT: bit = KEY_RIGHT; break;
    case GLFW_KEY_LEFT: bit = KEY_LEFT; break;
    case GLFW_KEY_UP: bit = KEY_UP; break;
    case GLFW_KEY_DOWN: bit = KEY_DOWN; break;
    default: break;
    }
    if (!bit) return;
    if (action == GLFW_PRESS) {
        g_keys |= bit;
        g_keys_new |= bit;
    } else if (action == GLFW_RELEASE) {
        g_keys &= ~bit;
    }
}

/* Reads the first connected gamepad with the standard mapping and folds it
 * into the same key bits. */
static void poll_gamepad(void)
{
    for (int j = GLFW_JOYSTICK_1; j <= GLFW_JOYSTICK_LAST; ++j) {
        if (!glfwJoystickPresent(j) || !glfwJoystickIsGamepad(j)) continue;
        GLFWgamepadstate st;
        if (!glfwGetGamepadState(j, &st)) continue;
        const unsigned char *b = st.buttons;
        unsigned pad = 0;
        if (b[GLFW_GAMEPAD_BUTTON_A]) pad |= KEY_A;
        if (b[GLFW_GAMEPAD_BUTTON_B]) pad |= KEY_B;
        if (b[GLFW_GAMEPAD_BUTTON_X]) pad |= KEY_X;
        if (b[GLFW_GAMEPAD_BUTTON_Y]) pad |= KEY_Y;
        if (b[GLFW_GAMEPAD_BUTTON_LEFT_BUMPER]) pad |= KEY_L;
        if (b[GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER]) pad |= KEY_R;
        if (b[GLFW_GAMEPAD_BUTTON_BACK]) pad |= KEY_SELECT;
        if (b[GLFW_GAMEPAD_BUTTON_START]) pad |= KEY_START;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_RIGHT] || st.axes[GLFW_GAMEPAD_AXIS_LEFT_X] > 0.4f) pad |= KEY_RIGHT;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_LEFT] || st.axes[GLFW_GAMEPAD_AXIS_LEFT_X] < -0.4f) pad |= KEY_LEFT;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_UP] || st.axes[GLFW_GAMEPAD_AXIS_LEFT_Y] < -0.4f) pad |= KEY_UP;
        if (b[GLFW_GAMEPAD_BUTTON_DPAD_DOWN] || st.axes[GLFW_GAMEPAD_AXIS_LEFT_Y] > 0.4f) pad |= KEY_DOWN;
        g_keys_new |= pad & ~g_keys;
        g_keys = (g_keys & ~(KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_SELECT | KEY_START |
                             KEY_RIGHT | KEY_LEFT | KEY_UP | KEY_DOWN)) | pad;
        break;
    }
}

int main(void)
{
    if (!glfwInit()) {
        fprintf(stderr, "Worry: cannot start the window system\n");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    GLFWwindow *win = glfwCreateWindow(760, 480, "Worry - desktop core (OpenGL + input)", NULL, NULL);
    if (!win) {
        glfwTerminate();
        fprintf(stderr, "Worry: cannot create the OpenGL window\n");
        return 1;
    }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    glfwSetKeyCallback(win, key_cb);

    while (!glfwWindowShouldClose(win)) {
        poll_gamepad();
        glfwPollEvents();

        int w = 0, h = 0;
        glfwGetFramebufferSize(win, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, 760, 480, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        /* Night sky band, crescent moon and a few stars: Worry's palette. */
        draw_rect(0, 0, 760, 300, 0.03f, 0.07f, 0.14f);
        draw_rect(0, 300, 760, 180, 0.02f, 0.04f, 0.05f);
        draw_rect(596, 58, 46, 46, 0.95f, 0.94f, 0.78f);
        draw_rect(612, 44, 44, 44, 0.03f, 0.07f, 0.14f);
        const float stars[6][2] = {{120, 60}, {240, 110}, {430, 50}, {520, 150}, {660, 210}, {80, 200}};
        for (int i = 0; i < 6; ++i) draw_rect(stars[i][0], stars[i][1], 3, 3, 0.6f, 0.75f, 0.8f);

        /* Input state: pads light up when the matching key or gamepad
         * button is held. Layout matches PLAT_KEY_* from include/platform.h. */
        const float cx = 380.0f, cy = 390.0f;
        draw_pad(cx + 72, cy, KEY_A);
        draw_pad(cx, cy + 72, KEY_B);
        draw_pad(cx, cy - 72, KEY_X);
        draw_pad(cx - 72, cy, KEY_Y);
        draw_pad(cx - 170, cy - 40, KEY_L);
        draw_pad(cx + 170, cy - 40, KEY_R);
        draw_pad(cx - 62, cy + 96, KEY_SELECT);
        draw_pad(cx, cy + 96, KEY_START);
        draw_pad(cx + 130, cy + 80, KEY_UP);
        draw_pad(cx + 130, cy + 136, KEY_DOWN);
        draw_pad(cx + 190, cy + 108, KEY_RIGHT);
        draw_pad(cx + 70, cy + 108, KEY_LEFT);

        glfwSwapBuffers(win);
    }
    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}
