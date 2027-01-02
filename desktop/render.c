#include "render.h"
#include "desktop.h"
#include "ui.h"
#include "ui_android.h"
#include "ui_vita.h"

#include <GLFW/glfw3.h>
#include <math.h>
#include <string.h>

/* The desktop screen: the shared menus draw into the 960x544 software
 * framebuffer (source/android/ui.c), which is uploaded to an OpenGL texture
 * and shown in the window. */

static GLuint g_texture;
static unsigned g_shown_frames;
static bool g_screenshot_requested;
static const char *g_notice;
static UiRect g_video_rect;

UiRect render_video_rect(void) { return g_video_rect; }

void desktop_present_framebuffer(const u32 *pixels, int width, int height)
{
    GLFWwindow *win = desktop_window();
    if (!win || !pixels || width <= 0 || height <= 0) return;
    glfwMakeContextCurrent(win);
    if (!g_texture) {
        glGenTextures(1, &g_texture);
        glBindTexture(GL_TEXTURE_2D, g_texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glBindTexture(GL_TEXTURE_2D, g_texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    int fbw = 0, fbh = 0;
    glfwGetFramebufferSize(win, &fbw, &fbh);
    if (fbw <= 0 || fbh <= 0) return;
    glViewport(0, 0, fbw, fbh);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    /* Keep the 960:544 picture's proportions in the window. */
    float vw = (float)fbw, vh = (float)fbh;
    const float want = (float)width / (float)height;
    if (vw / vh > want) vw = vh * want;
    else vh = vw / want;
    const float vx = ((float)fbw - vw) * 0.5f, vy = ((float)fbh - vh) * 0.5f;

    glEnable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)fbw, 0.0, (double)fbh, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(vx, vy);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(vx + vw, vy);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(vx + vw, vy + vh);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(vx, vy + vh);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glfwSwapBuffers(win);
}

void android_present_framebuffer(const u32 *pixels, int width, int height)
{
    desktop_present_framebuffer(pixels, width, height);
}

void render(const App *app, bool draw_ui)
{
    (void)draw_ui;
    ui_frame_begin();
    screens_draw_top(app);
    ui_screen();
    ui_frame_finish();
    ui_frame_end();
    ++g_shown_frames;
}

PlatTouch render_map_touch(PlatTouch touch) { return touch; }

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
