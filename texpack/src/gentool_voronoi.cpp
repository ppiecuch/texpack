// gen-voronoi: Voronoi/cellular texture generator
// Algorithm ported from ktg (public domain, Fabian Giesen)

#include "gentool.h"
#include "gentool_common.h"
#include "stb/stb_image++.h"
#include "getopt/getopt.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <iostream>
#include <vector>
#include <fstream>

enum CellMode { CELL_INNER = 0, CELL_OUTER = 1 };

struct CellCenter {
	float x, y;
};

struct CellPoint {
	sInt x, y;
	sInt distY;
	sInt node;
};

static void gen_voronoi_help() {
	std::cout << "Usage: texpack --tool gen-voronoi [options] <output.png>\n\n";
	std::cout << "Generate a Voronoi cell texture.\n\n";
	std::cout << "Options:\n";
	std::cout << "  -W, --width=N         Width (default 256, must be power of 2)\n";
	std::cout << "  -H, --height=N        Height (default 256, must be power of 2)\n";
	std::cout << "  -n, --num-cells=N     Number of cells (default 32)\n";
	std::cout << "  -d, --min-distance=F  Min distance between centers, 0-1 (default 0.1)\n";
	std::cout << "  -m, --mode=MODE       \"inner\" (default) or \"outer\"\n";
	std::cout << "  -s, --seed=N          Random seed (default 0)\n";
	std::cout << "  -A, --amplitude=F     Distance amplitude (default 1.0)\n";
	std::cout << "  -i, --invert          Invert output\n";
	std::cout << "      --help            Show this help\n";
}

static bool is_power_of_2(int x) { return x > 0 && (x & (x - 1)) == 0; }
static int floor_log2(int x) {
	int r = 0;
	if (x & 0xffff0000) { x >>= 16; r += 16; }
	if (x & 0x0000ff00) { x >>= 8; r += 8; }
	if (x & 0x000000f0) { x >>= 4; r += 4; }
	if (x & 0x0000000c) { x >>= 2; r += 2; }
	if (x & 0x00000002) r++;
	return r;
}

static std::vector<CellCenter> generate_centers(int num, float min_dist, unsigned seed) {
	std::vector<CellCenter> centers;
	srand(seed);
	float min_dist_sq = min_dist * min_dist;

	for (int attempt = 0; attempt < num * 100 && (int)centers.size() < num; attempt++) {
		CellCenter c;
		c.x = (float)rand() / RAND_MAX;
		c.y = (float)rand() / RAND_MAX;

		bool too_close = false;
		for (const auto &existing : centers) {
			float dx = c.x - existing.x;
			float dy = c.y - existing.y;
			// Wrap-around distance
			if (dx > 0.5f) dx -= 1.0f; else if (dx < -0.5f) dx += 1.0f;
			if (dy > 0.5f) dy -= 1.0f; else if (dy < -0.5f) dy += 1.0f;
			if (dx * dx + dy * dy < min_dist_sq) { too_close = true; break; }
		}
		if (!too_close) centers.push_back(c);
	}
	return centers;
}

#ifdef DOCTEST_CONFIG_DISABLE
int tool_gen_voronoi(int argc, char *argv[])
#else
static int tool_gen_voronoi_impl(int argc, char *argv[])
#endif
{
	int img_w = 256, img_h = 256;
	int num_cells = 32;
	float min_distance = 0.1f, amplitude = 1.0f;
	int seed = 0;
	CellMode mode = CELL_INNER;
	bool invert = false;

	static const struct option opts[] = {
		{ "width",        required_argument, 0, 'W' },
		{ "height",       required_argument, 0, 'H' },
		{ "num-cells",    required_argument, 0, 'n' },
		{ "min-distance", required_argument, 0, 'd' },
		{ "mode",         required_argument, 0, 'm' },
		{ "seed",         required_argument, 0, 's' },
		{ "amplitude",    required_argument, 0, 'A' },
		{ "invert",       0,                 0, 'i' },
		{ "help",         0,                 0, 'u' },
		{ 0, 0, 0, 0 }
	};

	x_optind = 1;
	while (1) {
		int c = x_getopt_long(argc, argv, "W:H:n:d:m:s:A:iu", opts, 0);
		if (c == -1) break;
		switch (c) {
		case 'W': img_w = atoi(x_optarg); break;
		case 'H': img_h = atoi(x_optarg); break;
		case 'n': num_cells = atoi(x_optarg); break;
		case 'd': min_distance = atof(x_optarg); break;
		case 'A': amplitude = atof(x_optarg); break;
		case 's': seed = atoi(x_optarg); break;
		case 'i': invert = true; break;
		case 'm':
			if (strcmp(x_optarg, "inner") == 0) mode = CELL_INNER;
			else if (strcmp(x_optarg, "outer") == 0) mode = CELL_OUTER;
			else { std::cerr << "Unknown mode: " << x_optarg << std::endl; return EXIT_FAILURE; }
			break;
		case 'u': gen_voronoi_help(); return EXIT_SUCCESS;
		default: break;
		}
	}

	if (x_optind >= argc) {
		std::cerr << "Missing output filename\n";
		gen_voronoi_help();
		return EXIT_FAILURE;
	}
	const char *output_file = argv[x_optind];

	if (!is_power_of_2(img_w) || !is_power_of_2(img_h)) {
		std::cerr << "Width and height must be powers of 2\n";
		return EXIT_FAILURE;
	}

	std::vector<CellCenter> centers = generate_centers(num_cells, min_distance, seed);
	int nCenters = (int)centers.size();
	if ((mode == CELL_INNER && nCenters < 1) || (mode == CELL_OUTER && nCenters < 2)) {
		std::cerr << "Not enough cell centers (got " << nCenters << ")\n";
		return EXIT_FAILURE;
	}

	int shiftX = floor_log2(img_w);
	int shiftY = floor_log2(img_h);

	static const sInt scaleF = 14;
	static const sInt scale = 1 << scaleF;

	std::vector<CellPoint> points(nCenters);
	for (int i = 0; i < nCenters; i++) {
		points[i].x = sInt(centers[i].x * scale + 0.5f) & (scale - 1);
		points[i].y = sInt(centers[i].y * scale + 0.5f) & (scale - 1);
		points[i].distY = -1;
		points[i].node = i;
	}

	sInt stepX = 1 << (scaleF - shiftX);
	sInt stepY = 1 << (scaleF - shiftY);
	sInt yc = stepY >> 1;
	float amp = amplitude * (1 << 24);

	auto img = Stb::Image::createNew(img_w, img_h, Stb::Image::RGB);
	unsigned char *data = (unsigned char *)img->data();

	for (int y = 0; y < img_h; y++) {
		sInt xc = stepX >> 1;

		for (int i = 0; i < nCenters; i++) {
			sInt dy = (yc - points[i].y) & (scale - 1);
			points[i].distY = sSquare(sMin(dy, scale - dy));
		}

		// Insertion sort by Y distance
		for (int i = 1; i < nCenters; i++) {
			CellPoint v = points[i];
			int j = i;
			while (j && points[j - 1].distY > v.distY) {
				points[j] = points[j - 1];
				j--;
			}
			points[j] = v;
		}

		sInt best, best2;
		sInt besti, best2i;
		best = best2 = sSquare(scale);
		besti = best2i = -1;

		for (int x = 0; x < img_w; x++) {
			sInt dx_val;

			if (besti != -1 && best2i != -1) {
				dx_val = (xc - points[besti].x) & (scale - 1);
				best = sSquare(sMin(dx_val, scale - dx_val)) + points[besti].distY;

				dx_val = (xc - points[best2i].x) & (scale - 1);
				best2 = sSquare(sMin(dx_val, scale - dx_val)) + points[best2i].distY;
				if (best2 < best) {
					sSwap(best, best2);
					sSwap(besti, best2i);
				}
			}

			for (int i = 0; i < nCenters && best2 > points[i].distY; i++) {
				sInt dx = (xc - points[i].x) & (scale - 1);
				dx = sSquare(sMin(dx, scale - dx));
				sInt dist = dx + points[i].distY;
				if (dist < best) {
					best2 = best; best2i = besti;
					best = dist; besti = i;
				} else if (dist > best && dist < best2) {
					best2 = dist; best2i = i;
				}
			}

			sF32 d0 = sFSqrt((float)best) / scale;
			sInt t;

			if (mode == CELL_INNER)
				t = sClamp<sInt>((sInt)(d0 * amp), 0, 1 << 24);
			else {
				sF32 d1 = sFSqrt((float)best2) / scale;
				if (d0 + d1 > 0.0f)
					t = sClamp<sInt>((sInt)(d0 / (d1 + d0) * 2 * amp), 0, 1 << 24);
				else
					t = 0;
			}

			int val = sClamp<int>((t >> 16) & 0xFF, 0, 255);
			if (invert) val = 255 - val;

			int idx = (y * img_w + x) * 3;
			data[idx + 0] = val;
			data[idx + 1] = val;
			data[idx + 2] = val;

			xc += stepX;
		}
		yc += stepY;
	}

	img->save(std::string(output_file));
	std::cerr << "Generated " << img_w << "x" << img_h << " Voronoi (" << nCenters << " cells) -> " << output_file << std::endl;
	return EXIT_SUCCESS;
}

// ============================================================================
#ifndef DOCTEST_CONFIG_DISABLE
#include "doctest/doctest.h"

TEST_CASE("gen-voronoi: generates output with correct dimensions") {
	const char *tmpfile = "/tmp/texpack_test_voronoi.png";
	char *args[] = {
		(char*)"gen-voronoi",
		(char*)"-W", (char*)"64",
		(char*)"-H", (char*)"64",
		(char*)"-n", (char*)"16",
		(char*)tmpfile
	};
	int rc = tool_gen_voronoi_impl(8, args);
	CHECK_EQ(rc, EXIT_SUCCESS);

	std::ifstream fin(tmpfile);
	auto img = Stb::Image::loadFromStream(fin);
	REQUIRE(img->valid());
	CHECK_EQ(img->width(), 64);
	CHECK_EQ(img->height(), 64);
	remove(tmpfile);
}

TEST_CASE("gen-voronoi: output has variance") {
	const char *tmpfile = "/tmp/texpack_test_voronoi2.png";
	char *args[] = {
		(char*)"gen-voronoi",
		(char*)"-W", (char*)"64",
		(char*)"-H", (char*)"64",
		(char*)"-n", (char*)"8",
		(char*)tmpfile
	};
	int rc = tool_gen_voronoi_impl(8, args);
	CHECK_EQ(rc, EXIT_SUCCESS);

	std::ifstream fin(tmpfile);
	auto img = Stb::Image::loadFromStream(fin);
	unsigned char *data = (unsigned char *)img->data();
	int first = data[0];
	bool has_variance = false;
	for (int i = 3; i < 64 * 64 * 3; i += 3)
		if (data[i] != first) { has_variance = true; break; }
	CHECK(has_variance);
	remove(tmpfile);
}

TEST_CASE("gen-voronoi: min-distance reduces cell count") {
	auto c1 = generate_centers(100, 0.0f, 42);
	auto c2 = generate_centers(100, 0.2f, 42);
	CHECK_EQ((int)c1.size(), 100);
	CHECK_LT((int)c2.size(), 100);
}

#endif // DOCTEST_CONFIG_DISABLE
