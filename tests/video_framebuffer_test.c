#include "video_backend.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    uint16_t *framebuffer = calloc(240u * 400u, sizeof(*framebuffer));
    assert(framebuffer);

    /* A 2x2 source checks scaling and all four rotated corners. */
    const uint16_t source[4] = { 0x1111, 0x2222, 0x3333, 0x4444 };
    assert(video_backend_copy_rgb565_to_top(framebuffer, 240, 400,
                                             source, 2, 2, 2));
    assert(framebuffer[0u * 240u + 239u] == 0x1111);       /* logical (0,0) */
    assert(framebuffer[399u * 240u + 239u] == 0x2222);    /* logical (399,0) */
    assert(framebuffer[0u * 240u + 0u] == 0x3333);        /* logical (0,239) */
    assert(framebuffer[399u * 240u + 0u] == 0x4444);      /* logical (399,239) */

    /* Invalid physical dimensions and an undersized stride must be rejected. */
    assert(!video_backend_copy_rgb565_to_top(framebuffer, 400, 240,
                                              source, 2, 2, 2));
    assert(!video_backend_copy_rgb565_to_top(framebuffer, 240, 400,
                                              source, 2, 2, 1));
    assert(!video_backend_copy_rgb565_to_top(NULL, 240, 400,
                                              source, 2, 2, 2));

    free(framebuffer);
    puts("RGB565 framebuffer conversion tests passed");
    return 0;
}
