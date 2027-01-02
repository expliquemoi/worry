#pragma once

#define APP_NAME "Worry"
#define APP_BUILD "160"
#ifndef APP_VERSION
#define APP_VERSION "0.0.0-dev"
#endif
#define APP_REPOSITORY "expliquemoi/worry"
#if defined(__vita__)
#define APP_ROOT_DIR "ux0:data"
#define APP_DATA_DIR "ux0:data/worry"
#elif defined(__ANDROID__)
#define APP_ROOT_DIR "/data/data/dev.projetdev.app/files"
#define APP_DATA_DIR APP_ROOT_DIR "/worry"
#elif defined(WORRY_DESKTOP)
/* The desktop app changes to the user's home folder at startup. */
#define APP_ROOT_DIR "."
#define APP_DATA_DIR "./Worry"
#else
#define APP_ROOT_DIR "sdmc:/3ds"
#define APP_DATA_DIR "sdmc:/3ds/worry"
#endif
#define REPORT_BASE "https://projet-dev-reports.workers.dev"
#define REPORT_URL REPORT_BASE "/report"
#define STATS_URL REPORT_BASE "/stats"
#define LAUNCHES_URL REPORT_BASE "/launches"
#define APP_LEGACY_DATA_DIR APP_ROOT_DIR "/kasumi"
#define APP_LEGACY_DATA_DIR2 APP_ROOT_DIR "/opennow-3ds"
#define APP_LEGACY_DATA_DIR3 APP_ROOT_DIR "/projetdev"
void app_paths_migrate(void);
