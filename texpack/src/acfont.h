
#ifndef _ACFONT_H
#define _ACFONT_H

#include <string>
#include <iosfwd>
#include "rectpack.h"

struct FntChar {
    int   x = 0, y = 0;
    int   width = 0, height = 0;
    float xoffset = 0, yoffset = 0;
    float xadvance = 0;
    int   page = 0;
    int   chnl = 15;
    bool  present = false;
};

struct FntCharset {
    std::string info_line;
    int lineHeight = 0, base = 0;
    int scaleW = 0, scaleH = 0;
    int pages = 1;
    int char_count = 0;
    FntChar chars[256];
};

// Parse from an already-open stream (text format only).
FntCharset parse_fnt(std::istream &in);

// Parse from a file path; auto-detects text vs XML format.
FntCharset parse_fnt(const std::string &path);

bool scale_font_descr(const IRect &rect, const std::string &in_file, const std::string &out_file);

#endif // _ACFONT_H
