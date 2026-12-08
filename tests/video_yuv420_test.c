#include "video_yuv420.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const uint8_t y_black[4] = {16, 16, 16, 16};
    const uint8_t y_white[4] = {235, 235, 235, 235};
    const uint8_t neutral[1] = {128};
    uint16_t pixels[4] = {0};

    assert(video_yuv420_to_rgb565(y_black, neutral, neutral, 2, 1, pixels, 2, 2, 2));
    for (unsigned i = 0; i < 4; ++i) assert(pixels[i] == 0x0000);
    assert(video_yuv420_to_rgb565(y_white, neutral, neutral, 2, 1, pixels, 2, 2, 2));
    for (unsigned i = 0; i < 4; ++i) assert(pixels[i] == 0xffff);

    /* Standard limited-range BT.601 primary-color test vectors. */
    const uint8_t y_red[4] = {81, 81, 81, 81}, cb_red[1] = {90}, cr_red[1] = {240};
    assert(video_yuv420_to_rgb565(y_red, cb_red, cr_red, 2, 1, pixels, 2, 2, 2));
    for (unsigned i = 0; i < 4; ++i) assert(pixels[i] == 0xf800);
    const uint8_t y_green[4] = {145, 145, 145, 145}, cb_green[1] = {54}, cr_green[1] = {34};
    assert(video_yuv420_to_rgb565(y_green, cb_green, cr_green, 2, 1, pixels, 2, 2, 2));
    for (unsigned i = 0; i < 4; ++i) assert(pixels[i] == 0x07e0);
    const uint8_t y_blue[4] = {41, 41, 41, 41}, cb_blue[1] = {240}, cr_blue[1] = {110};
    assert(video_yuv420_to_rgb565(y_blue, cb_blue, cr_blue, 2, 1, pixels, 2, 2, 2));
    for (unsigned i = 0; i < 4; ++i) assert(pixels[i] == 0x001f);

    const uint8_t contiguous_white[6] = {235, 235, 235, 235, 128, 128};
    assert(video_yuv420_contiguous_to_rgb565(contiguous_white, pixels, 2, 2, 2));
    for (unsigned i = 0; i < 4; ++i) assert(pixels[i] == 0xffff);
    assert(!video_yuv420_contiguous_to_rgb565(NULL, pixels, 2, 2, 2));

    /* 4x4 coded frame with 3x2 visible region; plane strides must remain
     * coded dimensions so padding never shifts the chroma plane offsets. */
    const uint8_t padded_coded[24] = {
        235,235,16,16, 235,235,16,16, 16,16,16,16, 16,16,16,16,
        128,128,128,128, 128,128,128,128
    };
    uint16_t visible[6] = {0};
    assert(video_yuv420_contiguous_strided_to_rgb565(padded_coded, 4, 4, visible, 3, 3, 2));
    assert(visible[0] == 0xffff && visible[1] == 0xffff);
    assert(visible[2] == 0x0000 && visible[3] == 0x0000);
    assert(visible[4] == 0x0000 && visible[5] == 0x0000);
    assert(!video_yuv420_contiguous_strided_to_rgb565(padded_coded, 4, 4, visible, 3, 5, 2));
    assert(!video_yuv420_contiguous_strided_to_rgb565(padded_coded, 3, 4, visible, 3, 3, 2));

    const uint8_t y_padded[6] = {16, 235, 16, 99, 99, 99};
    const uint8_t cb_padded[2] = {128, 128}, cr_padded[2] = {128, 128};
    uint16_t out_padded[6] = {0};
    assert(video_yuv420_to_rgb565(y_padded, cb_padded, cr_padded, 3, 2, out_padded, 3, 3, 2));
    assert(out_padded[0] == 0x0000 && out_padded[1] == 0xffff);

    assert(!video_yuv420_to_rgb565(NULL, neutral, neutral, 2, 1, pixels, 2, 2, 2));
    assert(!video_yuv420_to_rgb565(y_black, neutral, neutral, 1, 1, pixels, 2, 2, 2));
    assert(!video_yuv420_to_rgb565(y_black, neutral, neutral, 2, 1, pixels, 1, 2, 2));
    puts("YUV420 to RGB565 conversion tests passed");
    return 0;
}
