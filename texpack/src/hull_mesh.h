#pragma once

#include <vector>
#include "stb/stb_image++.h"

// Hull vertex in normalized [0..1] sprite-local UV space.
// (0,0) = top-left corner of the sprite bounding box.
struct HullVert {
    float u, v;
};

// A convex hull polygon with fan triangulation for one sprite.
//
// The polygon is stored in CCW order with N vertices (3 <= N <= 8).
// Fan triangulation from v[0]: triangles are
//   (v[0], v[1], v[2]), (v[0], v[2], v[3]), ..., (v[0], v[N-2], v[N-1])
// Index count = 3 * (N - 2).
struct HullMesh {
    std::vector<HullVert> verts;    // hull polygon vertices (normalized sprite UV)
    std::vector<int>      indices;  // fan triangle indices (size = 3*(N-2))

    bool empty()      const { return verts.empty(); }
    int  tri_count()  const { return (int)indices.size() / 3; }
    int  vert_count() const { return (int)verts.size(); }
};

// Options for hull computation (mirrors vertex_trimmer_opt_t subset).
struct HullMeshOpt {
    int  threshold   = 0;    // alpha threshold 0-255
    int  vertex_count = 4;   // target polygon vertex count (3-8)
    int  max_hull_size = 50; // pre-simplification hull size limit
    int  sub_pixel   = 16;   // sub-pixel sampling subdivisions
    int  dilate_count = 0;   // number of alpha dilation passes before hull
};

// Compute a convex hull mesh for the given image.
// Returns empty HullMesh if the image has no alpha channel or is too simple.
HullMesh compute_hull_mesh(const Stb::ImagePtr &img, const HullMeshOpt &opt = HullMeshOpt{});

// Build fan triangulation indices for a polygon of vertex_count vertices.
// Result has 3*(vertex_count-2) entries.
std::vector<int> fan_triangulate(int vertex_count);

// Draw hull polygon outline on img at atlas position (ox,oy) covering w×h pixels.
// Hull UV coords [0..1] are mapped to that rectangle.
void draw_hull_outline(const Stb::ImagePtr &img, const HullMesh &hm,
                       int ox, int oy, int w, int h, uint32_t color);

// Draw fan triangulation edges on img at atlas position (ox,oy) covering w×h pixels.
void draw_hull_triangulation(const Stb::ImagePtr &img, const HullMesh &hm,
                              int ox, int oy, int w, int h, uint32_t color);
