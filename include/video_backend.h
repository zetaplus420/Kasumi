#pragma once

#include <stdbool.h>
#include <stddef.h>

/* Backend-neutral video operations used by the network transport.
 * Platform-specific presentation and optional decoder capabilities remain
 * outside this interface until a second backend is ready. */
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
