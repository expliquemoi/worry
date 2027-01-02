#include "webrtc_transport.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Windows network stand-in for source/webrtc_transport.c (libpeer is POSIX
 * only today). The menus, sound and input work; a stream cannot start, so
 * the shared app reports the network part as unavailable. */

void webrtc_transport_lock(void) {}
void webrtc_transport_unlock(void) {}
void webrtc_transport_wait(WebRtcTransport *transport, int timeout_ms)
{
    (void)transport;
    (void)timeout_ms;
}
void webrtc_transport_pause(bool paused) { (void)paused; }

void webrtc_transport_init(WebRtcTransport *transport)
{
    if (!transport) return;
    memset(transport, 0, sizeof(*transport));
    transport->state = WEBRTC_IDLE;
    transport->media_port = -1;
    transport->remote_candidate_port = -1;
    transport->rtt_ms = -1;
    snprintf(transport->status, sizeof(transport->status), "Windows: streaming is not available in this build");
}

bool webrtc_transport_start(WebRtcTransport *transport, struct NvstSignal *signal,
                            const char *media_ip, int media_port)
{
    (void)transport;
    (void)signal;
    (void)media_ip;
    (void)media_port;
    return false;
}

void webrtc_transport_tick(WebRtcTransport *transport, struct NvstSignal *signal)
{
    (void)transport;
    (void)signal;
}

void webrtc_transport_close(WebRtcTransport *transport)
{
    if (transport) {
        transport->state = WEBRTC_IDLE;
        transport->peer = NULL;
        transport->data_open = false;
        transport->input_ready = false;
    }
}

bool webrtc_transport_gameplay_ready(const WebRtcTransport *transport)
{
    (void)transport;
    return false;
}

int webrtc_transport_socket(const WebRtcTransport *transport)
{
    (void)transport;
    return -1;
}

unsigned webrtc_transport_resent_packets(const WebRtcTransport *transport)
{
    (void)transport;
    return 0;
}

void webrtc_transport_set_pointer_mode(WebRtcTransport *transport, bool enabled)
{
    if (transport) transport->pointer_mode = enabled;
}

int webrtc_transport_steam_quit_game(WebRtcTransport *transport)
{
    (void)transport;
    return -1;
}

int webrtc_transport_steam_activity(WebRtcTransport *transport)
{
    (void)transport;
    return 0;
}

bool webrtc_transport_mouse_move(WebRtcTransport *transport, int16_t dx, int16_t dy)
{
    (void)transport;
    (void)dx;
    (void)dy;
    return false;
}

bool webrtc_transport_mouse_button(WebRtcTransport *transport, bool pressed)
{
    (void)transport;
    (void)pressed;
    return false;
}

bool webrtc_transport_mouse_to(WebRtcTransport *transport, float x, float y)
{
    (void)transport;
    (void)x;
    (void)y;
    return false;
}

bool webrtc_transport_mouse_button_id(WebRtcTransport *transport, unsigned button, bool pressed)
{
    (void)transport;
    (void)button;
    (void)pressed;
    return false;
}

bool webrtc_transport_mouse_wheel(WebRtcTransport *transport, bool up)
{
    (void)transport;
    (void)up;
    return false;
}

void webrtc_transport_set_mic(bool wanted) { (void)wanted; }

bool webrtc_transport_send_mic(const uint8_t *opus, size_t size)
{
    (void)opus;
    (void)size;
    return false;
}

bool webrtc_transport_send_key(WebRtcTransport *transport, uint16_t keycode,
                               uint16_t scancode, uint16_t modifiers)
{
    (void)transport;
    (void)keycode;
    (void)scancode;
    (void)modifiers;
    return false;
}

void *webrtc_transport_xcloud_offer(char **offer, const char *stun_url)
{
    (void)stun_url;
    if (offer) *offer = NULL;
    return NULL;
}

void webrtc_transport_discard_peer(void *peer) { (void)peer; }

/* Data-channel helpers called directly by source/xcloud_stream.c. */
int peer_connection_create_datachannel_sid(void *pc, int channel_type, uint16_t priority,
                                           uint32_t reliability_parameter, char *label,
                                           char *protocol, uint16_t sid)
{
    (void)pc;
    (void)channel_type;
    (void)priority;
    (void)reliability_parameter;
    (void)label;
    (void)protocol;
    (void)sid;
    return -1;
}

int peer_connection_datachannel_send_binary_sid(void *pc, char *message, size_t len, uint16_t sid)
{
    (void)pc;
    (void)message;
    (void)len;
    (void)sid;
    return -1;
}

int peer_connection_datachannel_send_binary_lossy_sid(void *pc, char *message, size_t len, uint16_t sid)
{
    (void)pc;
    (void)message;
    (void)len;
    (void)sid;
    return -1;
}

int peer_connection_datachannel_send_string_sid(void *pc, char *message, size_t len, uint16_t sid)
{
    (void)pc;
    (void)message;
    (void)len;
    (void)sid;
    return -1;
}
