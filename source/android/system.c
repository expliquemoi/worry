#include "platform.h"
#include "app_paths.h"
#include "android_app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>

/* Android's system side of platform.h: services (the data folder), battery,
 * Wi-Fi state and the main-loop flag driven by the Activity's lifecycle. */

static volatile bool g_activity_alive = true;

void android_system_activity(bool alive) { g_activity_alive = alive; }

bool plat_services_init(char *error, size_t error_size)
{
    /* The app's private files folder exists; make Worry's own folder. */
    if (mkdir(APP_ROOT_DIR, 0700) != 0) { /* already there */ }
    if (mkdir(APP_DATA_DIR, 0700) != 0) {
        struct stat info;
        if (stat(APP_DATA_DIR, &info) != 0 || !S_ISDIR(info.st_mode)) {
            snprintf(error, error_size, "Could not create %s", APP_DATA_DIR);
            return false;
        }
    }
    g_activity_alive = true;
    return true;
}

void plat_services_exit(void) {}

/* Every phone has the hardware decoder. */
bool plat_model_supported(void) { return true; }
void plat_full_speed(void) {}

bool plat_main_loop(void) { return g_activity_alive; }
void plat_allow_sleep(bool allowed) { (void)allowed; }
void plat_on_system_event(void (*handler)(PlatSystemEvent event)) { (void)handler; }

void plat_battery(u8 *level, bool *charging)
{
    unsigned percent = 100, status = 0;
    FILE *file = fopen("/sys/class/power_supply/battery/capacity", "r");
    if (file) {
        if (fscanf(file, "%u", &percent) != 1) percent = 100;
        fclose(file);
    }
    file = fopen("/sys/class/power_supply/battery/status", "r");
    if (file) {
        char text[32] = "";
        if (fgets(text, sizeof(text), file)) status = strstr(text, "Charging") != NULL;
        fclose(file);
    }
    /* The 3DS's five steps: 0 empty ... 5 full. */
    if (level) *level = percent >= 90 ? 5 : (u8)(percent / 18);
    if (charging) *charging = status != 0;
}

bool plat_wifi_connected(void) { return plat_wifi_strength() > 0; }

/* Android has no background Wi-Fi scans that drop packets. */
void plat_wifi_exclusive(bool on) { (void)on; }

u32 plat_device_memory_free(void)
{
    struct sysinfo info;
    if (sysinfo(&info) != 0) return 512u * 1024 * 1024;
    return (u32)((u64)info.freeram * (u64)info.mem_unit);
}

/* No notification light, lid or separate screen backlights on a phone. */
void plat_notify_light(u32 color) { (void)color; }
bool plat_lid_closed(void) { return false; }
void plat_screens_on(bool on) { (void)on; }
bool plat_lower_screen_light(unsigned percent) { (void)percent; return true; }
