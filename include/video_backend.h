#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Backend-neutral video operations used by transport and presentation.
 * Optional wide-surface operations are capability-gated by video_backend_wide().
 * The initial MVD adapter preserves New 3DS behavior; old-model backends may
 * implement only the classic framebuffer path. */
void video_backend_configure(bool high_definition);
bool video_backend_init(unsigned width, unsigned height);
bool video_backend_active(void);
bool video_backend_submit(const unsigned char *annex_b, size_t size);
bool video_backend_failed(void);
bool video_backend_take_resync_request(void);
void video_backend_resync(void);
void video_backend_set_visible(unsigned width, unsigned height);
unsigned video_backend_decoded_frames(void);
void video_backend_close(void);
const char *video_backend_status(void);

/* Presentation queue and optional wide GPU surface. */
bool video_backend_wide(void);
bool video_backend_hd(void);
bool video_backend_hd_halving(void);
unsigned video_backend_ready_frames(void);
void video_backend_skip_oldest_frame(void);
size_t video_backend_ready_frame_bytes(unsigned index);
unsigned video_backend_ready_frame_age_us(unsigned index);
void video_backend_hd_skip_one(void);
void video_backend_skip_ready_frame(unsigned index);
const void *video_backend_take_gpu_frame(void);
void video_backend_release_gpu_frame(void);
void video_backend_wide_size(unsigned *width, unsigned *height);
void video_backend_view_crop(float *x, float *y, float *w, float *h);
/* Classic top-screen path: backend writes one decoded frame into the supplied framebuffer.
 * The MVD adapter is a no-op because MVD already copies into that framebuffer. */
/* Convert a linear RGB565 frame to the 3DS top-screen framebuffer layout.
 * gfxGetFramebuffer reports the physical 240x400 rotated buffer; source_stride
 * is measured in uint16_t pixels. Returns false for invalid dimensions/strides. */
bool video_backend_copy_rgb565_to_top(void *framebuffer, unsigned framebuffer_width,
                                      unsigned framebuffer_height, const uint16_t *pixels,
                                      unsigned source_width, unsigned source_height,
                                      unsigned source_stride);
void video_backend_present_classic(void *framebuffer, unsigned width, unsigned height);

/* Session, zoom and decoder diagnostics (also used by the main UI). */
unsigned video_backend_frames_lost(void);
unsigned video_backend_pending_units(void);
unsigned video_backend_drop_backlog(void);
bool video_backend_toggle_zoom(void);
bool video_backend_set_zoom(unsigned level, unsigned x_percent, unsigned y_percent);
bool video_backend_pan_to_touch(unsigned touch_x, unsigned touch_y);
bool video_backend_pan_to(unsigned x_permille, unsigned y_permille);
bool video_backend_zoomed(void);
unsigned video_backend_zoom_level(void);
void video_backend_zoom_position(unsigned *x, unsigned *y);
void video_backend_decode_totals(unsigned long long *sum_us, unsigned *count, unsigned *max_us, bool reset_max);
unsigned video_backend_errors(void);
bool video_backend_picture_dark(void);
