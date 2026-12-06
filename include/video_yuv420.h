#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Convert planar 8-bit YUV 4:2:0 (Y, Cb, Cr) to RGB565.
 * Strides are measured in pixels/bytes, destination stride in uint16_t pixels.
 * Chroma planes use ceil(width/2) by ceil(height/2) samples. */
bool video_yuv420_to_rgb565(const uint8_t *y_plane,
                            const uint8_t *cb_plane,
                            const uint8_t *cr_plane,
                            size_t y_stride,
                            size_t chroma_stride,
                            uint16_t *destination,
                            size_t destination_stride,
                            unsigned width,
                            unsigned height);

/* TinyH264's decoded image is one contiguous allocation: Y plane, then Cb,
 * then Cr. Coded dimensions are normally macroblock-aligned. */
bool video_yuv420_contiguous_to_rgb565(const uint8_t *image,
                                       uint16_t *destination,
                                       size_t destination_stride,
                                       unsigned width,
                                       unsigned height);
