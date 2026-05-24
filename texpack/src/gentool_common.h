#ifndef _GENTOOL_COMMON_H
#define _GENTOOL_COMMON_H

#include <cstdint>
#include <cmath>
#include <cstring>
#include <algorithm>

typedef int32_t  sInt;
typedef uint16_t sU16;
typedef uint32_t sU32;
typedef uint64_t sU64;
typedef int64_t  sS64;
typedef float    sF32;
typedef bool     sBool;

template<typename T> inline T sClamp(T a, T mn, T mx) { return std::max(mn, std::min(mx, a)); }
template<typename T> inline T sSquare(T a) { return a * a; }
template<typename T> inline void sSwap(T &a, T &b) { T t = a; a = b; b = t; }
template<typename T> inline T sMin(T a, T b) { return a < b ? a : b; }
template<typename T> inline T sMax(T a, T b) { return a > b ? a : b; }

inline float sFSqrt(float f) { return sqrtf(f); }
inline float sFAbs(float f) { return fabsf(f); }
inline float sFPow(float a, float b) { return powf(a, b); }
inline float sFInvSqrt(float f) { return 1.0f / sqrtf(f); }

void init_perlin();
sInt perlin_P(sInt i);
sF32 perlin_noise2(sInt x, sInt y, sInt maskx, sInt masky, sInt seed);
sF32 perlin_pnoise2(sInt x, sInt y, sInt maskx, sInt masky, sInt seed);

#endif // _GENTOOL_COMMON_H
