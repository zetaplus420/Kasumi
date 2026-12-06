#include "video_backend.h"
#include "mvd_video.h"

/* First implementation: preserve the existing New 3DS MVD behavior.
 * A software decoder can be added behind this interface without teaching
 * the WebRTC transport or renderer about MVD-specific modes or services. */
void video_backend_configure(bool high_definition)
{
    mvd_video_set_hd_mode(high_definition ? MVD_HD_NAL_HALF : MVD_HD_GUARDED);
    mvd_video_set_big_work(false);
}

bool video_backend_init(unsigned width, unsigned height) { return mvd_video_init(width, height); }
bool video_backend_active(void) { return mvd_video_active(); }
bool video_backend_submit(const unsigned char *annex_b, size_t size) { return mvd_video_submit(annex_b, size); }
bool video_backend_failed(void) { return mvd_video_failed(); }
bool video_backend_take_resync_request(void) { return mvd_video_take_resync_request(); }
void video_backend_resync(void) { mvd_video_resync(); }
void video_backend_set_visible(unsigned width, unsigned height) { mvd_video_set_visible(width, height); }
unsigned video_backend_decoded_frames(void) { return mvd_video_decoded_frames(); }
void video_backend_close(void) { mvd_video_close(); }
const char *video_backend_status(void) { return mvd_video_status(); }

bool video_backend_wide(void) { return mvd_video_wide(); }
bool video_backend_hd(void) { return mvd_video_hd(); }
bool video_backend_hd_halving(void) { return mvd_video_hd_halving(); }
unsigned video_backend_ready_frames(void) { return mvd_video_ready_frames(); }
void video_backend_skip_oldest_frame(void) { mvd_video_skip_oldest_frame(); }
size_t video_backend_ready_frame_bytes(unsigned index) { return mvd_video_ready_frame_bytes(index); }
unsigned video_backend_ready_frame_age_us(unsigned index) { return mvd_video_ready_frame_age_us(index); }
void video_backend_hd_skip_one(void) { mvd_video_hd_skip_one(); }
void video_backend_skip_ready_frame(unsigned index) { mvd_video_skip_ready_frame(index); }
const void *video_backend_take_gpu_frame(void) { return mvd_video_take_gpu_frame(); }
void video_backend_release_gpu_frame(void) { mvd_video_release_gpu_frame(); }
void video_backend_wide_size(unsigned *width, unsigned *height) { mvd_video_wide_size(width, height); }
void video_backend_view_crop(float *x, float *y, float *w, float *h) { mvd_video_view_crop(x, y, w, h); }
void video_backend_present_classic(void *framebuffer, unsigned width, unsigned height)
{ (void)framebuffer; (void)width; (void)height; }

/* Main UI and session diagnostics stay behind the backend boundary. */
unsigned video_backend_frames_lost(void) { return mvd_video_frames_lost(); }
unsigned video_backend_pending_units(void) { return mvd_video_pending_units(); }
unsigned video_backend_drop_backlog(void) { return mvd_video_drop_backlog(); }
bool video_backend_toggle_zoom(void) { return mvd_video_toggle_zoom(); }
bool video_backend_set_zoom(unsigned level, unsigned x_percent, unsigned y_percent)
{ return mvd_video_set_zoom(level, x_percent, y_percent); }
bool video_backend_pan_to_touch(unsigned touch_x, unsigned touch_y)
{ return mvd_video_pan_to_touch(touch_x, touch_y); }
bool video_backend_pan_to(unsigned x_permille, unsigned y_permille)
{ return mvd_video_pan_to(x_permille, y_permille); }
bool video_backend_zoomed(void) { return mvd_video_zoomed(); }
unsigned video_backend_zoom_level(void) { return mvd_video_zoom_level(); }
void video_backend_zoom_position(unsigned *x, unsigned *y) { mvd_video_zoom_position(x, y); }
void video_backend_decode_totals(unsigned long long *sum_us, unsigned *count,
                                 unsigned *max_us, bool reset_max)
{ mvd_video_decode_totals(sum_us, count, max_us, reset_max); }
unsigned video_backend_errors(void) { return mvd_video_errors(); }
bool video_backend_picture_dark(void) { return mvd_video_picture_dark(); }
