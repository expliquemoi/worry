#include "desktop.h"

#include <GLFW/glfw3.h>
#include <stdio.h>

/* The GLFW/OpenGL window that hosts Worry's 960x544 menu picture. */

static GLFWwindow *g_window;

GLFWwindow *desktop_window(void) { return g_window; }

bool desktop_window_init(void)
{
    if (g_window) return true;
    if (!glfwInit()) {
        fprintf(stderr, "Worry: cannot start the window system\n");
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    g_window = glfwCreateWindow(960, 544, "Worry", NULL, NULL);
    if (!g_window) {
        fprintf(stderr, "Worry: cannot create the OpenGL window\n");
        glfwTerminate();
        return false;
    }
    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);
    desktop_input_install();
    return true;
}

void desktop_window_shutdown(void)
{
    if (g_window) {
        glfwDestroyWindow(g_window);
        g_window = NULL;
        glfwTerminate();
    }
}

bool desktop_window_alive(void)
{
    return g_window && !glfwWindowShouldClose(g_window);
}
