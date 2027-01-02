#include "package.h"
#include "app_paths.h"

#include <stdio.h>

/* Updates are not wired for the desktop app yet: the updater only records
 * the download and says where it went. */

void package_init(const char *self_path) { (void)self_path; }
const char *package_file(void) { return "Worry-update"; }
const char *package_kind(void) { return "app"; }
const char *package_label(void) { return "APP"; }
uint64_t package_space_free(void) { return UINT64_MAX; }

PackageResult package_install(const unsigned char *data, size_t size, void (*progress)(unsigned permille),
                              char *error, size_t error_size)
{
    (void)data;
    (void)size;
    (void)progress;
    snprintf(error, error_size, "In-place updates are not available in the desktop preview yet");
    return PACKAGE_FAILED;
}

bool package_can_relaunch(void) { return false; }
void package_relaunch(void) {}
