#include "platform.h"
#include "platform.h"

#include <math.h>
#include <poll.h>
#include <stdarg.h>
#include <jansson.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "app.h"
#include "accounts.h"
#include "app_paths.h"
#include "audio_output.h"
#include "i18n.h"
#include "diagnostic.h"
#include "game_art.h"
#include "retro.h"
#include "game_prefs.h"
#include "menu_audio.h"
#include "sfx.h"
#include "shortcut.h"
#include "gallery.h"
#include "queue_eta.h"
#include "queue_alert.h"
#include "regions.h"
#include "report.h"
#include "perf_stats.h"
#include "updater.h"
#include "play_history.h"
#include "screenshot.h"
#include "screens_model.h"
#include "steam_session.h"
#include "zoom_zones.h"
#include "gfn_client.h"
#include "gfn_input.h"
#include "launch_stats.h"
#include "net_memory.h"
#include "http_client.h"
#include "mvd_video.h"
#include "net_worker.h"
#include "nvst_signal.h"
#include "file_worker.h"
#include "mic_capture.h"
#include "phone_keyboard.h"
#include "remote_keyboard.h"
#include "settings.h"
#include "stream_profile.h"
#include "render.h"
#if PLAT_HAS_WIDE_MODE
#include "ui_3ds.h"
#endif
#include "ui.h"
#include "webrtc_transport.h"
#include "xcloud.h"
#include "xcloud_net.h"
#include "xbox_console.h"
#include "steam_link.h"

#define MENU_COMBO_HOLD_MS 800

/* Keep the bounded token/catalog state out of the small 3DSX main stack. */
GfnClient g_client;
NvstSignal g_signal;
static WebRtcTransport g_transport;
static App g_app;
static GfnGame g_current_game;
static bool g_quit;
static const char *g_busy_message;
static bool g_leave_pending;
/* When a launch waiting for a free session slot last went out. */
static u64 g_limit_last_try;
static void show_notice(const char *text);
static void finish_history(void);
static void log_session_end(const char *by);
static void apply_game_options(const GamePrefs *prefs);
static void launch_with_options(const GfnGame *base, unsigned variant);
/* Whose games.json entry the running game's options came from: the library
 * entry, not the store variant launched (launch_with_options). */
static char g_prefs_id[48];
static char g_notice[96];
static u64 g_notice_until;

/* Pointer-mode state: A holds the mouse button, taps on the pad click. */
static bool g_mouse_a_held;
static u64 g_mouse_a_min_release_at;
static bool g_mouse_tap_held;
static u64 g_mouse_tap_release_at;
static bool g_touchpad_active;
static unsigned g_touchpad_start_x, g_touchpad_start_y;
static unsigned g_touchpad_last_x, g_touchpad_last_y;
static u64 g_touchpad_started_at;
static unsigned g_touchpad_travel;
static u64 g_combo_started_at;

/* ---- Services ------------------------------------------------------------ */

static void shutdown_services(void)
{
    mic_capture_stop();
    file_worker_exit();
    phone_keyboard_stop();
    webrtc_transport_close(&g_transport);
    nvst_signal_close(&g_signal);
    diagnostic_log("APP", REPORT_CLEAN_EXIT);
    diagnostic_close();
    http_global_exit();
    plat_services_exit();
}

static bool init_services(char *error, size_t error_size)
{
    if (!plat_services_init(error, error_size)) return false;
    if (!http_global_init()) {
        snprintf(error, error_size, "libcurl global init failed");
        return false;
    }
    return true;
}

static void show_notice(const char *text)
{
    /* What the player was told belongs in the log: reports showed the
     * internals but not the words on screen. Repeats within 10 s skip it. */
    static u64 logged_at;
    const u64 now = plat_time_ms();
    if (strcmp(g_notice, text) || now - logged_at >= 10000) {
        diagnostic_log("UI", "notice: %.90s", text);
        logged_at = now;
    }
    /* The wind chime, in the menus only: never over a game's own sound. */
    if (g_app.view != VIEW_STREAM && strcmp(g_notice, text)) sfx_play(SFX_NOTICE);
    snprintf(g_notice, sizeof(g_notice), "%s", text);
    g_notice_until = now + 4000;
}

/* A job asked for while the worker ran background work (stats upload,
 * update check): it runs as soon as the worker is free. Beta.19 test: the
 * player had to press A two or three times after a game ("Still working on
 * the last request") while the session summary was being sent. */
static struct {
    bool set;
    NetJobKind kind;
    const char *busy;
    char text[80];
    GfnGame game;
    bool has_game;
} g_deferred;

/* An automatic report is uploading (auto_report_tick). */
static bool g_auto_inflight;

static bool background_job(NetJobKind kind)
{
    return kind == NET_JOB_SEND_STATS || kind == NET_JOB_UPDATE_CHECK || kind == NET_JOB_KEEP_LOGIN ||
           kind == NET_JOB_SHORTCUT;
}

/* Hand a blocking call to the network worker; the UI keeps animating. */
static bool submit_job(NetJobKind kind, const char *busy, const char *text, const GfnGame *game)
{
    if (!net_worker_submit(kind, text, game)) {
        const NetJobKind running = net_worker_current_job();
        /* An automatic report is background work too: a manual one waits
         * for it instead of being refused behind a toast Settings never
         * shows. */
        const bool running_background =
            background_job(running) || (running == NET_JOB_SEND_REPORT && g_auto_inflight);
        if (running_background && !background_job(kind) && !g_deferred.set) {
            g_deferred.set = true;
            g_deferred.kind = kind;
            g_deferred.busy = busy;
            snprintf(g_deferred.text, sizeof(g_deferred.text), "%s", text ? text : "");
            g_deferred.has_game = game != NULL;
            if (game) g_deferred.game = *game;
            /* The stats upload retries later; an update check is quick. */
            if (running == NET_JOB_SEND_STATS) net_worker_cancel();
            g_busy_message = busy;
            return true;
        }
        show_notice("Still working on the last request");
        return false;
    }
    g_busy_message = busy;
    return true;
}

static void run_deferred_job(void)
{
    if (!g_deferred.set || net_worker_busy()) return;
    g_deferred.set = false;
    if (net_worker_submit(g_deferred.kind, g_deferred.text, g_deferred.has_game ? &g_deferred.game : NULL))
        g_busy_message = g_deferred.busy;
}

/* When the open question appeared: a press in its first 300 ms is not an
 * answer to it (a test run exited 151 ms after "EXIT WORRY?" opened). */
static u64 g_modal_opened_at;

static void open_modal(AppModal modal, const char *jp, const char *title, const char *text)
{
    g_modal_opened_at = plat_time_ms();
    if (text && text[0]) diagnostic_log("UI", "modal %d %s: %.200s", (int)modal, title, text);
    else diagnostic_log("UI", "modal %d %s", (int)modal, title);
    g_app.modal = modal;
    snprintf(g_app.modal_jp, sizeof(g_app.modal_jp), "%s", jp);
    snprintf(g_app.modal_title, sizeof(g_app.modal_title), "%s", title);
    snprintf(g_app.modal_text, sizeof(g_app.modal_text), "%s", text);
}

/* ---- View model ---------------------------------------------------------- */

static AppView derive_view(void)
{
    if (webrtc_transport_gameplay_ready(&g_transport) && mvd_video_active() &&
        mvd_video_decoded_frames() > g_app.stream_frame_base)
        return VIEW_STREAM;
    if (gfn_session_active(&g_client) || nvst_signal_active(&g_signal) || g_transport.peer)
        return VIEW_SESSION;
    if (g_client.auth_state == GFN_AUTH_WAITING) return VIEW_LOGIN;
    if (g_app.settings_open) return VIEW_SETTINGS;
    if (g_app.hub_open) return VIEW_HUB;
    /* A service not signed in shows its sign-in card in the library. */
    if (g_app.details_open && gfn_has_session(&g_client) && g_app.selected < g_app.list_count)
        return VIEW_DETAILS;
    return VIEW_LIBRARY;
}

static void refresh_device_status(void)
{
    static u64 last;
    const u64 now = plat_time_ms();
    if (last && now - last < 1000) return;
    last = now;
    g_app.wifi_bars = plat_wifi_strength();
    u8 level;
    bool charging;
    plat_battery(&level, &charging);
    g_app.battery_level = level;
    g_app.charging = charging;

    static unsigned last_frames;
    const unsigned frames = render_shown_frames();
    g_app.fps = frames >= last_frames ? frames - last_frames : 0;
    last_frames = frames;

    static unsigned last_resent;
    const unsigned resent = webrtc_transport_resent_packets(&g_transport);
    g_app.resent_per_second = resent >= last_resent ? resent - last_resent : 0;
    last_resent = resent;
    if (g_app.view == VIEW_STREAM && g_perf.active)
        perf_sample(g_transport.rtt_ms, g_app.wifi_bars, g_transport.video_kbps, g_app.fps,
                    g_app.resent_per_second, mvd_video_frames_lost(), g_transport.keyframe_requests,
                    audio_output_concealed());
}

static void keep_selection_visible(void)
{
    if (g_app.selected >= g_app.list_count)
        g_app.selected = g_app.list_count ? g_app.list_count - 1 : 0;
    if (g_app.selected < g_app.list_top) g_app.list_top = g_app.selected;
    if (g_app.selected >= g_app.list_top + LIBRARY_ROWS)
        g_app.list_top = g_app.selected - LIBRARY_ROWS + 1;
}

/* ---- Actions ------------------------------------------------------------- */

static unsigned current_service(void) { return (unsigned)app_service(&g_app); }

static void begin_login(void)
{
    static const char *const busy[SERVICE_COUNT] = {
        "Requesting a sign-in code from NVIDIA...", "Requesting a sign-in code from Microsoft...",
        "Looking for your PC on this Wi-Fi..."
    };
    submit_job(NET_JOB_BEGIN_LOGIN, busy[current_service()], g_app.settings.provider, NULL);
}

/* Steam Link: the PC's address, typed in, for networks where the search
 * broadcast never reaches it (guest Wi-Fi, mesh routers, a firewall). */
static void steam_type_address(void)
{
    char text[20];
    steam_link_typed_address(text, sizeof(text));
    const PlatKeyboard keyboard = {
        i18n_text("Your PC's IPv4 address"), i18n_text("Cancel"), i18n_text("Find PC"), 15, true, false
    };
    if (!plat_keyboard(&keyboard, text, sizeof(text))) return;
    char choice[24];
    snprintf(choice, sizeof(choice), "pc:%s", text);
    submit_job(NET_JOB_BEGIN_LOGIN, "Asking that address for Steam...", choice, NULL);
}

static void load_library(void)
{
    static const char *const busy[SERVICE_COUNT] = {
        "Loading your GeForce NOW library...", "Loading your Xbox cloud games...", "Loading what your PC can stream..."
    };
    g_app.search_text[0] = '\0';
    submit_job(NET_JOB_LOAD_LIBRARY, g_client.library_saved_at ? "Refreshing your library..."
               : busy[current_service()], NULL, NULL);
}

/* Back from a search to the saved library: read from the SD card. */
static void show_saved_library(void)
{
    g_app.search_text[0] = '\0';
    submit_job(NET_JOB_LIBRARY_CACHED, NULL, NULL, NULL);
}

static void search_catalog(void)
{
    char text[sizeof(g_app.search_text)];
    snprintf(text, sizeof(text), "%s", g_app.search_text);
    static const char *const hint[SERVICE_COUNT] = {
        "Search GeForce NOW games", "Search your Xbox cloud games", "Search the games played on your PC"
    };
    const PlatKeyboard keyboard = {
        i18n_text(hint[current_service()]), i18n_text("Cancel"), i18n_text("Search"), 64, false, true
    };
    if (!plat_keyboard(&keyboard, text, sizeof(text))) return;
    snprintf(g_app.search_text, sizeof(g_app.search_text), "%s", text);
    submit_job(NET_JOB_SEARCH, current_service() == SERVICE_GFN ? "Searching the GeForce NOW catalog..."
               : "Searching...", g_app.search_text, NULL);
}

/* Everything a new session of this game needs, before any request. */
static void prepare_game_session(const GfnGame *game)
{
    if (game != &g_current_game) g_current_game = *game;
    snprintf(g_app.game_title, sizeof(g_app.game_title), "%s", g_current_game.title);
    g_app.session_game = &g_current_game;
    snprintf(g_app.game_store, sizeof(g_app.game_store), "%s", g_current_game.store);
    g_app.genshin_session = strstr(g_current_game.title, "Genshin") != NULL;
    g_app.stream_started_at = 0;
    g_app.end_note[0] = '\0';
    g_app.zone_index = -1;
    g_app.sound_muted = false;
    zoom_zones_select(g_current_game.app_id);
    g_app.free_tier_guess = false;
    g_app.reconnect_attempt = 0;
    g_app.controls_open = false;
    g_app.stream_frame_base = mvd_video_decoded_frames();
    settings_apply_picture(&g_app.settings);
    g_app.auto_weak = false;
    g_app.recover_tried = false;
    g_app.setup_retries = 0;
    g_app.end_logged = false;
    if (!g_app.settings.net_weak && net_memory_choppy_here()) {
        stream_profile_set_weak(true);
        g_app.auto_weak = true;
        diagnostic_log("NET", "the last Standard session on this network was choppy: Weak / hotspot for this one");
        show_notice("Choppy here last time: using Weak / hotspot mode");
    }
    diagnostic_log("VIDEO", "launch profile=%s %ux%u@%u initial=%u min=%u max=%u dynamic=%u sharpen=%d",
                   stream_profile_name(), stream_profile_width(), stream_profile_height(), stream_profile_fps(),
                   stream_profile_initial_bitrate(), stream_profile_min_bitrate(),
                   stream_profile_max_bitrate(), stream_profile_dynamic_mode(),
                   stream_profile_sharpen());
    diagnostic_checkpoint();
}

/* Launch records only go out with "Share performance stats" on. */
static const char *launch_share_id(void)
{
    return g_app.settings.share_stats ? g_app.settings.install_id : NULL;
}

/* Set by Play anyway: the next launch skips the paid-membership warning. */
static bool g_paid_confirmed;

static void launch_game(const GfnGame *game)
{
    /* The magnifier starts in the middle unless this game's options say
     * otherwise (apply_game_options). */
    g_app.mag_x = g_app.mag_y = 0.5f;
    snprintf(g_prefs_id, sizeof(g_prefs_id), "%s", game->app_id);
    /* NVIDIA refuses paid-only games on the free tier, and only after the
     * queue: say so first. */
    if (current_service() == SERVICE_GFN && game->needs_paid && !g_paid_confirmed) {
        if (game != &g_current_game) g_current_game = *game;
        char text[sizeof(g_app.modal_text)];
        snprintf(text, sizeof(text), i18n_text("%.50s needs a Performance or Ultimate membership. NVIDIA says this "
                 "account can't play it, so it will likely be refused."), game->title);
        open_modal(MODAL_PAID_ONLY, "有料", "NEEDS A PAID MEMBERSHIP", text);
        diagnostic_log("APP", "paid-only game on this account: %s", game->title);
        return;
    }
    g_paid_confirmed = false;
    static u64 last_launch;
    const u64 now = plat_time_ms();
    /* Only NVIDIA refuses launches that come too fast. */
    if (current_service() == SERVICE_GFN && last_launch && now - last_launch < 8000) {
        show_notice("One moment - launching again too fast makes NVIDIA refuse for a minute");
        return;
    }
    last_launch = now;
    prepare_game_session(game);
    g_app.limit_wait_until = g_app.limit_retry_at = 0;
    g_app.limit_unclosable = g_app.limit_rate = g_app.limit_busy = false;
    launch_begin(false, stream_profile_weak(), g_app.auto_weak);
    static char busy[128];
    if (current_service() == SERVICE_STEAM)
        snprintf(busy, sizeof(busy), i18n_text("Starting %.60s on %.40s..."), game->title, steam_link_host_name());
    else if (current_service() == SERVICE_XBOX)
        snprintf(busy, sizeof(busy), !strcmp(game->store, "Remote Play")
                 ? i18n_text("Connecting to your Xbox console...")
                 : i18n_text("Asking Xbox Cloud Gaming for a console..."));
    else
        snprintf(busy, sizeof(busy), i18n_text("Creating your cloud session..."));
    submit_job(NET_JOB_START_SESSION, busy, NULL, &g_current_game);
    if (g_app.settings.voice_cues) menu_audio_cue(MENU_CUE_ITTERASSHAI);
}

/* Lets go of a mouse button. False when it couldn't be sent and the PC
 * still holds it: the caller tries again. */
static bool mouse_release(bool right)
{
    const bool sent = right ? webrtc_transport_mouse_button_id(&g_transport, STEAM_MOUSE_RIGHT, false)
                            : webrtc_transport_mouse_button(&g_transport, false);
    return sent || !g_transport.peer || !g_transport.input_ready;
}

static void release_stream_input(void)
{
    if (g_mouse_a_held || g_mouse_tap_held) webrtc_transport_mouse_button(&g_transport, false);
    g_mouse_a_held = g_mouse_tap_held = g_touchpad_active = false;
    gfn_input_set_virtual_buttons(0);
    gfn_input_set_suppressed(false);
    g_app.stream_menu = false;
    g_app.keyboard_open = false;
}

static void close_media(void)
{
    release_stream_input();
    webrtc_transport_close(&g_transport);
    if (!net_worker_signal_starting()) nvst_signal_close(&g_signal);
}

static void leave_session(void)
{
    diagnostic_log("APP", "user left the session");
    log_session_end("user");
    g_perf.user_left = true;
    launch_end("cancel", launch_share_id());
    g_app.limit_wait_until = g_app.limit_retry_at = 0;
    close_media();
    /* Already ending it: a second Leave must not cancel that DELETE (beta.21
     * report H4R-NPH: "Session stop network: Cancelled", and the next launch
     * was refused per device). */
    if (net_worker_current_job() == NET_JOB_STOP_SESSION) {
        g_leave_pending = false;
        return;
    }
    /* If the worker is mid-request, cancel it and stop once it is free. */
    if (net_worker_busy()) {
        net_worker_cancel();
        g_leave_pending = true;
        return;
    }
    g_leave_pending = false;
    submit_job(NET_JOB_STOP_SESSION, "Closing the cloud session...", NULL, NULL);
}

static bool session_gone(void)
{
    return g_signal.state == NVST_SIGNAL_ERROR && (g_signal.upgrade_http == 404 || g_signal.upgrade_http == 410);
}

static void fps60_latency_guard(u64 now);

static void retry_session(void)
{
    close_media();
    g_app.stream_frame_base = mvd_video_decoded_frames();
    /* The rig may still be ours even when the signalling says otherwise:
     * ask CloudMatch, which RESUMEs a paused session (OpenNOW desktop's
     * recovery). A failed session starts over. */
    const bool dead = g_client.session_state == GFN_SESSION_ERROR || !g_client.session_id[0];
    if (!dead)
        submit_job(NET_JOB_RECOVER, "Reconnecting to the cloud rig...", NULL, &g_current_game);
    else if (g_current_game.app_id[0]) {
        /* A new session: its play time, summary and history start again.
         * Beta.27 kept the first session's start time, so a relaunched
         * game "ended after 600 s" when it had run for 20. */
        log_session_end(g_app.stream_started_at ? "restart" : "restart-before-stream");
        finish_history();
        if (g_perf.active) perf_end(g_app.settings.install_id);
        g_app.stream_started_at = 0;
        g_app.setup_retries = 0;
        g_app.recover_tried = false;
        g_app.end_logged = false;
        launch_begin(false, stream_profile_weak(), g_app.auto_weak);
        submit_job(NET_JOB_RESTART_SESSION, "Restarting your cloud session...", NULL, &g_current_game);
    }
}

static void apply_session_input(void);
static void open_mapping(const GamePrefs *prefs);

/* Which step of the 3D slider it is on. A step changes only 0.03 past its
 * edge, so a slider resting on an edge does not flicker between two. A level
 * below 0 means there is no step yet. */
static int slider_step(const float *edges, int count, int level)
{
    const float v = plat_input()->slider_3d;
    int next = 0;
    while (next < count && v >= edges[next]) ++next;
    if (next == level || level < 0) return next;
    const float edge = edges[next > level ? next - 1 : next];
    return v > edge - 0.03f && v < edge + 0.03f ? level : next;
}

/* The 3D slider as zoom (Settings > Controls > 3D slider, a player's idea):
 * down is the whole picture, up zooms in three steps around the current
 * zoom centre. */
static void slider_zoom_tick(bool streaming)
{
    static int level = -1;
    if (!streaming || g_app.settings.slider != GFN_SLIDER_ZOOM || !mvd_video_active()) {
        level = -1;
        return;
    }
    static const float edges[3] = { 0.08f, 0.40f, 0.75f };
    const int next = slider_step(edges, 3, level);
    if (next == level) return;
    level = next;
    unsigned x = 50, y = 50;
    mvd_video_zoom_position(&x, &y);
    mvd_video_set_zoom((unsigned)level, x, y);
}

/* The 3D slider as the lower screen's brightness: down is the player's own,
 * up dims it, the very top turns it off. Anything that needs reading or
 * tapping on that screen lights it up again. */
static void slider_light_tick(bool streaming)
{
    static int level = -1;
    static bool refused_logged;
    const bool in_use = g_app.stream_menu || g_app.controls_open || g_app.modal != MODAL_NONE ||
                        g_transport.keyboard_mode;
    if (!streaming || g_app.settings.slider != GFN_SLIDER_LOWER_LIGHT || in_use) {
        level = -1;
        plat_lower_screen_light(100);
        return;
    }
    static const float edges[5] = { 0.08f, 0.30f, 0.52f, 0.74f, 0.93f };
    static const unsigned light[6] = { 100, 65, 40, 22, 8, 0 };
    level = slider_step(edges, 5, level);
    unsigned percent = light[level];
    /* These two show the game there: dim, but never dark. */
    if (percent < 22 && (g_app.picture_view || g_app.magnifier_view)) percent = 22;
    if (!plat_lower_screen_light(percent) && !refused_logged) {
        refused_logged = true;
        diagnostic_log("APP", "lower screen light: the console refused");
    }
}

/* The 3D slider as camera speed (gfn_input.c does the speed). There is nothing
 * to see it by, so the number shows briefly, in tens, when it moves; not for
 * where the slider already was when the game started. */
static void slider_camera_tick(bool streaming)
{
    static unsigned shown;
    if (!streaming || g_app.settings.slider != GFN_SLIDER_CAMERA) {
        shown = 0;
        return;
    }
    const unsigned percent = gfn_input_camera_percent();
    const unsigned rounded = (percent + 5) / 10 * 10;
    if (!shown) {
        shown = rounded;
        return;
    }
    if (rounded == shown || (percent > shown ? percent - shown : shown - percent) < 7) return;
    shown = rounded;
    snprintf(g_notice, sizeof(g_notice), i18n_text("Camera speed %u%%"), rounded);
    g_notice_until = plat_time_ms() + 1500;
}

static void save_settings(void)
{
    /* Mid-game this keeps the game's own camera speeds and button map
     * (the stream menu's layout switch used to drop a game's map). */
    apply_session_input();
    settings_save_async(&g_app.settings);
    if (settings_save_failed()) show_notice("Settings could not be saved to SD");
}

/* ---- Software update ------------------------------------------------------- */

static char g_whats_new_notes[3072];

static void start_update_check(bool quiet)
{
    if (gfn_session_active(&g_client)) return;
    submit_job(NET_JOB_UPDATE_CHECK, quiet ? NULL : "Checking for updates...",
               g_app.settings.update_beta ? "beta" : "stable", NULL);
}

static void open_updates(void)
{
    g_app.update_open = true;
    g_app.notes_scroll = 0;
    const UpdateInfo info = updater_info();
    if (info.state == UPDATE_IDLE || info.state == UPDATE_UP_TO_DATE || info.state == UPDATE_FAILED)
        start_update_check(true);
}

static void handle_updates(u32 down, u32 repeat, AppAction action)
{
    const UpdateInfo info = updater_info();
    const bool working = info.state == UPDATE_CHECKING || info.state == UPDATE_DOWNLOADING ||
                         info.state == UPDATE_VERIFYING || info.state == UPDATE_INSTALLING;
    if (repeat & PLAT_KEY_UP) g_app.notes_scroll = g_app.notes_scroll > 0 ? g_app.notes_scroll - 1 : 0;
    if (repeat & PLAT_KEY_DOWN) ++g_app.notes_scroll;
    /* Never leave mid-install: the page shows its progress to the end. */
    if (((down & PLAT_KEY_B) || action == ACTION_UPDATE_CLOSE) && !working) {
        g_app.update_open = false;
        return;
    }
    if (((down & PLAT_KEY_X) || action == ACTION_UPDATE_LATER) && info.state == UPDATE_AVAILABLE) {
        updater_dismiss();
        g_app.update_open = false;
        show_notice("OK - Worry will remind you when the next version is out");
        return;
    }
    if (!(down & PLAT_KEY_A) && action != ACTION_UPDATE_PRIMARY) return;
    switch (info.state) {
    case UPDATE_AVAILABLE:
        if (gfn_session_active(&g_client)) {
            show_notice("Finish your game first - updates never run during a session");
            break;
        }
        diagnostic_log("UPDATE", "install %s requested", info.latest);
        submit_job(NET_JOB_UPDATE_INSTALL, NULL, NULL, NULL);
        break;
    case UPDATE_INSTALLED:
        /* The CIA relaunches into the new version; a .3dsx is reopened by hand. */
        updater_relaunch();
        g_quit = true;
        break;
    case UPDATE_CHECKING: case UPDATE_DOWNLOADING: case UPDATE_VERIFYING: case UPDATE_INSTALLING:
        break;
    default:
        start_update_check(false);
        break;
    }
}

static void open_settings_section(int section);

/* Closing the cards marks this release's as seen, however far they got. */
static void close_whats_new(void)
{
    g_app.whats_new_open = false;
    if (g_app.whats_new_page >= 0 && strcmp(g_app.settings.news_seen, NEWS_RELEASE)) {
        snprintf(g_app.settings.news_seen, sizeof(g_app.settings.news_seen), "%s", NEWS_RELEASE);
        save_settings();
    }
}

/* Settings, opened on one setting's page. */
static void open_setting(int setting)
{
    g_app.settings_open = true;
    for (int position = 0; position < 256; ++position) {
        if (screens_setting_at(position) != setting) continue;
        open_settings_section(screens_section_of(position));
        g_app.setting_index = position;
        return;
    }
    g_app.settings_section = -1;
}

/* A card's Try it: the theme at once, or its setting, or the tour. */
static void news_try(void)
{
    const NewsCard *card = &NEWS[g_app.whats_new_page];
    switch (card->try_kind) {
    case NEWS_TRY_THEME:
        g_app.settings.theme = UI_THEME_YUKI;
        ui_set_theme(UI_THEME_YUKI);
        save_settings();
        show_notice("Theme: Yuki. Settings > Sound & look > Theme changes it back");
        break;
    case NEWS_TRY_SETTING:
        close_whats_new();
        open_setting(card->setting);
        break;
    case NEWS_TRY_TOUR:
        close_whats_new();
        g_app.guide_page = 0;
        break;
    default: break;
    }
}

static void handle_whats_new(u32 down, u32 repeat, AppAction action)
{
    if (g_app.whats_new_page < 0 || g_app.whats_new_page >= NEWS_COUNT) {
        /* The release notes alone. */
        if (repeat & PLAT_KEY_UP) g_app.notes_scroll = g_app.notes_scroll > 0 ? g_app.notes_scroll - 1 : 0;
        if (repeat & PLAT_KEY_DOWN) ++g_app.notes_scroll;
        if ((down & (PLAT_KEY_A | PLAT_KEY_B | PLAT_KEY_START)) || action == ACTION_WHATS_NEW_CLOSE)
            close_whats_new();
        return;
    }
    if ((down & PLAT_KEY_START) || action == ACTION_WHATS_NEW_CLOSE) {
        close_whats_new();
    } else if ((down & (PLAT_KEY_X | PLAT_KEY_Y)) || action == ACTION_NEWS_TRY) {
        if (NEWS[g_app.whats_new_page].try_kind != NEWS_TRY_NONE) news_try();
    } else if ((down & (PLAT_KEY_A | PLAT_KEY_RIGHT)) || action == ACTION_NEWS_NEXT) {
        if (++g_app.whats_new_page >= NEWS_COUNT) {
            g_app.whats_new_page = NEWS_COUNT - 1;
            close_whats_new();
        }
    } else if ((down & (PLAT_KEY_B | PLAT_KEY_LEFT)) || action == ACTION_NEWS_BACK) {
        if (g_app.whats_new_page > 0) --g_app.whats_new_page;
    }
}

static u64 g_shortcut_launch_at;

/* The Discord invite, once per console: in the library, when nothing else
 * is open (after What's new and the first-run guide). */
static void discord_invite_tick(void)
{
    /* The Discord server is not available yet: no invite card for now. */
    return;
    if (g_app.settings.discord_seen || g_app.discord_open || g_app.view != VIEW_LIBRARY ||
        g_app.modal != MODAL_NONE || g_app.whats_new_open || g_app.guide_page >= 0 || g_app.update_open ||
        g_app.settings_open || g_app.details_open || g_app.busy || g_shortcut_launch_at)
        return;
    g_app.discord_open = true;
    diagnostic_log("UI", "discord invite shown");
}

static void handle_discord(u32 down, AppAction action)
{
    if ((down & (PLAT_KEY_A | PLAT_KEY_B | PLAT_KEY_START)) || action == ACTION_DISCORD_CLOSE) {
        g_app.discord_open = false;
        g_app.settings.discord_seen = true;
        save_settings();
    }
}

/* A background SD write failed (full or locked card, a bad sector): say so,
 * at most once a minute. Settings, history and the one-time Discord invite
 * were lost silently before (a beta.35 tester saw the invite every launch). */
static void sd_write_watch(void)
{
    static unsigned seen;
    static u64 told_at;
    const unsigned failed = file_worker_failed_writes();
    if (failed == seen) return;
    seen = failed;
    const u64 now = plat_time_ms();
    if (told_at && now - told_at < 60000) return;
    told_at = now;
    show_notice("Couldn't save to the SD card: check it isn't full or locked");
}

/* Quiet check from the menus, never during a session; when it finds a new
 * version it also downloads, installs and restarts into it by itself. */
static bool g_auto_update_check;   /* this check was started automatically */
static bool g_auto_update_install; /* an automatic install is running */
static u64 g_auto_update_restart_at;

static void auto_update_check(void)
{
    static u64 started_at;
    if (!started_at) started_at = plat_time_ms();
    /* Installed automatically: restart into the new version after the notice. */
    if (g_auto_update_restart_at && plat_time_ms() >= g_auto_update_restart_at &&
        !net_worker_busy() && !gfn_session_active(&g_client)) {
        g_auto_update_restart_at = 0;
        diagnostic_log("UPDATE", "restarting into the new version");
        updater_relaunch();
        g_quit = true;
        return;
    }
    if (!g_app.settings.auto_update || plat_time_ms() - started_at < 4000) return;
    if (g_app.view != VIEW_LIBRARY && g_app.view != VIEW_HUB) return;
    if (net_worker_busy() || gfn_session_active(&g_client)) return;
    const UpdateInfo info = updater_info();
    if (info.state == UPDATE_IDLE) {
        if (!updater_check_due()) return;
        g_auto_update_check = true;
        start_update_check(true);
        return;
    }
    if (info.state == UPDATE_AVAILABLE && g_auto_update_check) {
        g_auto_update_check = false;
        g_auto_update_install = true;
        g_app.update_open = false;
        diagnostic_log("UPDATE", "automatic install of %s", info.latest);
        submit_job(NET_JOB_UPDATE_INSTALL, "Installing update...", NULL, NULL);
    }
}

static const char *const SERVICE_NAMES[SERVICE_COUNT] = { "GeForce NOW", "Xbox Cloud Gaming", "Steam Link", "Retro" };

/* Entering a service from the hub. Each service keeps its login and library on
 * the SD card, so switching only changes which one is shown. */
static bool switch_service(unsigned service)
{
    if (service >= SERVICE_COUNT) return false;
    if (service == SERVICE_RETRO) {
        char text[sizeof(g_app.modal_text)];
        snprintf(text, sizeof(text),
                 "Nintendo\n"
                 "  Wii U, GameCube, N64, SNES, GBA\n"
                 "Sony\n"
                 "  PlayStation 1, 2, 3\n"
                 "Sega\n"
                 "  Dreamcast, Saturn, Genesis / Mega Drive\n"
                 "\n"
                 "All of these are coming soon.\n"
                 "None of them stream yet.");
        open_modal(MODAL_TIP, "準備中", "RETRO CONSOLES", text);
        return false;
    }
    if (service == current_service()) return true;
    if (gfn_session_active(&g_client) || g_transport.peer ||
        (net_worker_busy() && !background_job(net_worker_current_job()))) {
        show_notice("Finish what's running first, then switch");
        return false;
    }
    g_app.settings.xbox_service = service == SERVICE_XBOX;
    g_app.settings.steam_service = service == SERVICE_STEAM;
    save_settings();
    steam_link_select(g_app.settings.steam_service);
    xcloud_select(g_app.settings.xbox_service);
    g_app.search_text[0] = '\0';
    g_app.selected = g_app.list_top = 0;
    g_app.details_open = false;
    g_app.continue_index = -1;
    /* Quick (the SD card): no busy card, the tab changes at once. */
    submit_job(NET_JOB_SWITCH_SERVICE, NULL, NULL, NULL);
    diagnostic_log("APP", "cloud service %s", SERVICE_NAMES[service]);
    return true;
}

static void change_setting(int direction)
{
    const int index = screens_setting_at(g_app.setting_index);
    if (index == SETTING_ACCOUNT) {
        if (gfn_has_session(&g_client))
            open_modal(MODAL_SIGN_OUT, "サインアウト", "SIGN OUT?", steam_link_selected()
                       ? "This 3DS will forget your PC. Pair it again to stream from it."
                       : xcloud_selected()
                       ? "The saved Microsoft (Xbox) login will be deleted from the SD card. "
                         "Your NVIDIA login stays."
                       : "The saved NVIDIA login will be deleted from the SD card.");
        return;
    }
    if (index == SETTING_ACCOUNTS) {
        AccountStore store;
        accounts_load(&store);
        const int service = g_app.settings.steam_service ? 2 : g_app.settings.xbox_service ? 1 : 0;
        int indices[ACCOUNTS_MAX];
        int n = 0;
        for (int i = 0; i < store.count; ++i)
            if (store.accounts[i].service == service) indices[n++] = i;
        int cur = accounts_active_for(&store, service);
        char name[ACCOUNT_NAME_MAX] = "";
        /* Empty store (or pressing past the last account): create a new one. */
        if (n == 0 || (cur >= 0 && direction > 0)) {
            /* Only create when we are at the last account and moving forward,
             * or when there are no accounts yet. */
            int at_last = (n == 0) ? 1 : 0;
            for (int i = 0; i < n; ++i) if (indices[i] == cur && i == n - 1) at_last = 1;
            if (n == 0 || at_last) {
                const PlatKeyboard keyboard = { "Account name", "Cancel", "Create", ACCOUNT_NAME_MAX - 1, false, true };
                if (plat_keyboard(&keyboard, name, sizeof(name))) {
                    const int idx = accounts_add(&store, name, service);
                    if (idx >= 0) {
                        accounts_set_active(&store, idx);
                        accounts_save(&store);
                        snprintf(g_app.settings.active_account_id, sizeof(g_app.settings.active_account_id), "%s",
                                 store.accounts[idx].id);
                        gfn_set_active_account(g_app.settings.active_account_id);
                        settings_save_async(&g_app.settings);
                    }
                }
                return;
            }
        }
        /* Otherwise cycle to the next account. */
        if (n > 0) {
            int pos = 0;
            for (int i = 0; i < n; ++i) if (indices[i] == cur) { pos = i; break; }
            int next = indices[(pos + (direction < 0 ? n - 1 : 1)) % n];
            accounts_set_active(&store, next);
            accounts_save(&store);
            snprintf(g_app.settings.active_account_id, sizeof(g_app.settings.active_account_id), "%s",
                     store.accounts[next].id);
            gfn_set_active_account(g_app.settings.active_account_id);
            settings_save_async(&g_app.settings);
        }
        return;
    }
    if (index == SETTING_CONNECTION) {
        submit_job(NET_JOB_CONNECTION_TEST, "Checking your connection to NVIDIA...", NULL, NULL);
        return;
    }
    if (index == SETTING_GUIDE) {
        g_app.guide_page = 0;
        return;
    }
    if (index == SETTING_HOME_THEME) {
        submit_job(NET_JOB_HOME_THEME, "Downloading the Worry HOME Menu theme...", NULL, NULL);
        return;
    }
    if (index == SETTING_COMMUNITY) return; /* no Discord QR: the server is not available yet */
    if (index == SETTING_SCREENSHOTS) {
        if (gallery_open()) g_app.gallery_open = true;
        else show_notice("No screenshots yet: in a game, open the stream menu and pick Screenshot");
        return;
    }
    if (index == SETTING_SHARE_STATS) {
        screens_setting_change(&g_app, index, direction);
        if (!g_app.settings.share_stats) {
            file_worker_remove(REPORT_STATS_PENDING_PATH);
            file_worker_remove(LAUNCH_PENDING_PATH);
            report_stats_mark_pending(false);
        }
        diagnostic_log("REPORT", "share stats %s", g_app.settings.share_stats ? "on" : "off");
        return;
    }
    if (index == SETTING_SHARE) {
        screens_setting_change(&g_app, index, direction);
        diagnostic_log("REPORT", "share diagnostics %s", g_app.settings.share_reports == SHARE_YES ? "on" : "off");
        return;
    }
    if (index == SETTING_REPORT) {
        if (!report_available()) {
            show_notice("Diagnostic reports are not available in this build");
            return;
        }
        open_modal(MODAL_SEND_REPORT, "報告", "SEND A REPORT?",
                   "Sends this run's and the last run's diagnostic log, your settings and any recent "
                   "crash dump to Worry's developer. No login or passwords; IP addresses shortened. Kept 30 days.");
        return;
    }
    if (index == SETTING_UPDATES) {
        open_updates();
        return;
    }
    if (index == SETTING_MAPPING) {
        open_mapping(NULL);
        return;
    }
    screens_setting_change(&g_app, index, direction);
    settings_apply_input(&g_app.settings);
    settings_apply_picture(&g_app.settings);
}

/* ---- Voice chat -------------------------------------------------------------- */

/* The mic runs while a game streams with Settings > Microphone on and the
 * session's answer included the mic track; it starts muted (MIC button),
 * and closing the lid mutes it. */
static void mic_tick(bool streaming)
{
    static bool failed_this_game;
    webrtc_transport_set_mic(g_app.settings.mic);
    const bool want = streaming && g_app.settings.mic && g_transport.mic_negotiated &&
                      g_transport.state == WEBRTC_CONNECTED;
    if (!streaming) failed_this_game = false;
    if (want && !mic_capture_running() && !failed_this_game) {
        if (!mic_capture_start()) {
            failed_this_game = true;
            show_notice("The microphone could not start");
        }
    } else if (!want && mic_capture_running()) {
        mic_capture_stop();
    }
    if (g_app.lid_paused && mic_capture_running() && !mic_capture_muted()) mic_capture_set_muted(true);
    g_app.mic_available = mic_capture_running();
}

/* ---- Touch L3 / R3 / PS ----------------------------------------------------- */

/* The touch screen reads two fingers as one point halfway between them, so
 * a finger on L3 and another on R3 shows up in the middle: the stats panel
 * (which is itself an L3 + R3 zone) or, lower down, the PS button. A jump
 * from L3 or R3 into the middle is the second finger arriving; both stay
 * held until the reading lands back on L3 or R3 (one finger lifted). */
static uint16_t stream_touch_buttons(bool touch_down, PlatTouch touch)
{
    static uint16_t last;
    static int last_x;
    static bool both;
    const uint16_t sticks = GFN_PAD_LEFT_THUMB | GFN_PAD_RIGHT_THUMB;
    if (!g_app.touching) {
        last = 0;
        both = false;
        return 0;
    }
    const int x = touch.x;
    uint16_t buttons = screens_stream_held_buttons(&g_app, x, touch.y);
    if (!g_app.look_mode && !touch_down && !g_transport.pointer_mode && !mvd_video_zoomed()) {
        const bool one_stick = buttons == GFN_PAD_LEFT_THUMB || buttons == GFN_PAD_RIGHT_THUMB;
        const bool was_one_stick = last == GFN_PAD_LEFT_THUMB || last == GFN_PAD_RIGHT_THUMB;
        if (both && one_stick) both = false;
        else if (was_one_stick && abs(x - last_x) >= 60 && x >= 68 && x <= 252) both = true;
    }
    if (touch_down) both = false;
    last = buttons;
    last_x = x;
    return both ? sticks : buttons;
}

/* ---- Touch camera ---------------------------------------------------------- */

/* The running game's options (its custom button map survives menu toggles). */
static GamePrefs g_session_prefs;

/* Settings > Controls > Touch camera, or this game's own choice. */
static unsigned touch_camera_mode(void)
{
    const int own = g_session_prefs.touch_camera;
    return own >= 0 && own < 3 ? (unsigned)own : g_app.settings.touch_camera;
}

/* Stick: full push this far from the centre, like the C-Stick's rim
 * (Settings > Controls > Touch C-stick size). */
static float look_radius(void)
{
    static const float RADIUS[3] = { 24.0f, 34.0f, 46.0f };
    return RADIUS[g_app.settings.touch_stick_size < 3 ? g_app.settings.touch_stick_size : 1] * PLAT_TOUCH_SCALE;
}
#define LOOK_RADIUS look_radius()
/* The resistive panel drops a light touch for a frame or two; a finger
 * that comes back within this long, near where it was, never left. */
#define LOOK_GRACE_MS 160
/* One sample this far from the last is panel noise unless the next agrees. */
#define LOOK_JUMP_PX ((int)(60 * PLAT_TOUCH_SCALE))

static struct {
    bool active;
    int last_x, last_y;
    /* Stick mode: the centre, dragged along when pushed past the rim. */
    float cx, cy;
    u64 began_at, last_move_at, lost_at;
    unsigned travel;
    float vx, vy;
    /* The push sent last (kept through a dropped touch). */
    float sx, sy;
    bool jump_pending;
    u64 tap_at;
    int tap_x, tap_y;
} g_look;

static void look_trail_push(int x, int y, u64 now)
{
    const unsigned i = g_app.look_trail_head++ % 10;
    g_app.look_trail_x[i] = x;
    g_app.look_trail_y[i] = y;
    g_app.look_trail_at[i] = now;
}

static void look_release(u64 now)
{
    if (!g_look.active) return;
    g_look.active = false;
    g_look.lost_at = 0;
    g_look.sx = g_look.sy = 0.0f;
    g_app.look_active = false;
    g_app.look_r3 = false;
    g_app.look_amount = 0.0f;
    g_app.look_released_at = now;
    g_app.look_release_x = g_look.last_x;
    g_app.look_release_y = g_look.last_y;
    /* A short touch that barely moved is a tap; two close together hold R3. */
    if (g_look.travel <= 8 && now - g_look.began_at < 250) {
        g_look.tap_at = now;
        g_look.tap_x = g_look.last_x;
        g_look.tap_y = g_look.last_y;
    }
}

static void look_begin(int x, int y, u64 now)
{
    g_look.active = true;
    g_look.last_x = x;
    g_look.last_y = y;
    g_look.cx = (float)x;
    g_look.cy = (float)y;
    g_look.began_at = g_look.last_move_at = now;
    g_look.lost_at = 0;
    g_look.travel = 0;
    g_look.vx = g_look.vy = g_look.sx = g_look.sy = 0.0f;
    g_look.jump_pending = false;
    g_app.look_active = true;
    g_app.look_anchor_x = x;
    g_app.look_anchor_y = y;
    const int tx = x - g_look.tap_x, ty = y - g_look.tap_y;
    g_app.look_r3 = g_look.tap_at && now - g_look.tap_at < 300 && tx * tx + ty * ty < 28 * 28;
    g_look.tap_at = 0;
    look_trail_push(x, y, now);
}

/* The pad as a right stick. Stick mode is a C-Stick under the finger: the
 * push is the distance from where it landed, held for as long as the
 * finger stays there, and it goes through the C-Stick's own deadzone and
 * Camera stick speed. Trackpad mode turns by the finger's speed instead. */
static void look_tick(bool touch_down, bool touching, PlatTouch touch)
{
    const u64 now = plat_time_ms();
    const unsigned mode = g_app.look_mode;
    if (!mode || g_app.stream_menu || g_app.controls_open || g_app.modal != MODAL_NONE) {
        look_release(now);
        gfn_input_set_touch_stick(0.0f, 0.0f);
        gfn_input_set_touch_look(0.0f, 0.0f);
        return;
    }
    const int x = touch.x, y = touch.y;
    g_app.look_radius = LOOK_RADIUS;
    if (g_look.active && !touching) {
        /* Contact lost: hold the push for a moment before letting go. */
        if (!g_look.lost_at) g_look.lost_at = now;
        if (now - g_look.lost_at > LOOK_GRACE_MS) look_release(now);
    } else if (g_look.active && g_look.lost_at) {
        /* Back: the same finger if it is near, else a new touch. */
        const int jx = x - g_look.last_x, jy = y - g_look.last_y;
        g_look.lost_at = 0;
        if (jx * jx + jy * jy > LOOK_JUMP_PX * LOOK_JUMP_PX) look_release(now);
        else g_look.last_move_at = now;
    }
    if (!g_look.active && touching && touch_down && ui_hit(screens_look_pad(), x, y) &&
        !ui_hit(screens_look_r3(), x, y) && !ui_hit(screens_look_hide(), x, y) &&
        !ui_hit(screens_look_both(), x, y) && !(g_app.mic_available && ui_hit(screens_look_mic(), x, y)))
        look_begin(x, y, now);

    if (g_look.active && touching) {
        int dx = x - g_look.last_x, dy = y - g_look.last_y;
        if (dx * dx + dy * dy > LOOK_JUMP_PX * LOOK_JUMP_PX && !g_look.jump_pending) {
            /* A wild sample from a light press: wait for the next one. */
            g_look.jump_pending = true;
            dx = dy = 0;
        } else {
            g_look.jump_pending = false;
        }
        const int fx = g_look.last_x + dx, fy = g_look.last_y + dy;
        if (dx || dy) {
            g_look.travel += (unsigned)(abs(dx) + abs(dy));
            look_trail_push(fx, fy, now);
        }
        if (mode == 1) {
            float ox = (float)fx - g_look.cx, oy = (float)fy - g_look.cy;
            const float d = sqrtf(ox * ox + oy * oy);
            if (d > LOOK_RADIUS) {
                /* Past the rim the centre follows, so turning back is
                 * immediate, like letting a stick spring back. */
                g_look.cx += ox * (1.0f - LOOK_RADIUS / d);
                g_look.cy += oy * (1.0f - LOOK_RADIUS / d);
                ox = (float)fx - g_look.cx;
                oy = (float)fy - g_look.cy;
            }
            g_look.sx = ox / LOOK_RADIUS;
            g_look.sy = -oy / LOOK_RADIUS;
            g_app.look_anchor_x = (int)(g_look.cx + 0.5f);
            g_app.look_anchor_y = (int)(g_look.cy + 0.5f);
        } else {
            /* The panel reports less often than this loop runs, so speed is
             * measured between real moves. Full push at 260 px a second. */
            if (dx || dy) {
                u64 dt = now - g_look.last_move_at;
                if (dt < 8) dt = 8;
                if (dt > 100) dt = 100;
                const float full = 260.0f * PLAT_TOUCH_SCALE;
                g_look.vx += ((float)dx * 1000.0f / (float)dt / full - g_look.vx) * 0.6f;
                g_look.vy += (-(float)dy * 1000.0f / (float)dt / full - g_look.vy) * 0.6f;
                g_look.last_move_at = now;
            } else if (now - g_look.last_move_at > 40) {
                g_look.vx *= 0.6f;
                g_look.vy *= 0.6f;
            }
            g_look.sx = g_look.vx;
            g_look.sy = g_look.vy;
        }
        g_look.last_x = fx;
        g_look.last_y = fy;
    } else if (g_look.active && mode != 1) {
        /* Trackpad through a dropped touch: ease off. */
        g_look.sx *= 0.6f;
        g_look.sy *= 0.6f;
    }
    g_app.look_x = g_look.last_x;
    g_app.look_y = g_look.last_y;

    float sx = g_look.active ? g_look.sx : 0.0f, sy = g_look.active ? g_look.sy : 0.0f;
    const float magnitude = sqrtf(sx * sx + sy * sy);
    if (mode == 1) {
        g_app.look_amount = magnitude > 1.0f ? 1.0f : magnitude;
        gfn_input_set_touch_stick(sx, sy);
        gfn_input_set_touch_look(0.0f, 0.0f);
        return;
    }
    /* Trackpad: a small dead spot, then a floor over the game's own stick
     * deadzone so slow drags still turn. */
    if (magnitude < 0.04f) {
        sx = sy = 0.0f;
        g_app.look_amount = 0.0f;
    } else {
        const float amount = 0.12f + 0.88f * (magnitude > 1.0f ? 1.0f : magnitude);
        sx = sx / magnitude * amount;
        sy = sy / magnitude * amount;
        g_app.look_amount = amount;
    }
    gfn_input_set_touch_stick(0.0f, 0.0f);
    gfn_input_set_touch_look(sx, sy);
}

/* ---- Pointer mode -------------------------------------------------------- */

static void touchpad_begin(unsigned x, unsigned y)
{
    g_touchpad_active = true;
    g_touchpad_start_x = g_touchpad_last_x = x;
    g_touchpad_start_y = g_touchpad_last_y = y;
    g_touchpad_started_at = plat_time_ms();
    g_touchpad_travel = 0;
}

static void touchpad_move(unsigned x, unsigned y)
{
    if (!g_touchpad_active) return;
    const int dx = (int)x - (int)g_touchpad_last_x;
    const int dy = (int)y - (int)g_touchpad_last_y;
    g_touchpad_last_x = x;
    g_touchpad_last_y = y;
    g_touchpad_travel += (unsigned)abs(dx) + (unsigned)abs(dy);
    const int from_start = abs((int)x - (int)g_touchpad_start_x) +
                           abs((int)y - (int)g_touchpad_start_y);
    if (from_start <= 4 || (!dx && !dy)) return;
    const unsigned width = g_transport.video_source_width ? g_transport.video_source_width : 960;
    const unsigned height = g_transport.video_source_height ? g_transport.video_source_height : 544;
    /* Across the touch screen is across the game (the 3DS pad is its
     * width and four fifths of its height). */
    webrtc_transport_mouse_move(&g_transport, (int16_t)(dx * (int)width / PLAT_TOUCH_WIDTH),
                                (int16_t)(dy * (int)height * 5 / (PLAT_TOUCH_HEIGHT * 4)));
}

static void touchpad_end(void)
{
    if (!g_touchpad_active) return;
    g_touchpad_active = false;
    if (g_touchpad_travel > 6 || plat_time_ms() - g_touchpad_started_at > 450 ||
        g_mouse_a_held || g_mouse_tap_held || !g_transport.pointer_mode ||
        !g_transport.input_ready)
        return;
    if (webrtc_transport_mouse_button(&g_transport, true)) {
        g_mouse_tap_held = true;

/* tail omitted: this is a truncated copy for the compile check only; the real file in the repo is unchanged. */
