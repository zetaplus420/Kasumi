#include "tinyh264_input_buffer.h"
#include <string.h>

bool tinyh264_input_init(TinyH264InputBuffer *b, uint8_t *storage, size_t capacity)
{
    if (!b || !storage || !capacity) return false;
    b->storage = storage; b->capacity = capacity; b->head = b->tail = 0;
    return true;
}
bool tinyh264_input_append(TinyH264InputBuffer *b, const uint8_t *bytes, size_t size)
{
    if (!b || !b->storage || (!bytes && size) || size > tinyh264_input_free(b)) return false;
    if (size) memmove(b->storage + b->tail, bytes, size);
    b->tail += size;
    return true;
}
uint8_t *tinyh264_input_data(TinyH264InputBuffer *b)
{
    return (!b || !b->storage) ? NULL : b->storage + b->head;
}
size_t tinyh264_input_size(const TinyH264InputBuffer *b)
{
    return (!b || !b->storage || b->tail < b->head) ? 0 : b->tail - b->head;
}
size_t tinyh264_input_free(const TinyH264InputBuffer *b)
{
    return (!b || !b->storage || b->tail > b->capacity) ? 0 : b->capacity - b->tail;
}
bool tinyh264_input_consume(TinyH264InputBuffer *b, size_t size)
{
    if (!b || !b->storage || size > tinyh264_input_size(b)) return false;
    b->head += size;
    if (b->head == b->tail) b->head = b->tail = 0;
    return true;
}
void tinyh264_input_clear(TinyH264InputBuffer *b)
{
    if (b && b->storage) b->head = b->tail = 0;
}
