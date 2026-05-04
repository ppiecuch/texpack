#ifndef _FIX_HALO_H
#define _FIX_HALO_H

#include <cstdint>

// Works only for RGBA images
uint32_t FixZeroAlphaColors(const uint32_t *data, int width, int height);

#endif // _FIX_HALO_H
