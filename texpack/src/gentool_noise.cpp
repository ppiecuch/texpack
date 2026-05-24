// gen-perlin: Perlin noise texture generator
// Noise algorithm ported from ktg (public domain, Fabian Giesen)

#include "gentool.h"
#include "gentool_common.h"
#include "stb/stb_image++.h"
#include "getopt/getopt.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <iostream>
#include <fstream>
#include <vector>

enum NoiseMode {
	NOISE_PERLIN = 0,
	NOISE_VALUE  = 1,
};

static void gen_perlin_help() {
	std::cout << "Usage: texpack --tool gen-perlin [options] <output.png>\n\n";
	std::cout << "Generate a Perlin noise texture.\n\n";
	std::cout << "Options:\n";
	std::cout << "  -W, --width=N         Width (default 256, must be power of 2)\n";
	std::cout << "  -H, --height=N        Height (default 256, must be power of 2)\n";
	std::cout << "  -f, --frequency=N     Base frequency exponent (default 4 -> 16x16 grid)\n";
	std::cout << "  -o, --octaves=N       Octave count (default 6)\n";
	std::cout << "  -p, --persistence=F   Amplitude fadeoff per octave (default 0.5)\n";
	std::cout << "  -s, --seed=N          Random seed (default 0)\n";
	std::cout << "  -m, --mode=MODE       \"perlin\" (default) or \"value\"\n";
	std::cout << "  -a, --abs             Absolute value (ridged noise)\n";
	std::cout << "  -n, --normalize       Normalize output to full range\n";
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

#ifdef DOCTEST_CONFIG_DISABLE
int tool_gen_perlin(int argc, char *argv[])
#else
static int tool_gen_perlin_impl(int argc, char *argv[])
#endif
{
	int img_w = 256, img_h = 256;
	int freq = 4, octaves = 6, seed = 0;
	float persistence = 0.5f;
	NoiseMode mode = NOISE_PERLIN;
	bool use_abs = false, normalize = true;

	static const struct option opts[] = {
		{ "width",       required_argument, 0, 'W' },
		{ "height",      required_argument, 0, 'H' },
		{ "frequency",   required_argument, 0, 'f' },
		{ "octaves",     required_argument, 0, 'o' },
		{ "persistence", required_argument, 0, 'p' },
		{ "seed",        required_argument, 0, 's' },
		{ "mode",        required_argument, 0, 'm' },
		{ "abs",         0,                 0, 'a' },
		{ "normalize",   0,                 0, 'n' },
		{ "help",        0,                 0, 'u' },
		{ 0, 0, 0, 0 }
	};

	x_optind = 1;
	while (1) {
		int c = x_getopt_long(argc, argv, "W:H:f:o:p:s:m:anu", opts, 0);
		if (c == -1) break;
		switch (c) {
		case 'W': img_w = atoi(x_optarg); break;
		case 'H': img_h = atoi(x_optarg); break;
		case 'f': freq = atoi(x_optarg); break;
		case 'o': octaves = atoi(x_optarg); break;
		case 'p': persistence = atof(x_optarg); break;
		case 's': seed = atoi(x_optarg); break;
		case 'm':
			if (strcmp(x_optarg, "perlin") == 0) mode = NOISE_PERLIN;
			else if (strcmp(x_optarg, "value") == 0) mode = NOISE_VALUE;
			else { std::cerr << "Unknown mode: " << x_optarg << std::endl; return EXIT_FAILURE; }
			break;
		case 'a': use_abs = true; break;
		case 'n': normalize = true; break;
		case 'u': gen_perlin_help(); return EXIT_SUCCESS;
		default: break;
		}
	}

	if (x_optind >= argc) {
		std::cerr << "Missing output filename\n";
		gen_perlin_help();
		return EXIT_FAILURE;
	}
	const char *output_file = argv[x_optind];

	if (!is_power_of_2(img_w) || !is_power_of_2(img_h)) {
		std::cerr << "Width and height must be powers of 2\n";
		return EXIT_FAILURE;
	}

	init_perlin();

	int shiftX = floor_log2(img_w);
	int shiftY = floor_log2(img_h);

	sInt pseed = perlin_P(seed);

	sF32 scaling;
	if (normalize)
		scaling = (persistence - 1.0f) / (sFPow(persistence, octaves) - 1.0f);
	else
		scaling = sMin(1.0f, 1.0f / persistence);

	sInt offset;
	if (use_abs) {
		offset = 0;
		scaling *= (1 << 24);
	} else {
		offset = 1 << 23;
		scaling *= (1 << 23);
	}

	sInt offsX = (1 << (16 - shiftX + freq)) >> 1;
	sInt offsY = (1 << (16 - shiftY + freq)) >> 1;

	auto img = Stb::Image::createNew(img_w, img_h, Stb::Image::RGB);

	unsigned char *data = (unsigned char *)img->data();
	for (int y = 0; y < img_h; y++) {
		for (int x = 0; x < img_w; x++) {
			sInt n = offset;
			sF32 s = scaling;

			sInt px = (x << (16 - shiftX + freq)) + offsX;
			sInt py = (y << (16 - shiftY + freq)) + offsY;
			sInt mx = (1 << freq) - 1;
			sInt my = (1 << freq) - 1;

			for (int i = 0; i < octaves; i++) {
				sF32 nv = (mode == NOISE_VALUE)
					? perlin_noise2(px, py, mx, my, pseed)
					: perlin_pnoise2(px, py, mx, my, pseed);
				if (use_abs) nv = sFAbs(nv);
				n += nv * s;
				s *= persistence;
				px += px;
				py += py;
				mx += mx + 1;
				my += my + 1;
			}

			// Map from [0, 1<<24] to [0, 255]
			int val = sClamp<int>((n >> 16) & 0xFF, 0, 255);
			int idx = (y * img_w + x) * 3;
			data[idx + 0] = val;
			data[idx + 1] = val;
			data[idx + 2] = val;
		}
	}

	img->save(std::string(output_file));
	std::cerr << "Generated " << img_w << "x" << img_h << " Perlin noise -> " << output_file << std::endl;
	return EXIT_SUCCESS;
}

// ============================================================================
#ifndef DOCTEST_CONFIG_DISABLE
#include "doctest/doctest.h"
#include <cstdio>

TEST_CASE("gen-perlin: generates output file with correct dimensions") {
	const char *tmpfile = "/tmp/texpack_test_perlin.png";
	char *args[] = {
		(char*)"gen-perlin",
		(char*)"-W", (char*)"128",
		(char*)"-H", (char*)"64",
		(char*)"-s", (char*)"42",
		(char*)tmpfile
	};
	int rc = tool_gen_perlin_impl(8, args);
	CHECK_EQ(rc, EXIT_SUCCESS);

	std::ifstream fin(tmpfile);
	auto img = Stb::Image::loadFromStream(fin);
	REQUIRE(img->valid());
	CHECK_EQ(img->width(), 128);
	CHECK_EQ(img->height(), 64);
	remove(tmpfile);
}

TEST_CASE("gen-perlin: output has variance (not uniform)") {
	const char *tmpfile = "/tmp/texpack_test_perlin2.png";
	char *args[] = {
		(char*)"gen-perlin",
		(char*)"-W", (char*)"64",
		(char*)"-H", (char*)"64",
		(char*)tmpfile
	};
	int rc = tool_gen_perlin_impl(6, args);
	CHECK_EQ(rc, EXIT_SUCCESS);

	std::ifstream fin(tmpfile);
	auto img = Stb::Image::loadFromStream(fin);
	REQUIRE(img->valid());

	unsigned char *data = (unsigned char *)img->data();
	int first = data[0];
	bool has_variance = false;
	for (int i = 3; i < 64 * 64 * 3; i += 3) {
		if (data[i] != first) { has_variance = true; break; }
	}
	CHECK(has_variance);
	remove(tmpfile);
}

TEST_CASE("gen-perlin: same seed produces same output") {
	const char *f1 = "/tmp/texpack_test_perlin_s1.png";
	const char *f2 = "/tmp/texpack_test_perlin_s2.png";
	char *a1[] = { (char*)"gp", (char*)"-W", (char*)"32", (char*)"-H", (char*)"32", (char*)"-s", (char*)"99", (char*)f1 };
	char *a2[] = { (char*)"gp", (char*)"-W", (char*)"32", (char*)"-H", (char*)"32", (char*)"-s", (char*)"99", (char*)f2 };

	tool_gen_perlin_impl(8, a1);
	tool_gen_perlin_impl(8, a2);

	std::ifstream fin1(f1), fin2(f2);
	auto img1 = Stb::Image::loadFromStream(fin1);
	auto img2 = Stb::Image::loadFromStream(fin2);

	bool same = memcmp(img1->data(), img2->data(), 32 * 32 * 3) == 0;
	CHECK(same);

	remove(f1); remove(f2);
}

#endif // DOCTEST_CONFIG_DISABLE
