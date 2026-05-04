
#ifndef _CROP_BORDER_H
#define _CROP_BORDER_H

#include <sys/types.h>
#include "stb/stb_image++.h"

// crop image and return new cropped image
Stb::ImagePtr CropBorders(const Stb::ImagePtr &image,
			  bool cropColors, float cropColorThreshold,
			  bool cropAlpha, float cropAlphaThreshold,
			  uint &c_l, uint &c_r, uint &c_t, uint &c_b);

#endif // _CROP_BORDER_H
