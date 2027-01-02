#include "mvd_video.h"
#include "platform.h"

#include <string.h>

/* Desktop video output is not wired yet: the stream never starts, so this
 * stand-in only reports an inactive decoder to the shared code. */

bool mvd_video_init(unsigned input_width, unsigned input_height)
{
    (void)input_width;
    (void)input_height;
    return false;
}
void mvd_video_set_hd_mode(int mode) { (void)mode; }
void mvd_video_set_big_work(bool big) { (void)big; }
bool mvd_video_failed(void) { return false; }
bool mvd_video_hd(void) { return false; }
bool mvd_video_wide(void) { return false; }
void mvd_video_wide_size(unsigned *width, unsigned *height) { *width = 0; *height = 0; }
void mvd_video_set_visible(unsigned width, unsigned height) { (void)width; (void)height; }
const void *mvd_video_take_gpu_frame(void) { return NULL; }
void mvd_video_release_gpu_frame(void) {}
unsigned mvd_video_ready_frames(void) { return 0; }
void mvd_video_skip_oldest_frame(void) {}
size_t mvd_video_ready_frame_bytes(unsigned index) { (void)index; return 0; }
unsigned mvd_video_ready_frame_age_us(unsigned index) { (void)index; return 0; }
void mvd_video_hd_skip_one(void) {}
bool mvd_video_hd_halving(void) { return false; }
void mvd_video_skip_ready_frame(unsigned index) { (void)index; }
void mvd_video_resync(void) {}
bool mvd_video_take_resync_request(void) { return false; }
unsigned mvd_video_drop_backlog(void) { return 0; }
bool mvd_video_submit(const unsigned char *annex_b, size_t size) { (void)annex_b; (void)size; return false; }
bool mvd_video_toggle_zoom(void) { return false; }
bool mvd_video_set_zoom(unsigned level, unsigned x_percent, unsigned y_percent)
{
    (void)level; (void)x_percent; (void)y_percent;
    return false;
}
bool mvd_video_pan_to_touch(unsigned touch_x, unsigned touch_y) { (void)touch_x; (void)touch_y; return false; }
bool mvd_video_pan_to(unsigned x_permille, unsigned y_permille) { (void)x_permille; (void)y_permille; return false; }
bool mvd_video_zoomed(void) { return false; }
void mvd_video_view_crop(float *x, float *y, float *w, float *h)
{
    *x = 0.0f; *y = 0.0f; *w = 1.0f; *h = 1.0f;
}
unsigned mvd_video_zoom_level(void) { return 0; }
void mvd_video_zoom_position(unsigned *x, unsigned *y) { *x = 50; *y = 50; }
void mvd_video_close(void) {}
bool mvd_video_active(void) { return false; }
unsigned mvd_video_decoded_frames(void) { return 0; }
unsigned mvd_video_pending_units(void) { return 0; }
unsigned mvd_video_frames_lost(void) { return 0; }
void mvd_video_decode_totals(unsigned long long *sum_us, unsigned *count, unsigned *max_us, bool reset_max)
{
    *sum_us = 0; *count = 0; *max_us = 0;
    (void)reset_max;
}
unsigned mvd_video_errors(void) { return 0; }
bool mvd_video_picture_dark(void) { return false; }
const char *mvd_video_status(void) { return "desktop: video not wired"; }
