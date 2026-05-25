#include "hull_mesh.h"
#include "utils/convexhull.h"

#include <cstring>
#include <algorithm>
#include <cmath>

typedef unsigned char ubyte;

// ---------------------------------------------------------------------------
// Build a convex hull from the alpha boundary pixels of img.
// Reuses the same scan-line boundary detection as vtrimmer.cpp.
// ---------------------------------------------------------------------------
static ConvexHull build_alpha_hull(const Stb::ImagePtr &img,
                                   int threshold, int sub_pixel)
{
    ConvexHull hull;

    const int w = img->width();
    const int h = img->height();
    const ubyte *pixels = (const ubyte *)img->data();

    const float threshold_f = (float)threshold;
    const float off_x       = 0.5f * (w - 1);
    const float off_y       = 0.5f * (h - 1);
    const float corner_off_x = 0.5f * w;
    const float corner_off_y = 0.5f * h;

    // Corner pixels
    if (pixels[0]                     > threshold) hull.InsertPoint(float2(-corner_off_x, -corner_off_y));
    if (pixels[w - 1]                 > threshold) hull.InsertPoint(float2( corner_off_x, -corner_off_y));
    if (pixels[(h - 1) * w]           > threshold) hull.InsertPoint(float2(-corner_off_x,  corner_off_y));
    if (pixels[(h - 1) * w + (w - 1)] > threshold) hull.InsertPoint(float2( corner_off_x,  corner_off_y));

    // Top edge
    const ubyte *top_row = pixels;
    for (int x = 0; x < w - 1; ++x) {
        int c0 = top_row[x], c1 = top_row[x + 1];
        if ((c0 > threshold) != (c1 > threshold)) {
            float sub_x = ((float)threshold_f - c0) / (float)(c1 - c0);
            hull.InsertPoint(float2(x - off_x + sub_x, -corner_off_y));
        }
    }
    // Bottom edge
    const ubyte *bot_row = pixels + (h - 1) * w;
    for (int x = 0; x < w - 1; ++x) {
        int c0 = bot_row[x], c1 = bot_row[x + 1];
        if ((c0 > threshold) != (c1 > threshold)) {
            float sub_x = ((float)threshold_f - c0) / (float)(c1 - c0);
            hull.InsertPoint(float2(x - off_x + sub_x, corner_off_y));
        }
    }
    // Left edge
    for (int y = 0; y < h - 1; ++y) {
        int c0 = pixels[y * w], c1 = pixels[(y + 1) * w];
        if ((c0 > threshold) != (c1 > threshold)) {
            float sub_y = ((float)threshold_f - c0) / (float)(c1 - c0);
            hull.InsertPoint(float2(-corner_off_x, y - off_y + sub_y));
        }
    }
    // Right edge
    for (int y = 0; y < h - 1; ++y) {
        int c0 = pixels[y * w + (w - 1)], c1 = pixels[(y + 1) * w + (w - 1)];
        if ((c0 > threshold) != (c1 > threshold)) {
            float sub_y = ((float)threshold_f - c0) / (float)(c1 - c0);
            hull.InsertPoint(float2(corner_off_x, y - off_y + sub_y));
        }
    }

    // Interior boundary via bilinear sub-pixel scan (same as vtrimmer)
    for (int y = 0; y < h - 1; ++y) {
        const ubyte *row0 = pixels + y * w;
        const ubyte *row1 = pixels + (y + 1) * w;

        for (int x = 0; x < w - 1; ++x) {
            int c00 = row0[x], c01 = row0[x + 1];
            int c10 = row1[x], c11 = row1[x + 1];

            int cnt = (c00 > threshold) + (c01 > threshold)
                    + (c10 > threshold) + (c11 > threshold);
            if (cnt == 0 || cnt == 4)
                continue;

            float d00 = (float)c00, d01 = (float)c01;
            float d10 = (float)c10, d11 = (float)c11;

            for (int n = 0; n <= sub_pixel; ++n) {
                float f0 = (float)n / (float)sub_pixel;
                float f1 = 1.0f - f0;

                float x0 = d00 * f1 + d10 * f0;
                float x1 = d01 * f1 + d11 * f0;
                if ((x0 > threshold_f) != (x1 > threshold_f)) {
                    float sub_x = (threshold_f - x0) / (x1 - x0);
                    hull.InsertPoint(float2(x - off_x + sub_x, y - off_y + f0));
                }
                float y0 = d00 * f1 + d01 * f0;
                float y1 = d10 * f1 + d11 * f0;
                if ((y0 > threshold_f) != (y1 > threshold_f)) {
                    float sub_y = (threshold_f - y0) / (y1 - y0);
                    hull.InsertPoint(float2(x - off_x + f0, y - off_y + sub_y));
                }
            }
        }
    }

    return hull;
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

std::vector<int> fan_triangulate(int vertex_count)
{
    std::vector<int> idx;
    if (vertex_count < 3) return idx;
    idx.reserve(3 * (vertex_count - 2));
    for (int i = 1; i < vertex_count - 1; ++i) {
        idx.push_back(0);
        idx.push_back(i);
        idx.push_back(i + 1);
    }
    return idx;
}

// Manually extract a single channel from an n-channel image into a new ALPHA image.
// channel_index is 0-based. For RGBA use channel_index=3 (alpha).
static Stb::ImagePtr extract_channel(const Stb::ImagePtr &src, uint channel_index)
{
    const uint ch  = src->bytesPerPixel();
    const int  w   = src->width(), h = src->height();
    auto dst = Stb::Image::createNew(w, h, Stb::Image::ALPHA);
    const ubyte *s = (const ubyte *)src->data();
    ubyte       *d = (ubyte *)dst->data();
    for (int i = 0, n = w * h; i < n; ++i)
        d[i] = s[i * (int)ch + (int)channel_index];
    return dst;
}

HullMesh compute_hull_mesh(const Stb::ImagePtr &img, const HullMeshOpt &opt)
{
    HullMesh result;

    if (!img || img->width() < 2 || img->height() < 2)
        return result;

    // Extract single-channel alpha image.
    // Avoid remove_channels() which has a broken bpc heuristic for 8-bit multi-channel images.
    Stb::ImagePtr alpha_img;
    const uint ch = img->bytesPerPixel();
    if (ch == 4)
        alpha_img = extract_channel(img, 3);   // A channel of RGBA
    else if (ch == 3)
        alpha_img = img->gray_scale();         // luminance proxy
    else if (ch == 2)
        alpha_img = extract_channel(img, 1);   // A channel of LA
    else if (ch == 1)
        alpha_img = img;
    else
        return result;

    // Optional dilation passes
    for (int d = 0; d < opt.dilate_count; ++d)
        alpha_img = alpha_img->dilate();

    // Build convex hull
    ConvexHull hull = build_alpha_hull(alpha_img, opt.threshold, opt.sub_pixel);

    if (hull.GetCount() < 3)
        return result;

    // Reduce to max_hull_size if needed
    while ((int)hull.GetCount() > opt.max_hull_size)
        if (!hull.RemoveLeastRelevantEdge())
            break;

    // Find optimal simplified polygon
    const int n = std::max(3, std::min(8, opt.vertex_count));
    float2 poly[8];
    const uint actual = hull.FindOptimalPolygon(poly, (uint)n);

    if (actual < 3)
        return result;

    // Convert from center-origin pixel coords to normalized [0..1] UV.
    // ConvexHull uses coords in range [-w/2 .. w/2] x [-h/2 .. h/2].
    const float w = (float)alpha_img->width();
    const float h = (float)alpha_img->height();

    result.verts.resize(actual);
    for (uint i = 0; i < actual; ++i) {
        result.verts[i].u = (poly[i].x + w * 0.5f) / w;
        result.verts[i].v = (poly[i].y + h * 0.5f) / h;
    }

    // Fan triangulation
    result.indices = fan_triangulate((int)actual);

    return result;
}

// ============================================================================
// Debug drawing helpers
// ============================================================================

// Bresenham line — clips to image bounds, writes color to every pixel on line.
static void draw_line_on(const Stb::ImagePtr &img,
                         int x0, int y0, int x1, int y1, uint32_t color)
{
    const int W = img->width(), H = img->height();
    int dx =  abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (x0 >= 0 && y0 >= 0 && x0 < W && y0 < H)
            img->pixel((uint)x0, (uint)y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void draw_hull_outline(const Stb::ImagePtr &img, const HullMesh &hm,
                       int ox, int oy, int w, int h, uint32_t color)
{
    const int n = hm.vert_count();
    if (n < 3) return;
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        int x0 = ox + (int)(hm.verts[i].u * (float)(w - 1) + 0.5f);
        int y0 = oy + (int)(hm.verts[i].v * (float)(h - 1) + 0.5f);
        int x1 = ox + (int)(hm.verts[j].u * (float)(w - 1) + 0.5f);
        int y1 = oy + (int)(hm.verts[j].v * (float)(h - 1) + 0.5f);
        draw_line_on(img, x0, y0, x1, y1, color);
    }
}

void draw_hull_triangulation(const Stb::ImagePtr &img, const HullMesh &hm,
                              int ox, int oy, int w, int h, uint32_t color)
{
    if (hm.indices.empty()) return;
    auto px = [&](const HullVert &v) -> int { return ox + (int)(v.u * (float)(w - 1) + 0.5f); };
    auto py = [&](const HullVert &v) -> int { return oy + (int)(v.v * (float)(h - 1) + 0.5f); };
    for (int t = 0; t < hm.tri_count(); ++t) {
        const HullVert &a = hm.verts[hm.indices[t * 3 + 0]];
        const HullVert &b = hm.verts[hm.indices[t * 3 + 1]];
        const HullVert &c = hm.verts[hm.indices[t * 3 + 2]];
        draw_line_on(img, px(a), py(a), px(b), py(b), color);
        draw_line_on(img, px(b), py(b), px(c), py(c), color);
        draw_line_on(img, px(c), py(c), px(a), py(a), color);
    }
}


#ifndef DOCTEST_CONFIG_DISABLE
#include "doctest/doctest.h"

#include <cmath>

// ---------------------------------------------------------------------------
// Helpers for image creation
// ---------------------------------------------------------------------------

// Create an RGBA image of given size.  Each pixel is 4 bytes: R G B A.
// We set only the alpha channel to indicate opacity for hull detection.
static Stb::ImagePtr make_rgba(int w, int h)
{
    auto img = Stb::Image::createNew(w, h, Stb::Image::RGBA);
    memset(img->data(), 0, (size_t)w * h * 4);
    return img;
}

// Set every pixel's alpha to `a` (0-255) and RGB to white.
static void fill_alpha(const Stb::ImagePtr &img, unsigned char a)
{
    int w = img->width(), h = img->height();
    unsigned char *d = (unsigned char *)img->data();
    for (int i = 0; i < w * h; ++i) {
        d[i * 4 + 0] = 255;
        d[i * 4 + 1] = 255;
        d[i * 4 + 2] = 255;
        d[i * 4 + 3] = a;
    }
}

// Set the alpha of a single pixel.
static void set_alpha(const Stb::ImagePtr &img, int x, int y, unsigned char a)
{
    unsigned char *d = (unsigned char *)img->data();
    d[(y * img->width() + x) * 4 + 3] = a;
}

// Fill a disc centred at (cx,cy) with radius r as opaque; rest transparent.
static void fill_circle(const Stb::ImagePtr &img, int cx, int cy, int r)
{
    int w = img->width(), h = img->height();
    unsigned char *d = (unsigned char *)img->data();
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float dx = (float)(x - cx), dy = (float)(y - cy);
            unsigned char a = (dx*dx + dy*dy <= (float)(r*r)) ? 255 : 0;
            d[(y * w + x) * 4 + 3] = a;
        }
}

// Create a 1-channel (alpha/grayscale) image and fill with value v.
static Stb::ImagePtr make_gray(int w, int h, unsigned char v = 0)
{
    auto img = Stb::Image::createNew(w, h, Stb::Image::ALPHA);
    memset(img->data(), v, (size_t)w * h);
    return img;
}

// ---------------------------------------------------------------------------
// fan_triangulate
// ---------------------------------------------------------------------------

TEST_CASE("fan_triangulate: degenerate vertex counts produce empty result") {
    CHECK(fan_triangulate(0).empty());
    CHECK(fan_triangulate(1).empty());
    CHECK(fan_triangulate(2).empty());
}

TEST_CASE("fan_triangulate: triangle (3 verts) → 1 triangle, 3 indices") {
    auto idx = fan_triangulate(3);
    REQUIRE(idx.size() == 3u);
    CHECK(idx[0] == 0); CHECK(idx[1] == 1); CHECK(idx[2] == 2);
}

TEST_CASE("fan_triangulate: quad (4 verts) → 2 triangles, 6 indices") {
    auto idx = fan_triangulate(4);
    REQUIRE(idx.size() == 6u);
    // first triangle
    CHECK(idx[0] == 0); CHECK(idx[1] == 1); CHECK(idx[2] == 2);
    // second triangle
    CHECK(idx[3] == 0); CHECK(idx[4] == 2); CHECK(idx[5] == 3);
}

TEST_CASE("fan_triangulate: pentagon (5 verts) → 3 triangles") {
    auto idx = fan_triangulate(5);
    REQUIRE(idx.size() == 9u);
    for (int t = 0; t < 3; ++t)
        CHECK(idx[t * 3] == 0);  // pivot is always vertex 0
}

TEST_CASE("fan_triangulate: index count formula: 3*(N-2)") {
    for (int n = 3; n <= 8; ++n) {
        auto idx = fan_triangulate(n);
        CHECK((int)idx.size() == 3 * (n - 2));
    }
}

TEST_CASE("fan_triangulate: all indices in valid range [0, N-1]") {
    for (int n = 3; n <= 8; ++n) {
        auto idx = fan_triangulate(n);
        for (int i : idx) {
            CHECK(i >= 0);
            CHECK(i < n);
        }
    }
}

TEST_CASE("fan_triangulate: every first index in each triple is 0 (pivot)") {
    for (int n = 3; n <= 8; ++n) {
        auto idx = fan_triangulate(n);
        int tri_count = (n - 2);
        for (int t = 0; t < tri_count; ++t)
            CHECK(idx[t * 3] == 0);
    }
}

TEST_CASE("fan_triangulate: consecutive shared edges (winding walk)") {
    // For a fan from v0: tri_k = (0, k+1, k+2)
    for (int n = 4; n <= 8; ++n) {
        auto idx = fan_triangulate(n);
        int tri_count = n - 2;
        for (int t = 0; t < tri_count; ++t) {
            CHECK(idx[t * 3 + 1] == t + 1);
            CHECK(idx[t * 3 + 2] == t + 2);
        }
    }
}

// ---------------------------------------------------------------------------
// HullMesh struct
// ---------------------------------------------------------------------------

TEST_CASE("HullMesh: default-constructed is empty") {
    HullMesh hm;
    CHECK(hm.empty());
    CHECK(hm.tri_count()  == 0);
    CHECK(hm.vert_count() == 0);
}

TEST_CASE("HullMesh: populated mesh reports correct counts") {
    HullMesh hm;
    hm.verts   = {{0.f,0.f},{1.f,0.f},{0.5f,1.f}};  // triangle
    hm.indices = fan_triangulate(3);
    CHECK(!hm.empty());
    CHECK(hm.vert_count() == 3);
    CHECK(hm.tri_count()  == 1);
}

TEST_CASE("HullMesh: tri_count == vert_count - 2 for a convex polygon") {
    for (int n = 3; n <= 8; ++n) {
        HullMesh hm;
        hm.verts.resize((size_t)n);
        hm.indices = fan_triangulate(n);
        CHECK(hm.tri_count() == n - 2);
    }
}

// ---------------------------------------------------------------------------
// compute_hull_mesh: degenerate inputs
// ---------------------------------------------------------------------------

TEST_CASE("compute_hull_mesh: null image returns empty mesh") {
    HullMesh hm = compute_hull_mesh(nullptr);
    CHECK(hm.empty());
}

TEST_CASE("compute_hull_mesh: 1x1 image returns empty mesh (too small)") {
    auto img = Stb::Image::createNew(1, 1, Stb::Image::RGBA);
    fill_alpha(img, 255);
    HullMesh hm = compute_hull_mesh(img);
    CHECK(hm.empty());
}

TEST_CASE("compute_hull_mesh: fully transparent image returns empty mesh") {
    auto img = make_rgba(32, 32);
    // all alpha = 0 already from make_rgba
    HullMesh hm = compute_hull_mesh(img);
    CHECK(hm.empty());
}

TEST_CASE("compute_hull_mesh: single opaque pixel in transparent image → tiny but valid hull") {
    auto img = make_rgba(16, 16);
    set_alpha(img, 8, 8, 255);
    // Sub-pixel sampling (default sub_pixel=16) generates boundary transitions
    // around the single opaque pixel, producing a small but valid hull.
    HullMesh hm = compute_hull_mesh(img);
    // Result may be non-empty; if non-empty it must be valid.
    if (!hm.empty()) {
        CHECK(hm.vert_count() >= 3);
        CHECK(hm.vert_count() <= 8);
        CHECK(hm.tri_count()  == hm.vert_count() - 2);
    }
}

// ---------------------------------------------------------------------------
// compute_hull_mesh: fully opaque rectangle
// ---------------------------------------------------------------------------

TEST_CASE("compute_hull_mesh: fully opaque RGBA image → non-empty hull") {
    auto img = make_rgba(32, 32);
    fill_alpha(img, 255);
    HullMesh hm = compute_hull_mesh(img);
    CHECK(!hm.empty());
}

TEST_CASE("compute_hull_mesh: fully opaque image → hull vertices in [0,1]") {
    auto img = make_rgba(32, 32);
    fill_alpha(img, 255);
    HullMesh hm = compute_hull_mesh(img);
    for (const auto &v : hm.verts) {
        CHECK(v.u >= 0.f); CHECK(v.u <= 1.f);
        CHECK(v.v >= 0.f); CHECK(v.v <= 1.f);
    }
}

TEST_CASE("compute_hull_mesh: fully opaque image → fan indices are valid") {
    auto img = make_rgba(32, 32);
    fill_alpha(img, 255);
    HullMesh hm = compute_hull_mesh(img);
    REQUIRE(!hm.empty());
    int N = hm.vert_count();
    REQUIRE(N >= 3);
    for (int idx : hm.indices) {
        CHECK(idx >= 0);
        CHECK(idx < N);
    }
    CHECK((int)hm.indices.size() == 3 * (N - 2));
}

TEST_CASE("compute_hull_mesh: fully opaque image → default vertex_count=4 polygon") {
    auto img = make_rgba(32, 32);
    fill_alpha(img, 255);
    HullMeshOpt opt;
    opt.vertex_count = 4;
    HullMesh hm = compute_hull_mesh(img, opt);
    REQUIRE(!hm.empty());
    // A filled rectangle hull should reduce to 4 (or fewer if shape is trivial)
    CHECK(hm.vert_count() <= 4);
    CHECK(hm.vert_count() >= 3);
}

// ---------------------------------------------------------------------------
// compute_hull_mesh: vertex count control
// ---------------------------------------------------------------------------

TEST_CASE("compute_hull_mesh: vertex_count=3 clamps result to triangle") {
    auto img = make_rgba(64, 64);
    fill_circle(img, 32, 32, 28);
    HullMeshOpt opt;
    opt.vertex_count  = 3;
    opt.max_hull_size = 16;  // cap pre-simplification to keep FindOptimalPolygon fast
    HullMesh hm = compute_hull_mesh(img, opt);
    REQUIRE(!hm.empty());
    CHECK(hm.vert_count() == 3);
    CHECK(hm.tri_count()  == 1);
}

TEST_CASE("compute_hull_mesh: vertex_count=8 allows up to 8 verts") {
    auto img = make_rgba(64, 64);
    fill_circle(img, 32, 32, 28);
    HullMeshOpt opt;
    opt.vertex_count  = 8;
    opt.max_hull_size = 16;  // cap pre-simplification to keep FindOptimalPolygon fast
    HullMesh hm = compute_hull_mesh(img, opt);
    REQUIRE(!hm.empty());
    CHECK(hm.vert_count() >= 3);
    CHECK(hm.vert_count() <= 8);
}

TEST_CASE("compute_hull_mesh: vertex_count clamped to [3,8]") {
    // Values outside [3,8] should be clamped internally
    auto img = make_rgba(32, 32);
    fill_alpha(img, 255);

    HullMeshOpt opt_low;  opt_low.vertex_count  = 1;
    HullMeshOpt opt_high; opt_high.vertex_count = 20;

    HullMesh hm_low  = compute_hull_mesh(img, opt_low);
    HullMesh hm_high = compute_hull_mesh(img, opt_high);

    if (!hm_low.empty())  CHECK(hm_low.vert_count()  >= 3);
    if (!hm_high.empty()) CHECK(hm_high.vert_count() <= 8);
}

// ---------------------------------------------------------------------------
// compute_hull_mesh: circular sprite approximation
// ---------------------------------------------------------------------------

TEST_CASE("compute_hull_mesh: circle sprite hull wraps the disc") {
    // A 64x64 image with a circle of radius 28.
    // The hull should have vertices that are all outside the disc edge or on it.
    auto img = make_rgba(64, 64);
    fill_circle(img, 32, 32, 28);

    HullMeshOpt opt;
    opt.vertex_count  = 8;
    opt.max_hull_size = 16;  // cap to keep FindOptimalPolygon(n=16,k=8) fast (C(16,8)=12870)
    HullMesh hm = compute_hull_mesh(img, opt);
    REQUIRE(!hm.empty());

    // All vertices must be within [0,1]
    for (const auto &v : hm.verts) {
        CHECK(v.u >= 0.f); CHECK(v.u <= 1.f);
        CHECK(v.v >= 0.f); CHECK(v.v <= 1.f);
    }

    // Hull should be smaller than the full bounding box for a circular disc
    // (all corners of the bounding box are transparent for a circle inscribed
    //  in the box, so the hull shouldn't reach UV (0,0) or (1,1) exactly).
    bool any_corner = false;
    for (const auto &v : hm.verts)
        if (v.u < 0.05f && v.v < 0.05f) any_corner = true;
    CHECK(!any_corner);
}

// ---------------------------------------------------------------------------
// compute_hull_mesh: grayscale (1-channel) input
// ---------------------------------------------------------------------------

TEST_CASE("compute_hull_mesh: grayscale fully opaque image → non-empty hull") {
    auto img = make_gray(32, 32, 255);
    HullMesh hm = compute_hull_mesh(img);
    CHECK(!hm.empty());
}

TEST_CASE("compute_hull_mesh: grayscale fully transparent image → empty hull") {
    auto img = make_gray(32, 32, 0);
    HullMesh hm = compute_hull_mesh(img);
    CHECK(hm.empty());
}

// ---------------------------------------------------------------------------
// compute_hull_mesh: threshold sensitivity
// ---------------------------------------------------------------------------

TEST_CASE("compute_hull_mesh: high threshold treats semi-transparent as transparent") {
    auto img = make_rgba(32, 32);
    // All pixels at alpha=100 (below threshold 200)
    fill_alpha(img, 100);

    HullMeshOpt opt;
    opt.threshold = 200;
    HullMesh hm = compute_hull_mesh(img, opt);
    // Nothing above threshold → empty hull
    CHECK(hm.empty());
}

TEST_CASE("compute_hull_mesh: threshold=0 treats any non-zero alpha as opaque") {
    auto img = make_rgba(32, 32);
    fill_alpha(img, 1);  // barely opaque
    HullMeshOpt opt;
    opt.threshold = 0;
    HullMesh hm = compute_hull_mesh(img, opt);
    CHECK(!hm.empty());
}

// ---------------------------------------------------------------------------
// compute_hull_mesh: consistency (tri_count == vert_count - 2)
// ---------------------------------------------------------------------------

TEST_CASE("compute_hull_mesh: tri_count is always vert_count - 2") {
    // Use multiple different images to exercise various shapes
    struct TestImg { int w, h; bool circle; int r; };
    TestImg cases[] = {
        {32,32,false,0},   // full rect
        {64,64,true,28},   // circle
        {48,32,false,0},   // non-square rect
    };
    for (auto &tc : cases) {
        auto img = make_rgba(tc.w, tc.h);
        if (tc.circle)
            fill_circle(img, tc.w/2, tc.h/2, tc.r);
        else
            fill_alpha(img, 255);

        for (int vc = 3; vc <= 8; ++vc) {
            HullMeshOpt opt;
            opt.vertex_count  = vc;
            opt.max_hull_size = 16;  // cap so FindOptimalPolygon(n=16,k=8) stays fast
            HullMesh hm = compute_hull_mesh(img, opt);
            if (!hm.empty()) {
                INFO("w=" << tc.w << " h=" << tc.h << " vc=" << vc
                     << " → " << hm.vert_count() << " verts");
                CHECK((int)hm.indices.size() == 3 * (hm.vert_count() - 2));
            }
        }
    }
}

TEST_CASE("compute_hull_mesh: indices form valid fan (pivot always 0)") {
    auto img = make_rgba(64, 64);
    fill_circle(img, 32, 32, 28);
    HullMeshOpt opt;
    opt.vertex_count  = 8;
    opt.max_hull_size = 16;
    HullMesh hm = compute_hull_mesh(img, opt);
    REQUIRE(!hm.empty());
    int tri_cnt = hm.tri_count();
    for (int t = 0; t < tri_cnt; ++t)
        CHECK(hm.indices[t * 3] == 0);
}

TEST_CASE("draw_hull_outline: paints pixels on atlas image without crash") {
    // Build a known hull: 4-vert square [0,0]-[1,1]
    HullMesh hm;
    hm.verts = {{0.f,0.f},{1.f,0.f},{1.f,1.f},{0.f,1.f}};
    hm.indices = fan_triangulate(4);

    auto img = Stb::Image::createNew(64, 64, Stb::Image::RGBA);
    memset(img->data(), 0, 64 * 64 * 4);

    // Should not crash and should paint at least the corners
    draw_hull_outline(img, hm, 0, 0, 64, 64, 0xFF00FF00u);
    // Corner (0,0) should be painted green
    CHECK(img->pixel(0, 0) == 0xFF00FF00u);
    // Corner (63,0) should be painted
    CHECK(img->pixel(63, 0) == 0xFF00FF00u);
}

TEST_CASE("draw_hull_triangulation: paints pixels on atlas image without crash") {
    HullMesh hm;
    hm.verts = {{0.f,0.f},{1.f,0.f},{1.f,1.f},{0.f,1.f}};
    hm.indices = fan_triangulate(4);

    auto img = Stb::Image::createNew(64, 64, Stb::Image::RGBA);
    memset(img->data(), 0, 64 * 64 * 4);

    draw_hull_triangulation(img, hm, 0, 0, 64, 64, 0xFF00FFFFu);
    // Diagonal from (0,0) to (63,63) should be painted yellow
    CHECK(img->pixel(0, 0) == 0xFF00FFFFu);
    CHECK(img->pixel(63, 63) == 0xFF00FFFFu);
}

TEST_CASE("draw_hull_outline: offset (ox,oy) shifts all drawn pixels") {
    HullMesh hm;
    hm.verts = {{0.f,0.f},{1.f,0.f},{1.f,1.f},{0.f,1.f}};
    hm.indices = fan_triangulate(4);

    auto img = Stb::Image::createNew(128, 128, Stb::Image::RGBA);
    memset(img->data(), 0, 128 * 128 * 4);

    // Draw at offset (32, 32) covering 64x64
    draw_hull_outline(img, hm, 32, 32, 64, 64, 0xFF0000FFu);
    // Top-left corner of the hull should be at (32,32)
    CHECK(img->pixel(32, 32) == 0xFF0000FFu);
    // Pixel at (0,0) should be untouched
    CHECK(img->pixel(0, 0) == 0u);
}

TEST_CASE("draw_hull_outline: empty hull does nothing") {
    HullMesh hm; // empty
    auto img = Stb::Image::createNew(32, 32, Stb::Image::RGBA);
    memset(img->data(), 0, 32 * 32 * 4);
    draw_hull_outline(img, hm, 0, 0, 32, 32, 0xFFFFFFFFu);
    CHECK(img->pixel(0, 0) == 0u); // untouched
}

#endif // !DOCTEST_CONFIG_DISABLE
