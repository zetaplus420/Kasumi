#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct TinyH264Adapter TinyH264Adapter;

typedef enum {
    TINYH264_ADAPTER_ERROR = -1,
    TINYH264_ADAPTER_NO_FRAME = 0,
    TINYH264_ADAPTER_FRAME_READY = 1
} TinyH264AdapterResult;

/* Allocate and initialize one software decoder. */
TinyH264Adapter *tinyh264_adapter_create(void);

/* Feed one complete Annex-B access unit. The input buffer must remain writable
 * for the duration of this call. A frame pointer is decoder-owned and remains
 * valid only until the next decode call or destroy. Width/height are coded
 * dimensions; the caller must apply visible cropping separately. */
TinyH264AdapterResult tinyh264_adapter_decode(
    TinyH264Adapter *adapter,
    uint8_t *annex_b,
    size_t size,
    const uint8_t **yuv420,
    unsigned *coded_width,
    unsigned *coded_height);

/* Release decoder memory. Safe to call with NULL. */
void tinyh264_adapter_destroy(TinyH264Adapter *adapter);
