#pragma once

#include <stdbool.h>
#include <stddef.h>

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
