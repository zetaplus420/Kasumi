#!/usr/bin/env python3
"""Apply Kasumi's small API extension to the pinned TinyH264 source tree."""
from pathlib import Path
import re
import sys

native = Path(sys.argv[1])
source = native / "h264bsd_decoder.c"
header = native / "h264bsd_decoder.h"
c = source.read_text()
h = header.read_text()

if "h264bsdDecodeWithConsumed" not in c:
    pattern = re.compile(
        r"u32 h264bsdDecode\(storage_t \*pStorage, u8 \*byteStrm, u32 len, "
        r"u8 \*\*picture, u32 \*width, u32 \*height\) \{.*?^\}",
        re.S | re.M,
    )
    replacement = """u32 h264bsdDecodeWithConsumed(storage_t *pStorage, u8 *byteStrm, u32 len,
    u8 **picture, u32 *width, u32 *height, u32 *consumedBytes)
{
    u32 retCode = H264BSD_ERROR;
    u32 readBytes = 0;
    u32 totalBytes = 0;

    if (!pStorage || !byteStrm || !picture || !width || !height || !consumedBytes)
        return H264BSD_ERROR;

    *picture = NULL;
    *width = 0;
    *height = 0;
    *consumedBytes = 0;

    do {
        if (readBytes > len || readBytes > 0xffffffffu - totalBytes) {
            *consumedBytes = totalBytes;
            return H264BSD_ERROR;
        }
        len -= readBytes;
        byteStrm += readBytes;
        retCode = h264bsdDecodeInternal(pStorage, byteStrm, len, &readBytes);
        /* A non-picture result must consume input before we try again.
         * Otherwise a malformed/incomplete stream can spin forever on the
         * media thread. PIC_RDY may legitimately report zero: the boundary
         * NAL is replayed by TinyH264 on the next call with the same pointer. */
        if (readBytes > len || readBytes > 0xffffffffu - totalBytes ||
            ((retCode == H264BSD_RDY || retCode == H264BSD_HDRS_RDY) && !readBytes)) {
            *consumedBytes = totalBytes;
            return H264BSD_ERROR;
        }
        totalBytes += readBytes;
    } while (retCode == H264BSD_RDY || retCode == H264BSD_HDRS_RDY);

    *consumedBytes = totalBytes;
    if (retCode == H264BSD_PIC_RDY) {
        dpbOutPicture_t *outputPicture = h264bsdDpbOutputPicture(pStorage->dpb);
        /* The DPB can have no displayable picture even when the decode
         * state reports a completed picture. Never dereference a NULL output. */
        if (!outputPicture || !outputPicture->data)
            return H264BSD_ERROR;
        *width = (pStorage->activeSps->picWidthInMbs) * 16;
        *height = (pStorage->activeSps->picHeightInMbs) * 16;
        *picture = outputPicture->data;
    }

    return retCode;
}

u32 h264bsdDecode(storage_t *pStorage, u8 *byteStrm, u32 len,
    u8 **picture, u32 *width, u32 *height)
{
    u32 consumedBytes = 0;
    return h264bsdDecodeWithConsumed(pStorage, byteStrm, len, picture,
        width, height, &consumedBytes);
}"""
    c2, count = pattern.subn(replacement, c, count=1)
    if count != 1:
        raise SystemExit("Could not locate TinyH264 h264bsdDecode wrapper")
    source.write_text(c2)

# TinyH264's SPS parser is written for Baseline/Constrained Baseline syntax.
# Reject other profile_idc values explicitly instead of continuing with a
# parser that would interpret their profile-specific fields incorrectly.
sps_source = native / "h264bsd_seq_param_set.c"
sps = sps_source.read_text()
unsupported_profile = '''    if (tmp != 66)
    {
        DEBUG(("NOT BASELINE PROFILE %d\\n", tmp));
    }'''
profile_guard = '''    if (tmp != 66)
    {
        EPRINT("Unsupported H.264 profile");
        return(HANTRO_NOK);
    }'''
if profile_guard not in sps:
    if unsupported_profile not in sps:
        raise SystemExit("Could not locate TinyH264 SPS profile check")
    sps_source.write_text(sps.replace(unsupported_profile, profile_guard, 1))

if "h264bsdDecodeWithConsumed" not in h:
    needle = "u32 h264bsdDecode(storage_t *pStorage, u8 *byteStrm, u32 len, u8 **picture, u32 *width, u32 *height);"
    if needle not in h:
        raise SystemExit("Could not locate TinyH264 decoder declaration")
    h = h.replace(needle, needle + chr(10) + "u32 h264bsdDecodeWithConsumed(storage_t *pStorage, u8 *byteStrm, u32 len, u8 **picture, u32 *width, u32 *height, u32 *consumedBytes);", 1)
    header.write_text(h)
