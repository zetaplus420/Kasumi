#include "tinyh264_adapter.h"

#include "h264bsd_decoder.h"

#include <stdlib.h>

struct TinyH264Adapter {
    storage_t *storage;
};

TinyH264Adapter *tinyh264_adapter_create(void)
{
    TinyH264Adapter *adapter = calloc(1, sizeof(*adapter));
    if (!adapter) return NULL;

    adapter->storage = h264bsdAlloc();
    if (!adapter->storage) {
        free(adapter);
        return NULL;
    }

    if (h264bsdInit(adapter->storage, 1) != 0) {
        h264bsdFree(adapter->storage);
        free(adapter);
        return NULL;
    }
    return adapter;
}

TinyH264AdapterResult tinyh264_adapter_decode(
    TinyH264Adapter *adapter,
    uint8_t *annex_b,
    size_t size,
    const uint8_t **yuv420,
    unsigned *coded_width,
    unsigned *coded_height,
    size_t *bytes_consumed)
{
    if (yuv420) *yuv420 = NULL;
    if (coded_width) *coded_width = 0;
    if (coded_height) *coded_height = 0;
    if (bytes_consumed) *bytes_consumed = 0;

    if (!adapter || !adapter->storage || !annex_b || !size ||
        size > UINT32_MAX || !yuv420 || !coded_width || !coded_height || !bytes_consumed)
        return TINYH264_ADAPTER_ERROR;

    u8 *picture = NULL;
    u32 width = 0, height = 0, consumed = 0;
    const u32 result = h264bsdDecodeWithConsumed(adapter->storage, annex_b, (u32)size,
                                     &picture, &width, &height, &consumed);
    *bytes_consumed = consumed;
    if (result == H264BSD_PIC_RDY && picture && width && height) {
        *yuv420 = picture;
        *coded_width = width;
        *coded_height = height;
        return TINYH264_ADAPTER_FRAME_READY;
    }
    if (result == H264BSD_RDY || result == H264BSD_HDRS_RDY)
        return TINYH264_ADAPTER_NO_FRAME;
    return TINYH264_ADAPTER_ERROR;
}

void tinyh264_adapter_destroy(TinyH264Adapter *adapter)
{
    if (!adapter) return;
    if (adapter->storage) {
        h264bsdShutdown(adapter->storage);
        h264bsdFree(adapter->storage);
    }
    free(adapter);
}
