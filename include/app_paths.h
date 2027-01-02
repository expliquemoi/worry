#pragma once

#define APP_NAME "Worry"
#define APP_BUILD "160"
/* Set by the Makefile from VERSION_MAJOR / MINOR / MICRO / SUFFIX. */
#ifndef APP_VERSION
#define APP_VERSION "0.0.0-dev"
#endif
/* GitHub repository that releases (and updates) come from. */
#define APP_REPOSITORY "expliquemoi/worry"
/* Where Worry keeps its files, and the folder that holds that one. */
#if defined(__vita__)
#define APP_ROOT_DIR "ux0:data"
#define APP_DATA_DIR "ux0:data/worry"
#elif defined(__ANDROID__)
/* The app's private files folder (Context.getFilesDir()). */
#define APP_ROOT_DIR "/data/data/dev.projetdev.app/files"
#define APP_DATA_DIR APP_ROOT_DIR "/worry"
#else
#define APP_ROOT_DIR "sdmc:/3ds"
#define APP_DATA_DIR "sdmc:/3ds/worry"
#endif
/* Opt-in diagnostic reports go here (server/report-worker). A URL containing
 * "CHANGE-ME" disables the feature (for forks without a service). */
#define REPORT_BASE "https://projet-dev-reports.workers.dev"
#define REPORT_URL REPORT_BASE "/report"
#define STATS_URL REPORT_BASE "/stats"
#define LAUNCHES_URL REPORT_BASE "/launches"
/* The project was called Worry before it was renamed to Projet Dev, then Worry. */
#define APP_LEGACY_DATA_DIR APP_ROOT_DIR "/kasumi"
/* Also migrate from the older OpenNOW-3DS and Projet Dev names. */
#define APP_LEGACY_DATA_DIR2 APP_ROOT_DIR "/opennow-3ds"
#define APP_LEGACY_DATA_DIR3 APP_ROOT_DIR "/projetdev"

/* Create the data folder and move a saved login, device ID and settings
 * over from the legacy folder on first launch after the rename. */
void app_paths_migrate(void);
