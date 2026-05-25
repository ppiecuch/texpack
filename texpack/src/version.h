#pragma once

// texpack version — bump manually on each release.
// Format: MAJOR.MINOR.PATCH
#define TEXPACK_VERSION_MAJOR 0
#define TEXPACK_VERSION_MINOR 9
#define TEXPACK_VERSION_PATCH 17

// Cat file format revision — increment when the .cat layout changes.
// Readers can reject or adapt to unknown format versions.
#define TEXPACK_CAT_FORMAT    2    // 1 = legacy flat fields; 2 = I;/H; tagged lines

// Convenience string macros
#define _TEXPACK_STR2(x)    #x
#define _TEXPACK_STR(x)     _TEXPACK_STR2(x)
#define TEXPACK_VERSION_STRING \
    _TEXPACK_STR(TEXPACK_VERSION_MAJOR) "." \
    _TEXPACK_STR(TEXPACK_VERSION_MINOR) "." \
    _TEXPACK_STR(TEXPACK_VERSION_PATCH)
