#include "tinyh264_input_buffer.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint8_t storage[16] = {0};
    const uint8_t first[] = {1,2,3,4,5,6}, second[] = {7,8,9};
    const uint8_t extra[] = {10,11,12,13,14,15,16,17};
    TinyH264InputBuffer b;
    assert(tinyh264_input_init(&b, storage, sizeof(storage)));
    assert(tinyh264_input_append(&b, first, sizeof(first)));
    assert(tinyh264_input_consume(&b, 3));
    uint8_t *saved = tinyh264_input_data(&b);
    assert(saved == storage + 3);
    assert(tinyh264_input_append(&b, second, sizeof(second)));
    assert(tinyh264_input_data(&b) == saved);
    assert(memcmp(saved, (const uint8_t[]){4,5,6}, 3) == 0);
    assert(tinyh264_input_size(&b) == 6);
    assert(!tinyh264_input_append(&b, extra, sizeof(extra)));
    assert(tinyh264_input_data(&b) == saved);
    assert(!tinyh264_input_consume(&b, 7));
    assert(tinyh264_input_consume(&b, 6));
    assert(tinyh264_input_size(&b) == 0);
    assert(tinyh264_input_free(&b) == sizeof(storage));
    assert(tinyh264_input_append(&b, extra, sizeof(extra)));
    assert(tinyh264_input_data(&b) == storage);
    /* An append whose source overlaps the destination must behave like
     * memmove, preserving the original source bytes. */
    tinyh264_input_clear(&b);
    for (unsigned i = 0; i < sizeof(storage); ++i) storage[i] = (uint8_t)(i + 1);
    assert(tinyh264_input_append(&b, storage, 6));
    assert(tinyh264_input_append(&b, storage + 4, 4));
    assert(memcmp(storage + 6, (const uint8_t[]){5,6,7,8}, 4) == 0);
    assert(tinyh264_input_size(&b) == 10);

    tinyh264_input_clear(&b);
    assert(tinyh264_input_size(&b) == 0);
    assert(!tinyh264_input_init(NULL, storage, sizeof(storage)));
    assert(!tinyh264_input_init(&b, NULL, sizeof(storage)));
    puts("TinyH264 stable input-buffer tests passed");
    return 0;
}
