
#ifndef _VTRIMMER_H
#define _VTRIMMER_H

#include <sys/types.h>
#include "stb/stb_image++.h"

// vertex_trimmer <imagefile> <threshold 0-255> <vertex_count 3-8> [options]
//
// Option | Type   | Default | Description
// -------+--------+---------+------------------------------------------------------------
//  -ax   | int    |    1    | Atlas tile count in x
//  -ay   | int    |    1    | Atlas tile count in y
//  -sx   | float  |   1.0   | Scale factor of final x-coordinates
//  -sy   | float  |   1.0   | Scale factor of final y-coordinates
//  -bx   | float  |   0.0   | Bias factor of final x-coordinate
//  -by   | float  |   0.0   | Bias factor of final y-coordinate
//  -h    | int    |   50    | Maximum convex hull size to reduce to before optimization
//  -sp   | int    |   16    | Sub-pixel division when generating the convex hull
//  -d    | int    |    0    | Number of times to initially dilate the image
//  -i    | int[n] |  NULL   | Index buffer. Used to optimize vertex ordering if provided.
// -------+--------+---------+------------------------------------------------------------

extern struct vertex_trimmer_opt_t {
  uint vertex_count;
  uint treshold;
  struct { float x,y; } scale;
  struct { float x,y; } bias;
  uint atlas_x;
  uint atlas_y;
  uint max_hull_size;
  int sub_pixel;
  uint dilate_count;
  uint indices[(8 - 2) * 3];
  bool use_index_buffer;
} vertex_trimmer_default_opt;

bool vertex_trimmer(const Stb::Image &image, vertex_trimmer_opt_t *opt);

#endif // _VTRIMMER_H
