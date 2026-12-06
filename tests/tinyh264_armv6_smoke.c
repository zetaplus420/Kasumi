#include "tinyh264_adapter.h"

#include <stdint.h>
#include <stdio.h>

static int outputs_cleared(const uint8_t *picture, unsigned width,
                           unsigned height, size_t consumed)
{
    return picture == NULL && width == 0 && height == 0 && consumed == 0;
}

int main(void)
{
    TinyH264Adapter *decoder = tinyh264_adapter_create();
    if (!decoder) return 1;

    uint8_t input[] = {0, 0, 1, 0x09, 0xf0};
    const uint8_t *picture = (const uint8_t *)(uintptr_t)1;
    unsigned width = 123, height = 456;
    size_t consumed = 789;

    /* Every rejected call must clear every output it was given. */
    if (tinyh264_adapter_decode(decoder, NULL, sizeof(input), &picture,
                                &width, &height, &consumed) != TINYH264_ADAPTER_ERROR)
        return 2;
    if (!outputs_cleared(picture, width, height, consumed)) return 3;

    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456; consumed = 789;
    if (tinyh264_adapter_decode(decoder, input, 0, &picture,
                                &width, &height, &consumed) != TINYH264_ADAPTER_ERROR)
        return 4;
    if (!outputs_cleared(picture, width, height, consumed)) return 5;

    /* A missing output pointer is rejected without leaving stale values in
     * the other output arguments. */
    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456; consumed = 789;
    if (tinyh264_adapter_decode(decoder, (uint8_t *)input, sizeof(input), NULL,
                                &width, &height, &consumed) != TINYH264_ADAPTER_ERROR)
        return 6;
    if (width != 0 || height != 0 || consumed != 0) return 7;

    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456; consumed = 789;
    if (tinyh264_adapter_decode(decoder, (uint8_t *)input, sizeof(input), &picture,
                                NULL, &height, &consumed) != TINYH264_ADAPTER_ERROR)
        return 8;
    if (picture != NULL || height != 0 || consumed != 0) return 9;

    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456; consumed = 789;
    if (tinyh264_adapter_decode(decoder, (uint8_t *)input, sizeof(input), &picture,
                                &width, NULL, &consumed) != TINYH264_ADAPTER_ERROR)
        return 10;
    if (picture != NULL || width != 0 || consumed != 0) return 11;

    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456; consumed = 789;
    if (tinyh264_adapter_decode(decoder, (uint8_t *)input, sizeof(input), &picture,
                                &width, &height, NULL) != TINYH264_ADAPTER_ERROR)
        return 12;
    if (picture != NULL || width != 0 || height != 0) return 13;

    /* An AUD-only Annex-B input cannot produce a picture. The decoder
     * must return promptly instead of spinning when it reaches the end of
     * the supplied bytes without making progress. */
    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456; consumed = 789;
    if (tinyh264_adapter_decode(decoder, input, sizeof(input), &picture,
                                &width, &height, &consumed) != TINYH264_ADAPTER_ERROR)
        return 14;
    /* Input may already have been consumed before the decoder detects that
     * the access unit cannot produce a picture. Preserve that count, but
     * ensure no stale picture pointer or dimensions escape on failure. */
    if (picture != NULL || width != 0 || height != 0 || consumed > sizeof(input)) {
        fprintf(stderr, "TinyH264 no-progress outputs: picture=%p width=%u height=%u consumed=%zu input=%zu\\n",
                (const void *)picture, width, height, consumed, sizeof(input));
        return 15;
    }

    tinyh264_adapter_destroy(decoder);

    /* TinyH264's parser only implements Baseline/Constrained Baseline SPS
     * syntax. Reject a Main-profile SPS immediately rather than parsing its
     * profile-specific fields as if they were Baseline syntax. */
    TinyH264Adapter *profile_decoder = tinyh264_adapter_create();
    if (!profile_decoder) return 16;
    uint8_t main_profile_sps[] = {0, 0, 1, 0x67, 77};
    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456; consumed = 789;
    if (tinyh264_adapter_decode(profile_decoder, main_profile_sps,
                                sizeof(main_profile_sps), &picture,
                                &width, &height, &consumed) != TINYH264_ADAPTER_ERROR)
        return 17;
    if (picture != NULL || width != 0 || height != 0 || consumed > sizeof(main_profile_sps))
        return 18;
    tinyh264_adapter_destroy(profile_decoder);

    /* Streaming API owns stable input storage and recovers after bad input. */
    TinyH264Adapter *stream_decoder = tinyh264_adapter_create();
    if (!stream_decoder) return 19;
    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456;
    if (tinyh264_adapter_submit(stream_decoder, input, sizeof(input),
                                &picture, &width, &height) != TINYH264_ADAPTER_ERROR)
        return 20;
    if (picture != NULL || width != 0 || height != 0) return 21;
    picture = (const uint8_t *)(uintptr_t)1;
    width = 123; height = 456;
    if (tinyh264_adapter_submit(stream_decoder, main_profile_sps,
                                sizeof(main_profile_sps), &picture,
                                &width, &height) != TINYH264_ADAPTER_ERROR)
        return 22;
    if (picture != NULL || width != 0 || height != 0) return 23;
    tinyh264_adapter_destroy(stream_decoder);

    tinyh264_adapter_destroy(NULL);
    puts("TinyH264 adapter argument, no-progress and profile-guard tests passed");
    return 0;
}
