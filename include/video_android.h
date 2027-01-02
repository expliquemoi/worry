#pragma once

/* The Android side of mvd_video.h: decoded frames go straight to an
 * ANativeWindow (a SurfaceView's Surface) through MediaCodec. The JNI layer
 * attaches the Surface and the stream client feeds H.264 access units. */

#include <stdbool.h>
#include <stddef.h>

struct ANativeWindow;

/* Sets the Surface decoded frames are rendered to; NULL detaches it. The
 * caller keeps the window alive while it is attached (ANativeWindow_release
 * only after mvd_video_close). */
void video_android_attach_window(struct ANativeWindow *window);

/* SPS and PPS from the stream (Annex-B, start code included). The decoder
 * uses them as csd-0 / csd-1; in-band ones work too. */
void video_android_set_parameter_sets(const unsigned char *sps, size_t sps_size,
                                      const unsigned char *pps, size_t pps_size);
