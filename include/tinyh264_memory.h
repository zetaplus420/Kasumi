#pragma once

#include <stdbool.h>
#include <stddef.h>

/* Lower-bound estimate for TinyH264's decoded-picture-buffer image allocations.
 * Includes upstream's 32-byte read padding and 15-byte alignment allowance
 * per picture, but excludes all decoder state and application framebuffers. */
bool tinyh264_dpb_allocation_bytes(unsigned width, unsigned height,
                                   unsigned reference_frames, size_t *bytes);
