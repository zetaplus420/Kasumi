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

/* Experimental low-level API; not yet connected to the application backend.
 * Feed writable Annex-B bytes. bytes_consumed reports the prefix consumed;
 * preserve the unconsumed suffix for the next call.
 *
 * FRAME_READY may report zero consumed bytes: TinyH264 can leave the next
 * access-unit boundary NAL for replay. In that case, deliver the frame but do
 * not immediately retry the unchanged buffer; append newly received bytes
 * first, then retry from the same unconsumed prefix.
 *
 * The returned YUV420 pointer is decoder-owned and remains valid only until
 * the next decode call or destroy. Dimensions are macroblock-coded dimensions,
 * which may be larger than the visible SPS dimensions. */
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

/* Streaming API with an internal 512 KiB fixed-address input buffer.
 * Appends each new Annex-B chunk, decodes once, and retains any unconsumed
 * suffix at the same address for TinyH264 access-unit replay. On overflow or
 * decode error the decoder is recreated and buffered input is discarded;
 * the caller must request a fresh keyframe before resuming. */
TinyH264AdapterResult tinyh264_adapter_submit(
    TinyH264Adapter *adapter,
    const uint8_t *annex_b,
    size_t size,
    const uint8_t **yuv420,
    unsigned *coded_width,
    unsigned *coded_height);
