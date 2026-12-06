#include "tinyh264_adapter.h"

#include "h264bsd_decoder.h"
#include "tinyh264_input_buffer.h"

#include <stdlib.h>

#define TINYH264_INPUT_CAPACITY (512u * 1024u)

struct TinyH264Adapter {
    storage_t *storage;
    uint8_t *input_storage;
    TinyH264InputBuffer input;
};

static storage_t *decoder_create(void)
{
    storage_t *storage = h264bsdAlloc();
    if (!storage) return NULL;
    if (h264bsdInit(storage, 1) != 0) {
        h264bsdFree(storage);
        return NULL;
    }
    return storage;
}

static void decoder_destroy(storage_t *storage)
{
    if (!storage) return;
    h264bsdShutdown(storage);
    h264bsdFree(storage);
}

static bool decoder_reset(TinyH264Adapter *adapter)
{
    decoder_destroy(adapter->storage);
    adapter->storage = NULL;
    tinyh264_input_clear(&adapter->input);
    adapter->storage = decoder_create();
    return adapter->storage != NULL;
}

TinyH264Adapter *tinyh264_adapter_create(void)
{
    TinyH264Adapter *adapter = calloc(1, sizeof(*adapter));
    if (!adapter) return NULL;
    adapter->input_storage = malloc(TINYH264_INPUT_CAPACITY);
    if (!adapter->input_storage ||
        !tinyh264_input_init(&adapter->input, adapter->input_storage, TINYH264_INPUT_CAPACITY)) {
        free(adapter->input_storage);
        free(adapter);
        return NULL;
    }
    adapter->storage = decoder_create();
    if (!adapter->storage) {
        free(adapter->input_storage);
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

TinyH264AdapterResult tinyh264_adapter_submit(
    TinyH264Adapter *adapter, const uint8_t *annex_b, size_t size,
    const uint8_t **yuv420, unsigned *coded_width, unsigned *coded_height)
{
    if (yuv420) *yuv420 = NULL;
    if (coded_width) *coded_width = 0;
    if (coded_height) *coded_height = 0;
    if (!adapter || !adapter->storage || !annex_b || !size ||
        !yuv420 || !coded_width || !coded_height)
        return TINYH264_ADAPTER_ERROR;

    if (!tinyh264_input_append(&adapter->input, annex_b, size)) {
        (void)decoder_reset(adapter);
        return TINYH264_ADAPTER_ERROR;
    }

    const size_t pending = tinyh264_input_size(&adapter->input);
    size_t consumed = 0;
    TinyH264AdapterResult result = tinyh264_adapter_decode(
        adapter, tinyh264_input_data(&adapter->input), pending,
        yuv420, coded_width, coded_height, &consumed);

    if (consumed > pending || !tinyh264_input_consume(&adapter->input, consumed)) {
        *yuv420 = NULL;
        *coded_width = 0;
        *coded_height = 0;
        (void)decoder_reset(adapter);
        return TINYH264_ADAPTER_ERROR;
    }
    if (result == TINYH264_ADAPTER_ERROR) {
        *yuv420 = NULL;
        *coded_width = 0;
        *coded_height = 0;
        (void)decoder_reset(adapter);
    }
    return result;
}

void tinyh264_adapter_destroy(TinyH264Adapter *adapter)
{
    if (!adapter) return;
    decoder_destroy(adapter->storage);
    free(adapter->input_storage);
    free(adapter);
}
