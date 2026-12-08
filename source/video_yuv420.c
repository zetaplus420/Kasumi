#include "video_yuv420.h"

#include <limits.h>

static uint8_t clamp8(int value)
{
    if (value < 0) return 0;
    if (value > 255) return 255;
    return (uint8_t)value;
}

bool video_yuv420_to_rgb565(const uint8_t *y_plane,
                            const uint8_t *cb_plane,
                            const uint8_t *cr_plane,
                            size_t y_stride,
                            size_t chroma_stride,
                            uint16_t *destination,
                            size_t destination_stride,
                            unsigned width,
                            unsigned height)
{
    if (!y_plane || !cb_plane || !cr_plane || !destination ||
        !width || !height || y_stride < width ||
        chroma_stride < ((size_t)width + 1u) / 2u ||
        destination_stride < width ||
        (size_t)height > SIZE_MAX / y_stride ||
        ((size_t)height + 1u) / 2u > SIZE_MAX / chroma_stride ||
        (size_t)height > SIZE_MAX / destination_stride)
        return false;

    for (unsigned y = 0; y < height; ++y) {
        const uint8_t *y_row = y_plane + (size_t)y * y_stride;
        const uint8_t *cb_row = cb_plane + (size_t)(y / 2u) * chroma_stride;
        const uint8_t *cr_row = cr_plane + (size_t)(y / 2u) * chroma_stride;
        uint16_t *out = destination + (size_t)y * destination_stride;

        for (unsigned x = 0; x < width; ++x) {
            const int c = (int)y_row[x] - 16;
            const int d = (int)cb_row[x / 2u] - 128;
            const int e = (int)cr_row[x / 2u] - 128;
            const int r = (298 * c + 409 * e + 128) >> 8;
            const int g = (298 * c - 100 * d - 208 * e + 128) >> 8;
            const int b = (298 * c + 516 * d + 128) >> 8;
            const uint16_t red = (uint16_t)(clamp8(r) >> 3);
            const uint16_t green = (uint16_t)(clamp8(g) >> 2);
            const uint16_t blue = (uint16_t)(clamp8(b) >> 3);
            out[x] = (uint16_t)((red << 11) | (green << 5) | blue);
        }
    }
    return true;
}

bool video_yuv420_contiguous_strided_to_rgb565(const uint8_t *image,
                                               unsigned coded_width,
                                               unsigned coded_height,
                                               uint16_t *destination,
                                               size_t destination_stride,
                                               unsigned width,
                                               unsigned height)
{
    if (!image || !destination || !coded_width || !coded_height ||
        !width || !height || width > coded_width || height > coded_height ||
        (coded_width & 1u) || (coded_height & 1u))
        return false;

    const size_t y_stride = coded_width;
    const size_t chroma_stride = coded_width / 2u;
    if ((size_t)coded_height > SIZE_MAX / y_stride ||
        (size_t)(coded_height / 2u) > SIZE_MAX / chroma_stride)
        return false;

    const size_t y_bytes = y_stride * coded_height;
    const size_t chroma_bytes = chroma_stride * (coded_height / 2u);
    if (y_bytes > SIZE_MAX - chroma_bytes ||
        y_bytes + chroma_bytes > SIZE_MAX - chroma_bytes)
        return false;

    const uint8_t *cb_plane = image + y_bytes;
    const uint8_t *cr_plane = cb_plane + chroma_bytes;
    return video_yuv420_to_rgb565(image, cb_plane, cr_plane,
                                  y_stride, chroma_stride, destination,
                                  destination_stride, width, height);
}

bool video_yuv420_contiguous_to_rgb565(const uint8_t *image,
                                       uint16_t *destination,
                                       size_t destination_stride,
                                       unsigned width,
                                       unsigned height)
{
    return video_yuv420_contiguous_strided_to_rgb565(
        image, width, height, destination, destination_stride, width, height);
}
