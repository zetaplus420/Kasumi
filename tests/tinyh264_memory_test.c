#include "tinyh264_memory.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static void expect(unsigned w, unsigned h, unsigned refs, size_t expected)
{
    size_t actual = 0;
    assert(tinyh264_dpb_allocation_bytes(w, h, refs, &actual));
    assert(actual == expected);
}

int main(void)
{
    /* Upstream allocates ceil(w/16)*ceil(h/16)*384 + 47 bytes per DPB slot.
     * no-reordering mode uses max(refs, 1) + 1 slots. */
    expect(320, 192, 1, 184414u);
    expect(320, 192, 4, 461035u);
    expect(320, 192, 16, 1567519u);
    expect(960, 544, 4, 3917035u);
    expect(960, 544, 16, 13317919u);
    expect(321, 193, 1, (21u * 13u * 384u + 47u) * 2u);

    size_t bytes = 123;
    assert(!tinyh264_dpb_allocation_bytes(0, 192, 1, &bytes));
    assert(!tinyh264_dpb_allocation_bytes(320, 192, 17, &bytes));
    assert(!tinyh264_dpb_allocation_bytes(320, 192, 1, NULL));
#if SIZE_MAX <= UINT32_MAX
    assert(!tinyh264_dpb_allocation_bytes(UINT32_MAX, UINT32_MAX, 16, &bytes));
#else
    assert(tinyh264_dpb_allocation_bytes(UINT32_MAX, UINT32_MAX, 16, &bytes));
#endif
    puts("TinyH264 DPB allocation estimates passed");
    return 0;
}
