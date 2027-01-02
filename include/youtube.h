#pragma once

/* YouTube streaming module for Worry.
 *
 * Goal: play YouTube videos at good quality, like the YouTube app on Switch
 * (up to 1080p/1440p where the network and decoder allow it).
 *
 * Strategy: resolve the video's best combined (audio+video) stream URL with a
 * free extractor (yt-dlp style DASH/HLS extraction over HTTPS), then feed it
 * to the existing H.264/WebRTC-free HTTP + MVD decode path. No paid API key.
 * Falls back to lower resolutions when 1440p is not available. */

#include <stdbool.h>
#include <stddef.h>

void youtube_select(bool on);
bool youtube_selected(void);
bool youtube_load_login(void *client);
bool youtube_begin_login(void *client);
void youtube_sign_out(void);
bool youtube_available(void);

/* Resolve a video id to its best stream URL and reported resolution.
 * Returns false when extraction fails. */
bool youtube_resolve_stream(const char *video_id, char *out_url, size_t size,
                            unsigned *width, unsigned *height);
