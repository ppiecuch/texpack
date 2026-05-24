#include "blur_border.h"
#include <vector>
#include <algorithm>

void blur_border_region(const Stb::ImagePtr &form,
                        int rx, int ry,
                        int rw, int rh,
                        int bx, int by)
{
	if (bx <= 0 && by <= 0) return;
	if (rw <= 0 || rh <= 0) return;

	const int inner_x = rx + bx;
	const int inner_y = ry + by;
	const int inner_w = rw - 2 * bx;
	const int inner_h = rh - 2 * by;

	if (inner_w <= 0 || inner_h <= 0) return;

	// Copy the entire rect region to a temp buffer (read from this, write to form)
	std::vector<uint32_t> temp(rw * rh);
	for (int y = 0; y < rh; y++)
		for (int x = 0; x < rw; x++)
			temp[y * rw + x] = form->pixel(rx + x, ry + y);

	int radius = std::max(bx, by);

	// Blur only border pixels
	for (int py = ry; py < ry + rh; py++) {
		for (int px = rx; px < rx + rw; px++) {
			// Skip interior pixels
			if (px >= inner_x && px < inner_x + inner_w &&
			    py >= inner_y && py < inner_y + inner_h)
				continue;

			// Box filter: average neighbors within radius, clamped to rect
			int sum_r = 0, sum_g = 0, sum_b = 0, sum_a = 0;
			int count = 0;

			int ky_min = std::max(0, (py - ry) - radius);
			int ky_max = std::min(rh - 1, (py - ry) + radius);
			int kx_min = std::max(0, (px - rx) - radius);
			int kx_max = std::min(rw - 1, (px - rx) + radius);

			for (int ky = ky_min; ky <= ky_max; ky++) {
				for (int kx = kx_min; kx <= kx_max; kx++) {
					uint32_t p = temp[ky * rw + kx];
					sum_r += (p >>  0) & 0xFF;
					sum_g += (p >>  8) & 0xFF;
					sum_b += (p >> 16) & 0xFF;
					sum_a += (p >> 24) & 0xFF;
					count++;
				}
			}

			if (count > 0) {
				uint32_t blurred =
					((sum_r / count) <<  0) |
					((sum_g / count) <<  8) |
					((sum_b / count) << 16) |
					((sum_a / count) << 24);
				form->pixel(px, py, blurred);
			}
		}
	}
}

// ============================================================================
#ifndef DOCTEST_CONFIG_DISABLE
#include "doctest/doctest.h"

TEST_CASE("blur_border: zero border is no-op") {
	auto img = Stb::Image::createNew(8, 8, Stb::Image::RGBA);
	// Fill with known pattern
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++)
			img->pixel(x, y, 0xFFAABBCC);

	blur_border_region(img, 0, 0, 8, 8, 0, 0);

	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++)
			CHECK_EQ(img->pixel(x, y), 0xFFAABBCC);
}

TEST_CASE("blur_border: interior pixels unchanged") {
	auto img = Stb::Image::createNew(8, 8, Stb::Image::RGBA);
	// Clear to black
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++)
			img->pixel(x, y, 0x00000000);

	// Place a 4x4 sprite at (2,2) with distinct pixels
	uint32_t sprite_color = 0xFF112233;
	for (int y = 2; y < 6; y++)
		for (int x = 2; x < 6; x++)
			img->pixel(x, y, sprite_color);

	// Mirror edges into border (simplified: just copy edge row/col)
	for (int x = 2; x < 6; x++) {
		img->pixel(x, 1, sprite_color); // top border
		img->pixel(x, 6, sprite_color); // bottom border
	}
	for (int y = 2; y < 6; y++) {
		img->pixel(1, y, sprite_color); // left border
		img->pixel(6, y, sprite_color); // right border
	}

	// Blur with border=2, rect at (0,0) size 8x8
	blur_border_region(img, 0, 0, 8, 8, 2, 2);

	// Interior 4x4 must be unchanged
	for (int y = 2; y < 6; y++)
		for (int x = 2; x < 6; x++) {
			CAPTURE(x); CAPTURE(y);
			CHECK_EQ(img->pixel(x, y), sprite_color);
		}
}

TEST_CASE("blur_border: border pixels are modified") {
	auto img = Stb::Image::createNew(8, 8, Stb::Image::RGBA);
	// Clear to black
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++)
			img->pixel(x, y, 0x00000000);

	// Place bright sprite in center 4x4
	uint32_t bright = 0xFFFFFFFF;
	for (int y = 2; y < 6; y++)
		for (int x = 2; x < 6; x++)
			img->pixel(x, y, bright);

	// Mirror edges
	for (int x = 2; x < 6; x++) {
		img->pixel(x, 0, bright); img->pixel(x, 1, bright);
		img->pixel(x, 6, bright); img->pixel(x, 7, bright);
	}
	for (int y = 0; y < 8; y++) {
		img->pixel(0, y, bright); img->pixel(1, y, bright);
		img->pixel(6, y, bright); img->pixel(7, y, bright);
	}

	auto img2 = Stb::Image::createNew(8, 8, Stb::Image::RGBA);
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++)
			img2->pixel(x, y, 0x00000000);

	for (int y = 2; y < 6; y++)
		for (int x = 2; x < 6; x++)
			img2->pixel(x, y, 0xFFFFFFFF);

	// Mirror only 1 pixel outward (like border=2 mirror)
	for (int x = 2; x < 6; x++) {
		img2->pixel(x, 1, 0xFFFFFFFF);
		img2->pixel(x, 6, 0xFFFFFFFF);
	}
	for (int y = 2; y < 6; y++) {
		img2->pixel(1, y, 0xFFFFFFFF);
		img2->pixel(6, y, 0xFFFFFFFF);
	}

	uint32_t before_0_0 = img2->pixel(0, 0);
	blur_border_region(img2, 0, 0, 8, 8, 2, 2);
	uint32_t after_0_0 = img2->pixel(0, 0);

	// Corner (0,0) was black, neighbors include some white → should now be non-zero
	CHECK_NE(after_0_0, before_0_0);
}

#endif // DOCTEST_CONFIG_DISABLE
