#include "app_paths.h"

#include <stdio.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

static void make_dir(const char *path)
{
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
}

static void migrate_from(const char *legacy_dir)
{
    static const char *const files[] = { "gfn-session.json", "device-id.txt", "settings.json",
                                        "xcloud-login.json", "steam-link.json" };
    make_dir(APP_ROOT_DIR);
    make_dir(APP_DATA_DIR);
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
