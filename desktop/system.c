#include "platform.h"
#include "app_paths.h"
#include "desktop.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/* Desktop system side: the data folder, battery/Wi-Fi readouts and the
 * GLFW window that hosts the shared menus and the sound. */

bool plat_services_init(char *error, size_t error_size)
{
    if (mkdir(APP_ROOT_DIR, 0700) != 0) { /* already there */ }
    if (mkdir(APP_DATA_DIR, 0700) != 0) {
        struct stat info;
        if (stat(APP_DATA_DIR, &info) != 0 || !S_ISDIR(info.st_mode)) {
            snprintf(error, error_size, "Could not create %s", APP_DATA_DIR);
            return false;
        }
    }
    if (!desktop_window_init()) {
        snprintf(error, error_size, "Could not open the OpenGL window");
        return false;
    }
    return true;
}

void plat_services_exit(void) { desktop_window_shutdown(); }

bool plat_model_supported(void) { return true; }
void plat_full_speed(void) {}
bool plat_main_loop(void) { return desktop_window_alive(); }
void plat_allow_sleep(bool allowed) { (void)allowed; }
void plat_on_system_event(void (*handler)(PlatSystemEvent event)) { (void)handler; }

void plat_battery(u8 *level, bool *charging)
{
    if (level) *level = 4;
    if (charging) *charging = true;
}

bool plat_wifi_connected(void) { return plat_wifi_strength() > 0; }
void plat_wifi_exclusive(bool on) { (void)on; }
u32 plat_device_memory_free(void) { return 1024u * 1024u * 1024u; }
void plat_notify_light(u32 color) { (void)color; }
bool plat_lid_closed(void) { return false; }
void plat_screens_on(bool on) { (void)on; }
bool plat_lower_screen_light(unsigned percent) { (void)percent; return true; }
