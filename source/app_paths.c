#include "app_paths.h"

#include <stdio.h>
#include <sys/stat.h>

static void migrate_from(const char *legacy_dir)
{
    static const char *const files[] = { "gfn-session.json", "device-id.txt", "settings.json",
                                        "xcloud-login.json", "steam-link.json" };
    mkdir(APP_ROOT_DIR, 0777);
    mkdir(APP_DATA_DIR, 0777);
    for (unsigned i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        char from[128], to[128];
        struct stat info;
        snprintf(from, sizeof(from), "%s/%s", legacy_dir, files[i]);
        snprintf(to, sizeof(to), "%s/%s", APP_DATA_DIR, files[i]);
        if (stat(to, &info) == 0 || stat(from, &info) != 0) continue;
        rename(from, to);
    }
}

void app_paths_migrate(void)
{
    migrate_from(APP_LEGACY_DATA_DIR);
    migrate_from(APP_LEGACY_DATA_DIR2);
    migrate_from(APP_LEGACY_DATA_DIR3);
}
