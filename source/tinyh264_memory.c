#include "tinyh264_memory.h"

#include <stdint.h>

bool tinyh264_dpb_allocation_bytes(unsigned width, unsigned height,
                                   unsigned reference_frames, size_t *bytes)
{
    if (!width || !height || !bytes || reference_frames > 16)
        return false;

    const size_t mb_width = width / 16u + (width % 16u != 0u);
    const size_t mb_height = height / 16u + (height % 16u != 0u);
    if (mb_width > SIZE_MAX / mb_height)
        return false;

    const size_t macroblocks = mb_width * mb_height;
    if (macroblocks > (SIZE_MAX - 47u) / 384u)
        return false;

    const size_t picture_bytes = macroblocks * 384u + 47u;
    const size_t slots = (reference_frames ? reference_frames : 1u) + 1u;
    if (picture_bytes > SIZE_MAX / slots)
        return false;

    *bytes = picture_bytes * slots;
    return true;
}
