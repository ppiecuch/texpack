#ifndef _BLUR_BORDER_H
#define _BLUR_BORDER_H

#include "stb/stb_image++.h"

// Applies a box blur to the border region of a sprite placed in the atlas.
// The sprite content occupies [rx+bx, ry+by] with size [rw-2*bx, rh-2*by].
// Border pixels are blurred with kernel radius = border size.
// Interior sprite pixels are never modified.
void blur_border_region(const Stb::ImagePtr &form,
                        int rx, int ry,
                        int rw, int rh,
                        int bx, int by);

#endif // _BLUR_BORDER_H
