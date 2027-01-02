#include "desktop.h"

#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#endif

/* Desktop entry: move to the user's home folder so the relative Worry data
 * folder lands where the user can write, then run the shared app. The shared
 * main() is compiled as worry_app_main (see CMakeLists.txt). */
extern int worry_app_main(int argc, char **argv);

int main(int argc, char **argv)
{
#ifdef _WIN32
    const char *home = getenv("USERPROFILE");
    if (!home) home = getenv("HOME");
#else
    const char *home = getenv("HOME");
#endif
    if (home && home[0] && chdir(home) != 0) {
        /* Keep the current folder if home is not usable. */
    }
    return worry_app_main(argc, argv);
}
