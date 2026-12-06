#include "video_backend.h"

#include <stddef.h>
#include <stdint.h>

/* The 3DS top framebuffer is physically rotated: its reported dimensions are
 * 240x400, and logical pixel (x,y) is stored at x*400 + (399-y).
 * Scale a linear RGB565 source to the logical 400x240 screen while rotating
 * it into the hardware layout. The source remains owned by the backend. */
bool video_backend_copy_rgb565_to_top(void *framebuffer, unsigned framebuffer_width,
                                      unsigned framebuffer_height, const uint16_t *pixels,
                                      unsigned source_width, unsigned source_height,
                                      unsigned source_stride)
{
    if (!framebuffer || !pixels || framebuffer_width != 240 ||
        framebuffer_height != 400 || !source_width || !source_height ||
        source_stride < source_width)
        return false;

    uint16_t *destination = (uint16_t *)framebuffer;
    for (unsigned y = 0; y < 240; ++y) {
        const unsigned source_y = (uint64_t)y * source_height / 240u;
        const uint16_t *source_row = pixels + (size_t)source_y * source_stride;
        for (unsigned x = 0; x < 400; ++x) {
            const unsigned source_x = (uint64_t)x * source_width / 400u;
            destination[(size_t)x * 400u + (399u - y)] = source_row[source_x];
        }
    }
    return true;
}
