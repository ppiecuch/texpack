// Perlin noise infrastructure, ported from ktg (public domain, Fabian Giesen)

#include "gentool_common.h"
#include <cstdlib>

static sU16 Ptable[4096];
static sU32 *Ptemp;
static bool perlin_initialized = false;

static int InitPerlinCompare(const void *e1, const void *e2)
{
	unsigned i1 = Ptemp[*((sU16 *) e1)];
	unsigned i2 = Ptemp[*((sU16 *) e2)];
	return i1 - i2;
}

void init_perlin()
{
	if (perlin_initialized) return;

	sU32 seed = 0x93638245u;
	Ptemp = new sU32[4096];

	for (sInt i = 0; i < 4096; i++) {
		Ptemp[i] = seed;
		seed = (seed << 1) ^ ((seed & 0x80000000u) ? 0xc0000401u : 0);
	}

	for (sInt i = 0; i < 4096; i++)
		Ptable[i] = i;

	qsort(Ptable, 4096, sizeof(*Ptable), InitPerlinCompare);

	delete[] Ptemp;
	Ptemp = 0;
	perlin_initialized = true;
}

sInt perlin_P(sInt i)
{
	return Ptable[i & 4095];
}

static sF32 PGradient2(sInt hash, sF32 x, sF32 y)
{
	hash &= 7;
	sF32 u = hash < 4 ? x : y;
	sF32 v = hash < 4 ? y : x;
	return ((hash & 1) ? -u : u) + ((hash & 2) ? -2.0f * v : 2.0f * v);
}

static sF32 SmoothStep(sF32 x)
{
	return x * x * x * (10 + x * (6 * x - 15));
}

static sF32 LerpF(sF32 t, sF32 a, sF32 b)
{
	return a + t * (b - a);
}

sF32 perlin_noise2(sInt x, sInt y, sInt maskx, sInt masky, sInt seed)
{
	static const sInt M = 0x10000;

	sInt X = x >> 16, Y = y >> 16;
	sF32 fx = (x & (M - 1)) / 65536.0f;
	sF32 fy = (y & (M - 1)) / 65536.0f;
	sF32 u = SmoothStep(fx);
	sF32 v = SmoothStep(fy);
	maskx &= 4095;
	masky &= 4095;

	return
		LerpF(v,
			LerpF(u,
				(perlin_P(((X + 0) & maskx) + perlin_P(((Y + 0) & masky)) + seed)) / 2047.5f - 1.0f,
				(perlin_P(((X + 1) & maskx) + perlin_P(((Y + 0) & masky)) + seed)) / 2047.5f - 1.0f),
			LerpF(u,
				(perlin_P(((X + 0) & maskx) + perlin_P(((Y + 1) & masky)) + seed)) / 2047.5f - 1.0f,
				(perlin_P(((X + 1) & maskx) + perlin_P(((Y + 1) & masky)) + seed)) / 2047.5f - 1.0f));
}

sF32 perlin_pnoise2(sInt x, sInt y, sInt maskx, sInt masky, sInt seed)
{
	static const sInt M = 0x10000;
	static const sF32 S = sFInvSqrt(5.0f);

	sInt X = x >> 16, Y = y >> 16;
	sF32 fx = (x & (M - 1)) / 65536.0f;
	sF32 fy = (y & (M - 1)) / 65536.0f;
	sF32 u = SmoothStep(fx);
	sF32 v = SmoothStep(fy);
	maskx &= 4095;
	masky &= 4095;

	return S *
		LerpF(v,
			LerpF(u,
				PGradient2((perlin_P(((X + 0) & maskx) + perlin_P(((Y + 0) & masky)) + seed)), fx, fy),
				PGradient2((perlin_P(((X + 1) & maskx) + perlin_P(((Y + 0) & masky)) + seed)), fx - 1.0f, fy)),
			LerpF(u,
				PGradient2((perlin_P(((X + 0) & maskx) + perlin_P(((Y + 1) & masky)) + seed)), fx, fy - 1.0f),
				PGradient2((perlin_P(((X + 1) & maskx) + perlin_P(((Y + 1) & masky)) + seed)), fx - 1.0f, fy - 1.0f)));
}

// ============================================================================
#ifndef DOCTEST_CONFIG_DISABLE
#include "doctest/doctest.h"

TEST_CASE("perlin: init produces valid permutation") {
	init_perlin();
	bool seen[4096] = {};
	for (int i = 0; i < 4096; i++) {
		int v = perlin_P(i);
		CHECK_GE(v, 0);
		CHECK_LT(v, 4096);
		seen[v] = true;
	}
	for (int i = 0; i < 4096; i++)
		CHECK(seen[i]);
}

TEST_CASE("perlin: pnoise2 values in reasonable range") {
	init_perlin();
	for (int i = 0; i < 1000; i++) {
		sInt x = (i * 7919) & 0xFFFFF;
		sInt y = (i * 6271) & 0xFFFFF;
		sF32 v = perlin_pnoise2(x, y, 15, 15, 0);
		CHECK_GT(v, -2.0f);
		CHECK_LT(v, 2.0f);
	}
}

TEST_CASE("perlin: noise2 values in [-1, 1]") {
	init_perlin();
	for (int i = 0; i < 1000; i++) {
		sInt x = (i * 3571) & 0xFFFFF;
		sInt y = (i * 4219) & 0xFFFFF;
		sF32 v = perlin_noise2(x, y, 15, 15, 0);
		CHECK_GE(v, -1.0f);
		CHECK_LE(v, 1.0f);
	}
}

#endif // DOCTEST_CONFIG_DISABLE
