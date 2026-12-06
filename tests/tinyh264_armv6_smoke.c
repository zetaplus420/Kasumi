#include "h264bsd_decoder.h"

int main(void)
{
    storage_t *decoder = h264bsdAlloc();
    if (!decoder) return 1;

    const u32 result = h264bsdInit(decoder, 1);
    if (result != 0) {
        h264bsdFree(decoder);
        return 2;
    }

    h264bsdShutdown(decoder);
    h264bsdFree(decoder);
    return 0;
}
