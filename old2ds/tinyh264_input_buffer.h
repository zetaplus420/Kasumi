#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Fixed-address append-only storage: TinyH264 can retain a pointer into the
 * pending suffix when it returns a completed picture at an AU boundary. */
typedef struct {
    uint8_t *storage;
    size_t capacity, head, tail;
} TinyH264InputBuffer;

/* Storage is caller-owned and must outlive the decoder. */
bool tinyh264_input_init(TinyH264InputBuffer *, uint8_t *storage, size_t capacity);
bool tinyh264_input_append(TinyH264InputBuffer *, const uint8_t *bytes, size_t size);
uint8_t *tinyh264_input_data(TinyH264InputBuffer *);
size_t tinyh264_input_size(const TinyH264InputBuffer *);
size_t tinyh264_input_free(const TinyH264InputBuffer *);
bool tinyh264_input_consume(TinyH264InputBuffer *, size_t size);
/* Only call after destroying/recreating the decoder during overflow recovery. */
void tinyh264_input_clear(TinyH264InputBuffer *);
