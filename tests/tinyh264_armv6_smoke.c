#include "tinyh264_adapter.h"

#include <stdint.h>

int main(void)
{
    TinyH264Adapter *decoder = tinyh264_adapter_create();
    if (!decoder) return 1;

    const uint8_t *picture = (const uint8_t *)(uintptr_t)1;
    unsigned width = 123, height = 456;
    size_t consumed = 789;

    /* Invalid input must be rejected without exposing stale output values. */
    if (tinyh264_adapter_decode(decoder, NULL, 0, &picture, &width, &height, &consumed)
        != TINYH264_ADAPTER_ERROR)
        return 2;
    if (picture != NULL || width != 0 || height != 0 || consumed != 0)
        return 3;

    tinyh264_adapter_destroy(decoder);
    tinyh264_adapter_destroy(NULL);
    return 0;
}
