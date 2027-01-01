#include "app.h"
#include "retro.h"
#include "screens_model.h"
#include "platform.h"
#include "ui_3ds.h"
#include "app_paths.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "audio_output.h"
#include "game_art.h"
#include "i18n.h"
#include "mic_capture.h"
#include "game_prefs.h"
#include "shortcut.h"
#include "gallery.h"
#include "http_client.h"
#include "menu_audio.h"
#include "updater.h"
#include "mvd_video.h"
#include "play_history.h"
#include "zoom_zones.h"
#include "remote_keyboard.h"
#include "stream_profile.h"
#include "regions.h"
#include "report.h"
#include "steam_link.h"
#include "xbox_console.h"
#include "xcloud_net.h"

/* tail omitted: partial copy for compile check only */
