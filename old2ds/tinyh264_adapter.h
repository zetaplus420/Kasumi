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

/* Experimental low-level probe only, not yet a production streaming API.
 * Feed Annex-B bytes; the input buffer must remain writable for this call.
 * TinyH264's current wrapper does not report bytes consumed, and picture-ready
 * can depend on the next access-unit boundary. The caller must not assume one
 * call maps to one output frame until a stream-level test establishes buffering
 * and replay semantics. A frame pointer is decoder-owned and remains valid only
 * until the next decode call or destroy. Dimensions are coded dimensions. */
TinyH264AdapterResult tinyh264_adapter_decode(
    TinyH264Adapter *adapter,
    uint8_t *annex_b,
    size_t size,
    const uint8_t **yuv420,
    unsigned *coded_width,
    unsigned *coded_height,
    size_t *bytes_consumed);

/* Release decoder memory. Safe to call with NULL. */
void tinyh264_adapter_destroy(TinyH264Adapter *adapter);
