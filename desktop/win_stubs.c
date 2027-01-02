#include "net_probe.h"
#include "phone_keyboard.h"
#include "xcloud_stream.h"

#include <stddef.h>

/* Windows stand-ins for modules that use POSIX sockets directly:
 * source/net_probe.c, source/phone_keyboard.c and source/xcloud_stream.c.
 * They report "not available" so the menus keep working. */

bool probe_init(void) { return false; }
bool probe_start(void) { return false; }
void probe_stop(void) {}
bool probe_is_running(void) { return false; }
void probe_poll(void) {}
void probe_print_status(void) {}
void probe_exit(void) {}

bool phone_keyboard_start(void) { return false; }
void phone_keyboard_stop(void) {}
bool phone_keyboard_running(void) { return false; }
void phone_keyboard_tick(WebRtcTransport *transport) { (void)transport; }
const char *phone_keyboard_url(void) { return ""; }
int phone_keyboard_qr(const unsigned char **modules)
{
    if (modules) *modules = NULL;
    return 0;
}
bool phone_keyboard_connected(void) { return false; }

void xcloud_stream_reset(void) {}
void xcloud_stream_note_frame(uint32_t rtp_timestamp) { (void)rtp_timestamp; }
void xcloud_stream_on_data(WebRtcTransport *t, const char *data, size_t length, uint16_t sid)
{
    (void)t;
    (void)data;
    (void)length;
    (void)sid;
}
void xcloud_stream_tick(WebRtcTransport *t, void *peer)
{
    (void)t;
    (void)peer;
}
void xcloud_stream_release_input(void *peer) { (void)peer; }
bool xcloud_stream_request_keyframe(void *peer)
{
    (void)peer;
    return false;
}
