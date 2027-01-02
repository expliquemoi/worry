#include "package.h"
#include "app_paths.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>

/* Worry on Android is an APK. The updater saves the checked download in
 * Worry's data folder; the player installs it from there. */
#define PACKAGE_PATH APP_DATA_DIR "/Worry-Android.apk"

void package_init(const char *self_path) { (void)self_path; }
const char *package_file(void) { return "Worry-Android.apk"; }
const char *package_kind(void) { return "apk"; }
const char *package_label(void) { return "APK"; }

uint64_t package_space_free(void)
{
    struct statvfs info;
    if (statvfs(APP_DATA_DIR, &info) != 0) return UINT64_MAX;
    return (uint64_t)info.f_bavail * (uint64_t)info.f_frsize;
}

static PackageResult failed(char *error, size_t error_size, const char *format, ...)
    __attribute__((format(printf, 3, 4)));
static PackageResult failed(char *error, size_t error_size, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(error, error_size, format, args);
    va_end(args);
    return PACKAGE_FAILED;
}

PackageResult package_install(const unsigned char *data, size_t size, void (*progress)(unsigned permille),
                              char *error, size_t error_size)
{
    mkdir(APP_DATA_DIR, 0700);
    FILE *f = fopen(PACKAGE_PATH ".part", "wb");
    if (!f) return failed(error, error_size, "Could not write %s", PACKAGE_PATH);
    const bool written = fwrite(data, 1, size, f) == size;
    fclose(f);
    if (!written) {
        remove(PACKAGE_PATH ".part");
        return failed(error, error_size, "Storage write failed");
    }
    remove(PACKAGE_PATH);
    if (rename(PACKAGE_PATH ".part", PACKAGE_PATH) != 0)
        return failed(error, error_size, "Could not save %s", PACKAGE_PATH);
    progress(1000);
    /* Not installed yet: the message says where the APK is. */
    return failed(error, error_size, "Saved %s: install it from your file manager", PACKAGE_PATH);
}

bool package_can_relaunch(void) { return false; }
void package_relaunch(void) {}
