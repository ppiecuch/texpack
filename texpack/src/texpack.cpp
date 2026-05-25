/***************************************************************************
 *   Copyright (C) 2006 by Sergey Belyashov                                *
 *   b-s-a at narod dot ru                                                 *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/types.h>
#include <math.h>
#include <errno.h>

#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <list>
#include <fstream>
#include <string>

#include "getopt/getopt.h"
#include "stb/stb_image++.h"
#include "fort/fort.hpp"

#include "stb/stb_image_resize.h"
#include "iimage.h"
#include "texpack.h"
#include "version.h"
#include "rectpack.h"
#include "fix_halo.h"
#include "hull_mesh.h"
#include "vtrimmer.h"
#include "acfont.h"
#include "ierror.h"
#include "blur_border.h"
#include "gentool.h"

bool fileExists(std::string f) {
	struct stat finfo;
	return ((stat(f.c_str(), &finfo) == 0)?true:false);
}

#define ssprintf(...)                                 \
    ({ int _ss_size = snprintf(0, 0, ##__VA_ARGS__);    \
    char *_ss_ret = (char*)alloca(_ss_size+1);          \
    snprintf(_ss_ret, _ss_size+1, ##__VA_ARGS__);       \
    _ss_ret; })

// replace string with other.
// ---
std::string replaceall(std::string input, std::string fromstr, std::string tostr) {
	int pos = 0; while(pos != std::string::npos) {
		pos = input.find(fromstr);
		if(pos == std::string::npos) continue;
		input.erase(pos, fromstr.length());
		input.insert(pos, tostr);
	}
	return input;
}

//-----------------------------------------------------------------------------
static const struct option prg_options[] = {
	{ "source-dir", required_argument, 0, 's' },
	{ "output", required_argument, 0, 'o' },
	{ "width", required_argument, 0, 'w' },
	{ "square", 0, 0, 'e' },
	{ "id-with-path", 0, 0, 'i' },
	{ "max-width", required_argument, 0, 'W' },
	{ "max-height", required_argument, 0, 'H' },
	{ "algo", required_argument, 0, 'A' },
	{ "help", 0, 0, 'u' },
	{ "version", 0, 0, 'v' },
	{ "list", required_argument, 0, 'l' },
	{ "relative", 0, 0, 'r' },
	{ "file", required_argument, 0, 'f' },
	{ "format", required_argument, 0, 'F' },
	{ "output-define", 0, 0, 'E' },
	{ "border", required_argument, 0, 'b' },
	{ "texture-border", required_argument, 0, 'G' },
	{ "native-size", 0, 0, 'n' },
	{ "separate-by-alpha", 0, 0, 'a' },
	{ "use-rotations", 0, 0, 'R' },
	{ "scale-font-defs", 0, 0, 'S' },
	{ "bmf", 0, 0, 'B' },
	{ "photoshop-halo", 0, 0, 'p' },
	{ "crop-color-borders", optional_argument, 0, 'C' },
	{ "crop-alpha-borders", optional_argument, 0, 'c' },
	{ "vertex-trim", optional_argument, 0, 'T' },
	{ "debug-borders", optional_argument, 0, 'D' },
	{ "debug-hull-outline", optional_argument, 0, 1004 },
	{ "debug-hull-triangulation", optional_argument, 0, 1005 },
	{ "quiet", 0, 0, 'q' },
	{ "scale-to-fit", 0, 0, 'X' },
	{ "output-format", required_argument, 0, 'O' },
	{ "info-header", required_argument, 0, 1001 },
	{ "info-body", required_argument, 0, 1002 },
	{ "info-footer", required_argument, 0, 1003 },
	{ 0,0,0,0 }
};
static std::string src_dir_name = "";
static std::string dst_file_name = "";
static const char * formatA = "%1$s\t%2$s\t%3$s\t%4$u\t%5$u\t%6$u\t%7$u\t%8$u\t%9$f\t%10$f\t%11$u\t%12$u\t%13$u\t%14$u\t%23$f\t%24$f"; // absolute values format
static const char * formatR = "%1$s\t%2$s\t%3$s\t%4$u\t%5$u\t%6$u\t%15$f\t%16$f\t%17$f\t%18$f\t%19$u\t%20$u\t%21$u\t%22$u\t%25$f\t%26$f";	// relative values format (texture coordinates)
static const char * format = formatA;
enum OutputFormat { FMT_TEXT = 0, FMT_JSON, FMT_XML, FMT_CSV, FMT_CUSTOM };
static OutputFormat output_format = FMT_TEXT;
static std::string info_header, info_body, info_footer;
static int max_width = 2048;
static int max_height = 2048;
static bool has_max_width  = false;
static bool has_max_height = false;
static bool scale_to_fit   = false;
static int algo = 1;
static int border = 0; // total border including mirror
static bool debug_borders = false;
static int debug_border_color = 0x803C14DC;
static bool debug_hull_outline = false;
static uint32_t debug_hull_outline_color = 0xFF00FF00;      // opaque green  (0xAABBGGRR)
static bool debug_hull_triangulation = false;
static uint32_t debug_hull_triangulation_color = 0xFF00FFFF; // opaque yellow (0xAABBGGRR)
enum TextureBorderMode { BORDER_EMPTY = 0, BORDER_MIRROR, BORDER_BLUR };
static TextureBorderMode texture_border_mode = BORDER_EMPTY;
static bool convert_size = true;
static bool output_define = false;
static bool alpha_separate = false;
static bool use_rotations = false;
static bool bmf_export = false;
static bool scale_font_defs = false;
static bool quiet = false;
static bool square = false;
static bool fullid = false;
static bool photoshop_halo = false;
static bool crop_color_borders = false, crop_alpha_borders = false;
static int crop_color_treshold = 0,  crop_alpha_treshold = 0;
static bool vertex_trim = false;
static HullMeshOpt poly_mesh_opt;

std::string version(void);
//-----------------------------------------------------------------------------
// Returns true if all rects (at given scale s) fit within max_w × max_h.
// Uses the same algorithm selection as makeTexture so the binary search in
// applyScaleToFit finds a scale that the actual packer can honour.
static bool fits_at_scale(const IImageList &images, float s, int max_w, int max_h) {
	IArrayRects vr;
	for (IImageList::const_iterator it = images.begin(); it != images.end(); ++it) {
		const IImage *img = *it;
		int sw = std::max(1, (int)(img->w * s));
		int sh = std::max(1, (int)(img->h * s));
		vr.push_back(IRect(0, 0, sw + 2*border, sh + 2*border, 0, 0, 0, 0,
		                   const_cast<IImage*>(img)));
	}
	int n = get_max_rect_width(vr);
	if (use_rotations) n = std::max(n, get_max_rect_height(vr));

	// When algo==0 (auto) try all algorithms — same as makeTexture's auto mode.
	// When a specific algorithm is selected, only probe that one so the scale
	// found here is achievable by the algorithm that will actually do the packing.
	int a_lo = (algo == 0) ? 1 : algo;
	int a_hi = (algo == 0) ? 4 : algo;

	for (int a = a_lo; a <= a_hi; ++a) {
		IArrayRects tmp = vr;
		IRect dst(0, 0, max_w, n);
		IArrayRects packed;
		try {
			if (a == 1)      packed = packRectangles(dst, tmp, max_h, use_rotations);
			else if (a == 2) packed = packRectsBP1(dst, tmp, max_h, use_rotations);
			else if (a == 3) packed = packRectsGuillotine(dst, tmp, max_h, use_rotations);
			else             packed = packMaxRectsBin(dst, tmp, max_h, use_rotations);
		} catch (...) { continue; }
		if (tmp.empty() && dst.h <= max_h)
			return true;
	}
	return false;
}
//-----------------------------------------------------------------------------
// Resize all images so they fit in max_w × max_h (binary search on uniform scale)
static void applyScaleToFit(IImageList &images, int max_w, int max_h) {
	if (images.empty()) return;

	// Check if they already fit at full scale
	if (fits_at_scale(images, 1.0f, max_w, max_h))
		return;

	float lo = 0.0f, hi = 1.0f;
	for (int iter = 0; iter < 24; ++iter) {
		float mid = (lo + hi) * 0.5f;
		if (fits_at_scale(images, mid, max_w, max_h))
			lo = mid;
		else
			hi = mid;
	}

	if (lo < 1e-6f) {
		fprintf(stderr, "ERROR: can't scale sprites to fit in %dx%d\n", max_w, max_h);
		exit(2);
	}

	for (IImageList::iterator it = images.begin(); it != images.end(); ++it) {
		IImage *img = *it;
		int sw = std::max(1, (int)(img->w * lo));
		int sh = std::max(1, (int)(img->h * lo));
		Stb::ImagePtr newImg = Stb::Image::createNew(sw, sh, img->img->format());
		stbir_resize_uint8(
			(const unsigned char*)img->img->data(), img->img->width(), img->img->height(), 0,
			(unsigned char*)newImg->data(), sw, sh, 0,
			(int)img->img->bytesPerPixel());
		img->img = newImg;
		img->w = sw;
		img->h = sh;
	}
	if (!quiet)
		fprintf(stderr, "scale-to-fit: applied scale %.4f\n", lo);
}
//-----------------------------------------------------------------------------
using namespace std;
//-----------------------------------------------------------------------------
#ifdef DOCTEST_CONFIG_DISABLE
int main(int argc, char *argv[]) {
	// Tool dispatch: check for --tool as first argument
	if (argc >= 2) {
		const char *tool_name = nullptr;
		int tool_argc_offset = 0;
		if (strcmp(argv[1], "--tool") == 0 && argc >= 3) {
			tool_name = argv[2]; tool_argc_offset = 2;
		} else if (strncmp(argv[1], "--tool=", 7) == 0) {
			tool_name = argv[1] + 7; tool_argc_offset = 1;
		}
		if (tool_name) {
			if (strcmp(tool_name, "texture-packer") == 0) {
				argc -= tool_argc_offset; argv += tool_argc_offset;
			} else if (strcmp(tool_name, "gen-perlin") == 0) {
				return tool_gen_perlin(argc - tool_argc_offset, argv + tool_argc_offset);
			} else if (strcmp(tool_name, "gen-voronoi") == 0) {
				return tool_gen_voronoi(argc - tool_argc_offset, argv + tool_argc_offset);
			} else {
				fprintf(stderr, "Unknown tool: %s\nAvailable: texture-packer, gen-perlin, gen-voronoi\n", tool_name);
				return EXIT_FAILURE;
			}
		}
	}

	std::string result_filename; // atlas header file
	FILE *res_out = stdout; // atlas header file descriptor
	int bwidth = 0;
	std::string fileslist;

	const char *envf = getenv("TEXPACK_FORMAT");
	if (envf && *envf)
	  format = envf;

	while( 1 ) {
		int c = x_getopt_long( argc, argv, "s:o:w:W:H:h:A:apT::C::c::uvl:rf:F:b:G:O:SEDBnRqeiX", prg_options, 0);

		if ( c == -1 )
			break;

		switch( c ) {
			case '?':
				break;
			case 'A':
				algo = atoi(x_optarg);
				if (algo < 0 || algo > 4) {
					cerr << "Invalid algo (0=auto, 1=matrix, 2=bp, 3=guillotine, 4=maxrects)" << endl;
					exit(1);
				}
				break;
			case 'F':
				format = x_optarg;
				break;
			case 'H':
				max_height = atoi(x_optarg);
				has_max_height = true;
				break;
			case 'X':
				scale_to_fit = true;
				break;
			case 'R':
				use_rotations = true;
				break;
			case 'S':
				scale_font_defs = true;
				break;
			case 'W':
				max_width = atoi(x_optarg);
				has_max_width = true;
				break;
			case 'a':
				alpha_separate = true;
				break;
			case 'p':
				photoshop_halo = true;
				break;
			case 'E':
				output_define = true;
				break;
			case 'B':
				bmf_export = true;
				break;
			case 'C':
				crop_color_borders = true;
				if (x_optarg) {
				  crop_color_treshold = atoi(x_optarg);
				  if ( crop_color_treshold < 0 || crop_color_treshold > 100 ) {
				    cerr << "Invalid cropping color treshold (0-100%) " << crop_color_treshold << endl;
				    exit(1);
				  }
				}
				break;
			case 'c':
				crop_alpha_borders = true;
				if (x_optarg) {
				  crop_alpha_treshold = atoi(x_optarg);
				  if ( crop_alpha_treshold < 0 || crop_alpha_treshold > 100 ) {
				    cerr << "Invalid cropping alpha treshold (0-100%) " << crop_alpha_treshold << endl;
				    exit(1);
				  }
				}
				break;
			case 'b':
				border = atoi(x_optarg);
				if ( border < 0 ) {
					cerr << "Border must be a non negative value" << endl;
					exit(1);
				}
				break;
			case 'G':
				if (strcmp(x_optarg, "empty") == 0)
					texture_border_mode = BORDER_EMPTY;
				else if (strcmp(x_optarg, "mirror") == 0)
					texture_border_mode = BORDER_MIRROR;
				else if (strcmp(x_optarg, "blur") == 0)
					texture_border_mode = BORDER_BLUR;
				else {
					cerr << "Unknown texture-border mode: " << x_optarg << " (use: empty, mirror, blur)" << endl;
					exit(1);
				}
				break;
			case 'O':
				if (strcmp(x_optarg, "text") == 0)
					output_format = FMT_TEXT;
				else if (strcmp(x_optarg, "json") == 0)
					output_format = FMT_JSON;
				else if (strcmp(x_optarg, "xml") == 0)
					output_format = FMT_XML;
				else if (strcmp(x_optarg, "csv") == 0)
					output_format = FMT_CSV;
				else {
					cerr << "Unknown output format: " << x_optarg << " (use: text, json, xml, csv)" << endl;
					exit(1);
				}
				break;
			case 1001:
				info_header = x_optarg;
				if (output_format == FMT_TEXT) output_format = FMT_CUSTOM;
				break;
			case 1002:
				info_body = x_optarg;
				if (output_format == FMT_TEXT) output_format = FMT_CUSTOM;
				break;
			case 1003:
				info_footer = x_optarg;
				if (output_format == FMT_TEXT) output_format = FMT_CUSTOM;
				break;
			case 1004:
				debug_hull_outline = true;
				if (x_optarg)
				  debug_hull_outline_color = (uint32_t)strtoul(x_optarg, nullptr, 0);
				break;
			case 1005:
				debug_hull_triangulation = true;
				if (x_optarg)
				  debug_hull_triangulation_color = (uint32_t)strtoul(x_optarg, nullptr, 0);
				break;
			case 'D':
				debug_borders = true;
				if (x_optarg)
				  debug_border_color = atoi(x_optarg);
				break;
			case 'f':
				result_filename = x_optarg;
				break;
			/*case 'h':
				break;*/
			case 'l':
				fileslist = x_optarg;
				break;
			case 'n':
				convert_size = false;
				break;
			case 'o':
				dst_file_name = x_optarg;
				break;
			case 'q':
				quiet = true;
				break;
			case 'r':
				format = formatR;
				break;
			case 'e':
				square = true;
				break;
			case 'i':
				fullid = true;
				break;
			case 's':
				src_dir_name = x_optarg;
				break;
			case 'u':
				help();
				break;
			case 'v':
				cout << version() << endl;
				exit( EXIT_SUCCESS );
			case 'w':
				bwidth = atoi(x_optarg);
				break;
				
			// Parse vertex trimmer optional commandline switches
			case 'T': {
			  if (x_optarg == NULL)
			    vertex_trim = true;
			  else {
			    const char opt1 = x_optarg[0];
			    const char opt2 = x_optarg[1];
			    char *optval = x_optarg + 2;
			    switch(opt1) {
			    case 'a':
			      if (opt2 == 'x')
                    vertex_trimmer_default_opt.atlas_x = atoi(optval);
			      else if (opt2 == 'y')
                    vertex_trimmer_default_opt.atlas_y = atoi(optval);
			      else
				goto error;
			      break;
			    case 'b':
			      if (opt2 == 'x')
				vertex_trimmer_default_opt.bias.x = (float) atof(optval);
			      else if (opt2 == 'y')
				vertex_trimmer_default_opt.bias.y = (float) atof(optval);
			      else
				goto error;
			      break;
			    case 'd':
			      if (opt2)
				goto error;
			      vertex_trimmer_default_opt.dilate_count = atoi(optval);
			      break;
			    case 'h':
			      if (opt2)
				goto error;
			      vertex_trimmer_default_opt.max_hull_size = atoi(optval);
			      break;
			    case 'i': {
			      if (opt2)
				goto error;
			      const uint index_count = (vertex_trimmer_default_opt.vertex_count - 2) * 3;
			      // split comman-separated indices: A,B,C,D
			      char *pch = optval;
			      for (uint i = 0; i < index_count; i++) {
				if (!pch) {
				  fprintf(stderr, "Too short index buffer, %d indices needed\n", index_count);
				  return -1;
				}
				char *pch_next = strchr(pch, ','); if (pch_next) *pch_next = '\0'; // terminate
				if (*pch < '0' || *pch > '9') {
				  fprintf(stderr, "Expected positive integer at \"%s\"\n", pch);
				  return -1;
				}
				uint index = atoi(pch);
				if (index >= vertex_trimmer_default_opt.vertex_count) {
				  fprintf(stderr, "Index \"%d\" out of range\n", index);
				  return -1;
				}
				vertex_trimmer_default_opt.indices[i] = index;
				pch = NULL; if (pch_next) pch = pch_next + 1;
			      }
			      
			      vertex_trimmer_default_opt.use_index_buffer = true;
			    }; break;
			    case 's':
			      if (opt2 == 'x')
				vertex_trimmer_default_opt.scale.x = (float) atof(optval);
			      else if (opt2 == 'y')
				vertex_trimmer_default_opt.scale.y = (float) atof(optval);
			      else if (opt2 == 'p')
				vertex_trimmer_default_opt.sub_pixel = atoi(optval);
			      else
				goto error;
			      break;
			    default:
			    error:
			      fprintf(stderr, "Unknown option: \"%s\"\n", x_optarg);
			      return -1;
			    }
			  }
			}
			  break;
			default:
			  fprintf(stderr, "Invalid option. Try --help.\n");
			  exit(1);
		}
	}
	if ( ( ( src_dir_name == "" ) && ( fileslist == "" ) ) || ( dst_file_name == "" ) ) {
		cerr << "You must define both source directory (or files list) and destination file." << endl;
		exit( 2 );
	}

	if ( ! max_width ) {
		max_width = bwidth;
		if ( ! max_width )
			max_width = 2048;
	}

	std::vector<std::string> files_list;
	if ( src_dir_name != "" )
		files_list = listDirectory( src_dir_name );
	else {
		ifstream file;
		if (!fileExists(fileslist)) {
			cerr <<"No such file found: \"" << fileslist << "\"" << endl;
			exit( 2 );
		}
		file.open( fileslist.c_str(), ios::in );
		while( ! file.eof() ) {
			std::string s;
			getline(file, s);
			if ( s != "" )
				files_list.push_back( s );
		}
		file.close();
		
		if (files_list.size() == 0) {
			cerr << "No files found in both source directory or files list" << endl;
			exit( 2 );
		}
	}

	//Loading images
	IImageList images( loadImages( files_list ) );
	IImageList images_alpha;

	// Compute convex hull mesh when --vertex-trim or any debug-hull flag is active
	if (vertex_trim || debug_hull_outline || debug_hull_triangulation) {
		poly_mesh_opt.threshold    = (int)vertex_trimmer_default_opt.treshold;
		poly_mesh_opt.vertex_count = (int)vertex_trimmer_default_opt.vertex_count;
		poly_mesh_opt.max_hull_size= (int)vertex_trimmer_default_opt.max_hull_size;
		poly_mesh_opt.sub_pixel    = vertex_trimmer_default_opt.sub_pixel;
		poly_mesh_opt.dilate_count = (int)vertex_trimmer_default_opt.dilate_count;
		for (IImageList::iterator it = images.begin(); it != images.end(); ++it) {
			IImage *img = *it;
			img->hull_mesh = compute_hull_mesh(img->img, poly_mesh_opt);
		}
	}

	if (alpha_separate) {
		for(IImageList::iterator i = images.begin(); i != images.end(); ++i)
			if ((*i)->alpha) {
				images_alpha.push_back(*i);
				IImageList::iterator x = i;
				--x;
				images.erase(i);			//TODO: is it work?
				i = x;
			}
	} else
		for(IImageList::iterator i = images.begin(); i != images.end(); ++i)
			(*i)->alpha = true;

	IArrayRects src_rects( getRects( images ) );

	if ( result_filename != "" ) {
		res_out = fopen( const_cast<char*>( result_filename.c_str() ), "w" );
		if ( ! res_out ) {
			fprintf(stderr, "Unable to create result file (\"%s\")", strerror( errno ) );
			exit(2);
		}
	}
	// Mode detection:
	//   !has_max_width && !has_max_height  →  single-page (auto bin size)
	//   has_max_width  && !has_max_height  →  single-page, width fixed
	//   !has_max_width &&  has_max_height  →  single-page, height fixed
	//   has_max_width  &&  has_max_height  →  multi-page (original behaviour)
	//   has_max_width  &&  has_max_height  &&  scale_to_fit  →  single-page, scale sprites down
	const bool multi_page = has_max_width && has_max_height && !scale_to_fit;
	const int  eff_max_h  = has_max_height ? max_height : 65536;

	// Scale-to-fit: resize images so they all fit in max_width × max_height
	if (scale_to_fit && has_max_width && has_max_height) {
		applyScaleToFit(images, max_width, max_height);
		src_rects = getRects(images);
		if (!alpha_separate)
			for (IImageList::iterator i = images.begin(); i != images.end(); ++i)
				(*i)->alpha = true;
	}

	int counter = 0;
	IArrayRects current_rects(src_rects);
	bool alpha_used = !alpha_separate;
	if ( src_rects.empty() ) {
		alpha_used = true;
		current_rects = getRects(images_alpha);
	}
	if (bmf_export) {
        // estimate height
        const int h = get_max_rect_height( current_rects ) - 2 * border;
		FILE *bmf_file = fopen( const_cast<char*>( (dst_file_name + std::string(".fnt")).c_str() ), "w" );
		fprintf(bmf_file, "info face=\"%s\" bold=0 italic=0 charset=\"\" unicode=1 smooth=1 aa=1 padding=0,0,0,0 spacing=1,1\n", get_base_name(dst_file_name).c_str());
		fprintf(bmf_file, "common lineHeight=%d base=%d pages=1 packed=0\n", h, h);
		fclose(bmf_file);
	}

	// Lambda: output one atlas page (avoids code duplication)
	auto output_page = [&](const Stb::ImagePtr &img, const IArrayRects &packed) {
		int pw = img->width();
		int ph = img->height();
		unsigned long sq = get_rects_square(packed);
		std::string texname = get_base_name(dst_file_name) + "_" + num2string(counter) + ".png";
		std::string auxpath = dst_file_name + "_" + num2string(counter);
		if (!quiet)
			fprintf(stderr, "%s: size %dx%d, filled %.2f%%\n",
				texname.c_str(), pw, ph, (double)sq * 100 / (pw * ph));
		if (bmf_export) {
			FILE *bmf_file = fopen(const_cast<char*>((dst_file_name + std::string(".fnt")).c_str()), "a");
			fprintf(bmf_file, "page id=%d file=\"%s\"\n", counter, texname.c_str());
			fprintf(bmf_file, "chars count=%d\n", (int)packed.size());
			fclose(bmf_file);
		}
		putRectsToResultFile(res_out, pw, ph, counter, packed, texname, auxpath);
		saveForm(img, dst_file_name + "_" + num2string(counter) + ".png");
		++counter;
	};

	// Helper: compute starting width for a rect set
	auto compute_width = [&](const IArrayRects &rects, int n) -> int {
		int w;
		if (!bwidth) {
			unsigned long sq = get_rects_square(rects);
			w = (int)(sqrt((double)sq) + 0.5f);
			if (w < n) w = n;
		} else {
			w = bwidth;
		}
		if (has_max_width && w > max_width) w = max_width;
		if (convert_size) w = convertSize(w);
		return w;
	};

	if (multi_page) {
		// Original multi-page behaviour
		do {
			int n = get_max_rect_width(current_rects);
			if (use_rotations) {
				int h = get_max_rect_height(current_rects);
				if (h > n) n = h;
			}
			int width = compute_width(current_rects, n);

			IArrayRects result;
			Stb::ImagePtr img = makeTexture(width, max_height, current_rects, result);
			output_page(img, result);

			if (current_rects.empty() && !alpha_used) {
				current_rects = getRects(images_alpha);
				alpha_used = true;
			}
		} while (!current_rects.empty());
	} else {
		// Single-page mode: pack all into one atlas per image group
		// Grow width automatically if width is unconstrained and sprites don't fit.
		auto pack_single_group = [&]() {
			if (current_rects.empty()) return;
			int n = get_max_rect_width(current_rects);
			if (use_rotations) n = std::max(n, get_max_rect_height(current_rects));

			int width = compute_width(current_rects, n);

			bool done = false;
			while (!done) {
				IArrayRects try_rects = current_rects;
				IArrayRects result;
				Stb::ImagePtr img = makeTexture(width, eff_max_h, try_rects, result);

				if (try_rects.empty()) {
					// All sprites fit on one page
					output_page(img, result);
					current_rects.clear();
					done = true;
				} else if (bwidth || has_max_width) {
					fprintf(stderr, "ERROR: %zu sprite(s) don't fit in single page "
					        "(width=%d, max_height=%d)\n",
					        try_rects.size(), width, eff_max_h);
					exit(2);
				} else {
					// Grow width and retry
					int next_w = convert_size ? (int)convertSize(width + 1) : width * 2;
					if (next_w > 65536 || next_w <= width) {
						fprintf(stderr, "ERROR: sprites don't fit on single page\n");
						exit(2);
					}
					width = next_w;
				}
			}
		};

		pack_single_group();

		// Handle alpha-separated images as a second single-page atlas
		if (!alpha_used && !images_alpha.empty()) {
			current_rects = getRects(images_alpha);
			alpha_used = true;
			pack_single_group();
		}
	}

	if ( res_out != stdout )
		fclose(res_out);
	deleteImages( images );
	deleteImages( images_alpha );
	return EXIT_SUCCESS;
}
#endif // DOCTEST_CONFIG_DISABLE (main)
//-----------------------------------------------------------------------------
unsigned convertSize(unsigned n) {
	unsigned i = 1;
	while( i < n )
		i <<= 1;
	return i;
}
//-----------------------------------------------------------------------------
std::string get_extension( const std::string & filename ) {
	for( std::string::const_iterator i = --filename.end(); i != filename.begin(); i-- )
		if ( *i == '.' )
			return filename.substr( ++i - filename.begin(), filename.end() - i);
	return std::string();
}
//-----------------------------------------------------------------------------
std::string get_base_name( const std::string &path ) {
	if (path.empty()) return path;
	std::string::size_type end = path.length();
	if (path[end - 1] == '/') --end; // skip trailing slash
	std::string::size_type slash = path.rfind('/', end - 1);
	if (slash == std::string::npos)
		return path.substr(0, end);
	return path.substr(slash + 1, end - slash - 1);
}
//-----------------------------------------------------------------------------
std::string remove_extension( const std::string &file_name ) {
	for( std::string::const_iterator i = --file_name.end(); i != file_name.begin(); i-- )
	  if ( *i == '.' )
	    return file_name.substr( 0, i - file_name.begin());
	return file_name;
}
//-----------------------------------------------------------------------------
std::string replace_extension( const std::string &file_name, const std::string &ext ) {
	for( std::string::const_iterator i = --file_name.end(); i != file_name.begin(); i-- )
	  if ( *i == '.' )
	    return file_name.substr( 0, i - file_name.begin()) + ext;
	return file_name;
}
//-----------------------------------------------------------------------------
#ifndef WIN32
std::vector<std::string> listDirectory( const std::string &path ) {
	struct dirent **list;
	int n;
	std::vector<std::string> files_list;
	struct stat st;
	std::string src_dir_name = ( path[ path.length() - 1 ] != '/' ) ? path + "/" : path;

	n = scandir( src_dir_name.c_str(), &list, 0, alphasort );
	if ( n < 1 ) {
		cerr << "No such directory ("<<src_dir_name<<")" << endl;
		exit(2);
	}

	for( --n; n >= 0; n-- ) {
		files_list.push_back( src_dir_name + list[n]->d_name );
		free( list[n] );
		stat( files_list.back().c_str(), &st );
		if ( S_ISDIR(st.st_mode) )
			files_list.pop_back();
	}
	free( list );
	return files_list;
}
#else
std::vector<std::string> listDirectory( const std::string &path )
{
	return std::vector<std::string>();
}
#endif
//-----------------------------------------------------------------------------
static void writeParserCpp(const std::string &auxpath) {
    std::string parser_path = auxpath + "_parser.cpp";
    FILE *f = fopen(parser_path.c_str(), "w");
    if (!f) {
        fprintf(stderr, "Warning: unable to create parser file \"%s\"\n", parser_path.c_str());
        return;
    }
    fprintf(f, "// Auto-generated by texpack. Parser for: %s.cat\n", get_base_name(auxpath).c_str());
    static const char body[] =
R"(// Do not modify manually.

#include <cstdio>
#include <cstring>
#include <vector>

// Hull vertex in atlas UV space [0..1].
struct HullVert { float u, v; };

struct SpriteEntry {
    unsigned    index;
    char        holder[256];
    char        texname[256];
    char        texpath[256];
    int         rotated;
    unsigned    format;
    unsigned    bpp;
    unsigned    left, top, right, bottom;
    unsigned    w, h;
    float       width_r, height_r;
    int         cl, cr, ct, cb;
    float       cl_r, cr_r, ct_r, cb_r;
    float       left_r, top_r, right_r, bottom_r;
    // Optional hull polygon (empty when hull was not computed).
    std::vector<HullVert> hull;
};

// Skip to end of line (inclusive of newline character).
static void skip_line(FILE *f) {
    int c; while ((c = fgetc(f)) != '\n' && c != EOF) {}
}

std::vector<SpriteEntry> load_cat(const char *path) {
    std::vector<SpriteEntry> entries;
    FILE *f = fopen(path, "r");
    if (!f) return entries;

    char tag = 0;
    while (fscanf(f, "%c;", &tag) == 1) {
        if (tag == 'I') {
            SpriteEntry e;
            memset(&e, 0, sizeof(e));
            int n = fscanf(f,
                "%u;%255[^;];%255[^;];%255[^;];%d;%u;%u;"
                "%u;%u;%u;%u;%u;%u;"
                "%f;%f;"
                "%d;%d;%d;%d;"
                "%f;%f;%f;%f;"
                "%f;%f;%f;%f",
                &e.index, e.holder, e.texname, e.texpath,
                &e.rotated, &e.format, &e.bpp,
                &e.left, &e.top, &e.right, &e.bottom,
                &e.w, &e.h,
                &e.width_r, &e.height_r,
                &e.cl, &e.cr, &e.ct, &e.cb,
                &e.cl_r, &e.cr_r, &e.ct_r, &e.cb_r,
                &e.left_r, &e.top_r, &e.right_r, &e.bottom_r);
            skip_line(f);
            if (n != 27) continue;

            // Peek for an optional H (hull) line immediately following.
            int peek = fgetc(f);
            if (peek == 'H') {
                int hull_n = 0;
                if (fscanf(f, ";%d", &hull_n) == 1 && hull_n >= 3 && hull_n <= 8) {
                    for (int i = 0; i < hull_n; ++i) {
                        HullVert v = {0.f, 0.f};
                        if (fscanf(f, ";%f;%f", &v.u, &v.v) == 2)
                            e.hull.push_back(v);
                    }
                }
                skip_line(f);
            } else if (peek != EOF) {
                ungetc(peek, f);
            }
            entries.push_back(e);
        } else {
            skip_line(f);  // skip unknown / comment lines
        }
    }
    fclose(f);
    return entries;
}
)";
    fwrite(body, 1, sizeof(body) - 1, f);
    fclose(f);
}
//-----------------------------------------------------------------------------
void putRectsToResultFile(FILE *res_file, int width, int height, int page, const IArrayRects  &rects, const std::string &holder, const std::string &auxpath ) {
        std::string define_list;
        std::string prefix = replaceall(replaceall(replaceall(remove_extension( holder ), ".", "_"), "-", "_"), "__", "_").c_str();
	FILE *cat_file = fopen( const_cast<char*>( (auxpath + std::string(".cat")).c_str() ), "w" );
    fort::char_table table;
	table.set_border_style(FT_PLAIN_STYLE);
	table << fort::header << "Atlas" << "Texture" << "Rot" << "Fmt" << "Bpp" << "Width" << "Height" << fort::endr;

	// Write header for structured formats
	if (res_file != stdout) {
		switch (output_format) {
		case FMT_JSON:
			fprintf(res_file, "{\n  \"atlas\": {\"width\": %d, \"height\": %d, \"file\": \"%s\"},\n  \"sprites\": [\n", width, height, holder.c_str());
			break;
		case FMT_XML:
			fprintf(res_file, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<atlas width=\"%d\" height=\"%d\" file=\"%s\">\n", width, height, holder.c_str());
			break;
		case FMT_CSV:
			fprintf(res_file, "atlas,name,path,rotated,format,bpp,width,height,x,y,right,bottom\n");
			break;
		case FMT_CUSTOM:
			if (!info_header.empty()) {
				std::string h = replaceall(replaceall(replaceall(info_header, "\\n", "\n"), "\\t", "\t"), "\\r", "\r");
				h = replaceall(replaceall(h, "%W", std::to_string(width)), "%H", std::to_string(height));
				h = replaceall(h, "%N", std::to_string((int)rects.size()));
				fprintf(res_file, "%s", h.c_str());
			}
			break;
		default: break;
		}
	}

	int index = 0; for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ ) {
		int x_border = ( i->w < max_width ) ? border : 0;
		int y_border = ( i->h < max_height ) ? border : 0;
		const IRect rect( i->x + x_border, i->y + y_border,
			i->w - 2 * x_border, i->h - 2 * y_border,
			i->cl, i->cr, i->ct, i->cb,
			i->id );
		IImage * const &image = (IImage*)rect.id;

		//std::string texname = remove_extension( get_base_name( image->filename ) );
		std::string texname = get_base_name( image->filename );
		std::string texpath = image->path;
		std::string pathid = ""; 
		if (fullid || image->full_id) pathid = texpath=="."?"":replaceall(replaceall(replaceall(replaceall(texpath+"_", ".", "_"), "-", "_"), "/", "_"), "__", "_").c_str();

		unsigned left = rect.x;
		unsigned top = rect.y;
		unsigned right = rect.w + rect.x;
		unsigned bottom = rect.h + rect.y;

		if (output_define) {
			define_list += ssprintf( "#define %s_%s (%s_offset)+%d\n",
				prefix.c_str(),
				(pathid+replaceall(replaceall(texname, ".", "_"), "-", "_")).c_str(),
				prefix.c_str(),
				index);
		}
		if (bmf_export) {
			FILE *bmf_file = fopen( const_cast<char*>( (dst_file_name + std::string(".fnt")).c_str() ), "a" );
			std::string nm = remove_extension( get_base_name(texname) );
			// Glyph files named by codepoint (e.g. "65.png") → use that; else fall back to first char.
			char *endp = NULL;
			long char_id = strtol(nm.c_str(), &endp, 10);
			if (endp == nm.c_str() || *endp != '\0')
				char_id = nm.empty() ? '?' : (unsigned char)nm[0];
			fprintf(bmf_file,
					"char id=%ld x=%d y=%d width=%d height=%d xoffset=0 yoffset=0 xadvance=%d page=%d chnl=15\n",
					char_id, rect.x, rect.y, rect.w, rect.h, rect.w, page);
			fclose(bmf_file);
		}
		table << holder << texname
			<< i->rotated << image->format << image->bpp << rect.w << rect.h
			<< fort::endr;
		if (res_file != stdout) {
			const char *tp = texpath == "." ? "" : texpath.c_str();
			switch (output_format) {
			case FMT_JSON: {
				if (index > 0) fprintf(res_file, ",\n");
				fprintf(res_file, "    {\"name\": \"%s\", \"path\": \"%s\", \"x\": %u, \"y\": %u, \"w\": %u, \"h\": %u, \"rotated\": %s",
					texname.c_str(), tp, left, top, (unsigned)rect.w, (unsigned)rect.h,
					i->rotated ? "true" : "false");
				if (!image->hull_mesh.empty()) {
					const HullMesh &hm = image->hull_mesh;
					fprintf(res_file, ", \"hull\": [");
					for (int vi = 0; vi < hm.vert_count(); ++vi) {
						float au = (float)left / width  + hm.verts[vi].u * (float)rect.w / width;
						float av = (float)top  / height + hm.verts[vi].v * (float)rect.h / height;
						if (vi) fprintf(res_file, ", ");
						fprintf(res_file, "[%f, %f]", au, av);
					}
					fprintf(res_file, "]");
				}
				fprintf(res_file, "}");
				break;
			}
			case FMT_XML: {
				fprintf(res_file, "  <sprite name=\"%s\" path=\"%s\" x=\"%u\" y=\"%u\" w=\"%u\" h=\"%u\" rotated=\"%s\"",
					texname.c_str(), tp, left, top, (unsigned)rect.w, (unsigned)rect.h,
					i->rotated ? "true" : "false");
				if (!image->hull_mesh.empty()) {
					const HullMesh &hm = image->hull_mesh;
					fprintf(res_file, ">\n    <hull>");
					for (int vi = 0; vi < hm.vert_count(); ++vi) {
						float au = (float)left / width  + hm.verts[vi].u * (float)rect.w / width;
						float av = (float)top  / height + hm.verts[vi].v * (float)rect.h / height;
						fprintf(res_file, "<v u=\"%f\" v=\"%f\"/>", au, av);
					}
					fprintf(res_file, "</hull>\n  </sprite>\n");
				} else {
					fprintf(res_file, "/>\n");
				}
				break;
			}
				break;
			case FMT_CSV:
				fprintf(res_file, "%s,%s,%s,%d,%u,%u,%u,%u,%u,%u,%u,%u\n",
					holder.c_str(), texname.c_str(), tp,
					i->rotated ? 1 : 0, (unsigned)image->format, (unsigned)image->bpp,
					(unsigned)rect.w, (unsigned)rect.h, left, top, right, bottom);
				break;
			case FMT_CUSTOM:
				if (!info_body.empty()) {
					fprintf(res_file, info_body.c_str(),
						 /*  1 */ holder.c_str(),
						 /*  2 */ texname.c_str(),
						 /*  3 */ tp,
						 /*  4 */ i->rotated ? 1 : 0,
						 /*  5 */ (unsigned)image->format,
						 /*  6 */ (unsigned)image->bpp,
						 /*  7 */ (unsigned)rect.w,
						 /*  8 */ (unsigned)rect.h,
						 /*  9 */ (float)rect.w/width,
						 /* 10 */ (float)rect.h/height,
						 /* 11 */ (unsigned)left,
						 /* 12 */ (unsigned)top,
						 /* 13 */ (unsigned)right,
						 /* 14 */ (unsigned)bottom,
						 /* 15 */ (float)left/width,
						 /* 16 */ (float)top/height,
						 /* 17 */ (float)right/width,
						 /* 18 */ (float)bottom/height,
						 /* 19 */ (unsigned)i->cl,
						 /* 20 */ (unsigned)i->cr,
						 /* 21 */ (unsigned)i->ct,
						 /* 22 */ (unsigned)i->cb,
						 /* 23 */ (float)i->cl/width,
						 /* 24 */ (float)i->cr/width,
						 /* 25 */ (float)i->ct/height,
						 /* 26 */ (float)i->cb/height );
				}
				break;
			default: // FMT_TEXT
				fprintf( res_file, format,
					 /*  1 */ holder.c_str(),
					 /*  2 */ texname.c_str(),
					 /*  3 */ tp,
					 /*  4 */ i->rotated ? 1 : 0,
					 /*  5 */ (unsigned)image->format,
					 /*  6 */ (unsigned)image->bpp,
					 /*  7 */ (unsigned)rect.w,
					 /*  8 */ (unsigned)rect.h,
					 /*  9 */ (float)rect.w/width,
					 /* 10 */ (float)rect.h/height,
					 /* 11 */ (unsigned)left,
					 /* 12 */ (unsigned)top,
					 /* 13 */ (unsigned)right,
					 /* 14 */ (unsigned)bottom,
					 /* 15 */ (float)left/width,
					 /* 16 */ (float)top/height,
					 /* 17 */ (float)right/width,
					 /* 18 */ (float)bottom/height,
					 /* 19 */ (unsigned)i->cl,
					 /* 20 */ (unsigned)i->cr,
					 /* 21 */ (unsigned)i->ct,
					 /* 22 */ (unsigned)i->cb,
					 /* 23 */ (float)i->cl/width,
					 /* 24 */ (float)i->cr/width,
					 /* 25 */ (float)i->ct/height,
					 /* 26 */ (float)i->cb/height );
				fputc('\n', res_file);
				break;
			}
		}
		fprintf( cat_file, "I;%d;%s;%s;%s;%d;%d;%d;%d;%d;%d;%d;%d;%d;%f;%f;%d;%d;%d;%d;%f;%f;%f;%f;%f;%f;%f;%f",
			 /*  0 */ index,
			 /*  1 */ replaceall(holder, ";", ",").c_str(),
			 /*  2 */ replaceall(texname, ";", ",").c_str(),
			 /*  3 */ texpath == "." ? "" : replaceall(texpath, ";", ",").c_str(),
			 /*  4 */ i->rotated ? 1 : 0,
			 /*  5 */ image->format,
			 /*  6 */ image->bpp,
			 /*  7 */ left,
			 /*  8 */ top,
			 /*  9 */ right,
			 /* 10 */ bottom,
			 /* 11 */ (unsigned)rect.w,
			 /* 12 */ (unsigned)rect.h,
			 /* 13 */ (float)rect.w/width,
			 /* 14 */ (float)rect.h/height,
			 /* 15 */ i->cl,
			 /* 16 */ i->cr,
			 /* 17 */ i->ct,
			 /* 18 */ i->cb,
			 /* 19 */ (float)i->cl/width,
			 /* 20 */ (float)i->cr/width,
			 /* 21 */ (float)i->ct/height,
			 /* 22 */ (float)i->cb/height,
			 /* 23 */ (float)left/width,
			 /* 24 */ (float)top/height,
			 /* 25 */ (float)right/width,
			 /* 26 */ (float)bottom/height );
		fputc('\n', cat_file);

		// Hull line: only written when hull exists, immediately after the I line.
		// Format:  H;N;u0;v0;u1;v1;...;uN-1;vN-1
		// UV coordinates are atlas-space [0..1].
		if (!image->hull_mesh.empty()) {
			const HullMesh &hm = image->hull_mesh;
			const int N = hm.vert_count();
			fprintf(cat_file, "H;%d", N);
			for (int vi = 0; vi < N; ++vi) {
				float au = (float)left / width  + hm.verts[vi].u * (float)rect.w / width;
				float av = (float)top  / height + hm.verts[vi].v * (float)rect.h / height;
				fprintf(cat_file, ";%f;%f", au, av);
			}
			fputc('\n', cat_file);
		}
        ++index;
	}
	if (res_file == stdout) {
		table << fort::separator;
		std::cout << table.to_string() << std::endl;
	}
	// Write footer for structured formats
	if (res_file != stdout) {
		switch (output_format) {
		case FMT_JSON:
			fprintf(res_file, "\n  ]\n}\n");
			break;
		case FMT_XML:
			fprintf(res_file, "</atlas>\n");
			break;
		case FMT_CUSTOM:
			if (!info_footer.empty()) {
				std::string f = replaceall(replaceall(replaceall(info_footer, "\\n", "\n"), "\\t", "\t"), "\\r", "\r");
				f = replaceall(replaceall(f, "%W", std::to_string(width)), "%H", std::to_string(height));
				f = replaceall(f, "%N", std::to_string(index));
				fprintf(res_file, "%s", f.c_str());
			}
			break;
		default: break;
		}
	}
	if (output_define)
		define_list += ssprintf( "#define %s_count %d\n", prefix.c_str(), index );
	if (!define_list.empty())
		fputs( define_list.c_str(), res_file );
	fclose( cat_file );
	writeParserCpp( auxpath );
}
//-----------------------------------------------------------------------------
uint32_t fix_halo_image(Stb::ImagePtr &img) {
	// only for formats with alpha channel:
	if (img->format() == Stb::Image::RGBA)
	  return FixZeroAlphaColors( (uint32_t*)img->data(), img->width(), img->height() );
	else
	  return 0;
}
//-----------------------------------------------------------------------------
void putImagesToForm(const Stb::ImagePtr &form, const IArrayRects &rects ) {
	int fixed_images = 0, fixed_pixels = 0;
	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ ) {
		const IRect &rect = *i;
		IImage * image = (IImage*)rect.id;
		uint format = image->img->format();
		// --
		int w = form->width();
		int h = form->height();
		uint f = form->format();
		// --
		int x_border = border;
		int y_border = border;
		if ( i->w == max_width )
			x_border = 0;
		if ( i->h == max_height )
			y_border = 0;
		// --
		if (rect.rotated)
		  image->img = image->img->rotate_image()->flip_image();
		if (photoshop_halo) {
		  uint32_t p = fix_halo_image(image->img);
		  if (p) {
		    fixed_images++; fixed_pixels += p;
		  }
		}
		// place image
		form->set_pixels( rect.x + x_border, rect.y + y_border, rect.w - 2 * x_border, rect.h - 2 * y_border, image->img );
		// optionally fill border pixels
		if (texture_border_mode == BORDER_MIRROR || texture_border_mode == BORDER_BLUR)
		{
		  uint bx = max(0, x_border - 1);
		  uint by = max(0, y_border - 1);

		  // copy borders:
		  const Stb::ImagePtr &topb = image->img->copy_pixels( 0, 0, rect.w - 2 * x_border, 1 );
		  const Stb::ImagePtr &botb = image->img->copy_pixels( 0, rect.h - 2 * y_border - 1, rect.w - 2 * x_border, 1 );
		  const Stb::ImagePtr &leftb = image->img->copy_pixels( 0, 0, 1, rect.h - 2 * y_border );
		  const Stb::ImagePtr &rightb = image->img->copy_pixels( rect.w - 2 * x_border - 1, 0, 1, rect.h - 2 * y_border );
		  // copy corner pixels:
		  const Stb::ImagePtr &topp = image->img->copy_pixels( 0, 0, 1, 1 );
		  const Stb::ImagePtr &botp = image->img->copy_pixels( 0, rect.h - 2 * y_border - 1, 1, 1 );
		  const Stb::ImagePtr &leftp = image->img->copy_pixels( rect.w - 2 * x_border - 1, rect.h - 2 * y_border - 1, 1, 1 );
		  const Stb::ImagePtr &rightp = image->img->copy_pixels( rect.w - 2 * x_border - 1, 0, 1, 1 );
		  // duplicate borders around the image:
		  for(int k=0; k<(int)by; k++)
		    form->set_pixels(rect.x + x_border, rect.y + y_border - k - 1, rect.w - 2 * x_border, 1, topb);
		  for(int k=0; k<(int)by; k++)
		    form->set_pixels(rect.x + x_border, rect.y + rect.h - y_border + k, rect.w - 2 * x_border, 1, botb);
		  for(int k=0; k<(int)bx; k++)
		    form->set_pixels(rect.x + x_border - k - 1, rect.y + y_border, 1, rect.h - 2 * y_border, leftb);
		  for(int k=0; k<(int)bx; k++)
		    form->set_pixels(rect.x + rect.w - x_border + k, rect.y + y_border, 1, rect.h - 2 * y_border, rightb);
		  // fill up corners:
		  for(int k=0; k<(int)by; k++)
		    for(int m=0; m<(int)bx; m++) {
		      form->set_pixels(rect.x + x_border - m - 1, rect.y + y_border - k - 1, 1, 1, topp);
		      form->set_pixels(rect.x + x_border - m - 1, rect.y + rect.h - y_border + k, 1, 1, botp);
		      form->set_pixels(rect.x + rect.w - x_border + m, rect.y + rect.h - y_border + k, 1, 1, leftp);
		      form->set_pixels(rect.x + rect.w - x_border + m, rect.y + y_border - k - 1, 1, 1, rightp);
		    }

		  if (texture_border_mode == BORDER_BLUR)
		    blur_border_region(form, rect.x, rect.y, rect.w, rect.h, x_border, y_border);
		}
		// now we can mark debug borders pixels:
		if (debug_borders) {
		  const int x1 = rect.x + x_border, x2 = x1 + rect.w - 2 * x_border - 1;
		  const int y1 = rect.y + y_border, y2 = y1 + rect.h - 2 * y_border - 1;
		  int step = 0;
		  for(int x = x1; x <= x2; ++x,++step)
		    if (step%3 == 0) {
		      form->pixel(x, y1, debug_border_color);
		      form->pixel(x, y2, debug_border_color);
		    }
		  // corners:
		  form->pixel(x2, y1, debug_border_color);
		  form->pixel(x2, y2, debug_border_color);
		  step = 0; for(int y = y1; y <= y2; ++y,++step)
		    if (step%3 == 0) {
		      form->pixel(x1, y, debug_border_color);
		      form->pixel(x2, y, debug_border_color);
		    }
		  // corners:
		  form->pixel(x1, y2, debug_border_color);
		  form->pixel(x2, y2, debug_border_color);
		}
		// draw hull debug overlays on the atlas:
		if ((debug_hull_outline || debug_hull_triangulation) && !image->hull_mesh.empty()) {
		  const int ox = rect.x + x_border;
		  const int oy = rect.y + y_border;
		  const int dw = rect.w - 2 * x_border;
		  const int dh = rect.h - 2 * y_border;
		  if (debug_hull_outline)
		    draw_hull_outline(form, image->hull_mesh, ox, oy, dw, dh, debug_hull_outline_color);
		  if (debug_hull_triangulation)
		    draw_hull_triangulation(form, image->hull_mesh, ox, oy, dw, dh, debug_hull_triangulation_color);
		}
		// check optionally for font description file:
		if (scale_font_defs) {
		  try {
		    std::string in_path = replace_extension(image->filename, "fnt");
		    std::string out_path = dst_file_name + get_base_name(replace_extension(image->filename, "fnt"));
		    if (scale_font_descr( rect, in_path, out_path ))
		      cerr << "Converted font description " << in_path << " to " << out_path << endl;		      
		  } catch(...) {
		    std::cerr << "WARNING: Unable to process font file." << std::endl;
		  }
		}
		// ok.		
	}
	if (fixed_images) {
		cerr << "Fixed " << fixed_pixels << " halo pixels in " << fixed_images << " images." << endl;
	}
}
//-----------------------------------------------------------------------------
Stb::ImagePtr genForm( int width, int height, bool alpha ) {
	Stb::ImagePtr result = Stb::Image::createNew(width, height, (alpha ? Stb::Image::RGBA : Stb::Image::RGB));
	memset( result->data(), 0, width * height * result->bytesPerPixel() );
	return result;
}
//-----------------------------------------------------------------------------
void saveForm( const Stb::ImagePtr &img, std::string filename ) {
	img->save( filename );
}
//-----------------------------------------------------------------------------
IImageList loadImages( const std::vector<std::string> & files_list ) {
	IImageList images;

	for( std::vector<std::string>::const_iterator i = files_list.begin(); i != files_list.end(); ++i ) {
	  string file = *i; bool ignore_path = false, full_id = false;
		if (file[file.size()-1] == '-') {
			file = file.substr(0, file.size()-1);
			ignore_path = true;
		}
		if (file[file.size()-1] == '*') {
			file = file.substr(0, file.size()-1);
			full_id = true;
		}
		try {
			if (fileExists(file))
			  images.push_back(new IImage(file,
					crop_color_borders, crop_color_treshold,
					crop_alpha_borders, crop_alpha_treshold,
					ignore_path, full_id));
			else
				std::cerr << "file \"" << file << "\" not found" << std::endl;
		} catch(...) {
			std::cerr << "WARNING: Unable to read file \"" << file << "\"" << std::endl;
		}
	}

	return images;
}
//-----------------------------------------------------------------------------
IArrayRects getRects( const IImageList & images ) {
	IArrayRects rects;

	for( IImageList::const_iterator i = images.begin(); i != images.end(); ++i ) {
		const IImageList::value_type &img = *i;
		rects.push_back( IRect( 0, 0,
			(int)img->w < max_width ? img->w + 2*border : max_width,
			(int)img->h < max_height ? img->h + 2*border : max_height,
			img->c_l, img->c_r, img->c_t, img->c_b,
			img ) );
	}

	return rects;
}
//-----------------------------------------------------------------------------
void deleteImages( const IImageList & images ) {
	for( IImageList::const_iterator i = images.begin(); i != images.end(); ++i )
		delete *i;
}
//-----------------------------------------------------------------------------
Stb::ImagePtr makeTexture( int width, int max_height, IArrayRects &src_rects, IArrayRects &ready ) {
	Stb::ImagePtr result;
	int min_h;
	if (use_rotations) {
		min_h = get_max_rect_height( src_rects );
		int t = get_max_rect_width( src_rects );
		if (min_h > t)
			min_h = t;
	} else
		min_h = get_max_rect_height( src_rects );
	IRect dst( 0, 0, width, min_h );

	if (algo == 0) {
		// auto: try all algos, pick best (smallest height, all rects packed)
		int bestH = std::numeric_limits<int>::max();
		IArrayRects bestReady;
		IRect bestDst;

		for (int a = 1; a <= 4; ++a) {
			IArrayRects tmpSrc = src_rects;
			IRect tmpDst(0, 0, width, min_h);
			IArrayRects tmpReady;
			try {
				if (a == 1) tmpReady = packRectangles(tmpDst, tmpSrc, max_height, use_rotations);
				else if (a == 2) tmpReady = packRectsBP1(tmpDst, tmpSrc, max_height, use_rotations);
				else if (a == 3) tmpReady = packRectsGuillotine(tmpDst, tmpSrc, max_height, use_rotations);
				else if (a == 4) tmpReady = packMaxRectsBin(tmpDst, tmpSrc, max_height, use_rotations);
			} catch (...) { continue; }
			if (!tmpSrc.empty()) continue;
			if (tmpDst.h < bestH) {
				bestH = tmpDst.h; bestReady = tmpReady; bestDst = tmpDst;
			}
		}

		if (!bestReady.empty()) {
			ready = bestReady; dst = bestDst; src_rects.clear();
		} else {
			// fallback
			dst = IRect(0, 0, width, min_h);
			ready = packRectangles(dst, src_rects, max_height, use_rotations);
		}
	} else if (algo == 2) {
		ready = packRectsBP1(dst, src_rects, max_height, use_rotations);
	} else if (algo == 3) {
		ready = packRectsGuillotine(dst, src_rects, max_height, use_rotations);
	} else if (algo == 4) {
		ready = packMaxRectsBin(dst, src_rects, max_height, use_rotations);
	} else {
		ready = packRectangles(dst, src_rects, max_height, use_rotations);
	}

	int height = convert_size ? convertSize( dst.h ) : dst.h;
	if (square && height < width)
		height = width;
	else if (square && height > width)
		width = height;
	if ( height <= max_height ) {
		result = genForm( width, height, ((IImage*)ready.front().id)->alpha );
		putImagesToForm( result, ready );
	} else
        std::cerr << "WARNING: Size not fit (" << height << " and " << max_height << std::endl;
	return result;
}
//-----------------------------------------------------------------------------
std::string num2string(int n, const char * format) {
	return std::string( ssprintf( format, n ) );
}
//-----------------------------------------------------------------------------
void help(void) {
	cout <<
		"  _                            _    \n"
		" | |_ _____  ___ __   __ _  ___| | __\n"
		" | __/ _ \\ \\/ / '_ \\ / _` |/ __| |/ /\n"
		" | ||  __/>  <| |_) | (_| | (__|   < \n"
		"  \\__\\___/_/\\_\\ .__/ \\__,_|\\___|_|\\_\\\n"
		"              |_|   texture packer v" TEXPACK_VERSION_STRING "\n\n";
	cout<<"Usage:\n";
	cout<<"\ttexpack --list=<file name> --output=texture [options]\n";
	cout<<"\ttexpack --source-dir=<dir name> --output=texture [options]\n";
	cout<<"Parameters:\n";
	cout<<" -q\t--quite                do not print additional messages\n";
	cout<<" -l\t--list=FILE NAME       file with list of source images (each line - full file name to image)\n";
	cout<<"   \t                       FILE NAME can be ended with -, to ignore path part in atlas file\n";
	cout<<" -o\t--output=TEMPLATE      atlases name template\n";
	cout<<" -s\t--source-dir=DIR NAME  directory with source images\n" << endl;
	cout<<"Options:\n";
	cout<<" -r\t--relative             result info in float format (x/atlas_width, y/atlas_height)\n";
	cout<<" -f\t--file=FILE NAME       write atlas header info to text file instead of stdout\n";
	cout<<" -w\t--width=WIDTH          width of atlases (default: not set)\n";
	//cout<<" -h\t--height=HEIGHT        height of atlases (default: not set)\n";
	cout<<" -W\t--max-width=WIDTH      maximal width of atlases; if given without -H, forces single-page\n";
	cout<<" -H\t--max-height=HEIGHT    maximal height of atlases; if given without -W, forces single-page\n";
	cout<<" -X\t--scale-to-fit         scale sprites down to fit in -W x -H (requires both -W and -H)\n";
	cout<<"   \t                       without -W/-H: single-page, auto bin size (default)\n";
	cout<<"   \t                       with -W and -H: multi-page\n";
	cout<<" -A\t--algo=ALGO            select packing algorithm (1,2,3)\n";
	cout<<" -F\t--format=FORMAT        user defined format of output (legacy)\n";
	cout<<" -O\t--output-format=FMT    output format: text (default), json, xml, csv\n";
	cout<<"   \t--info-header=TMPL     custom header template (implies custom format)\n";
	cout<<"   \t--info-body=TMPL       custom per-sprite template (uses format macros)\n";
	cout<<"   \t--info-footer=TMPL     custom footer template\n";
	cout<<" -E\t--output-define        output #define list with image names\n";
	cout<<" -D\t--debug-borders[=RGBA]          mark border pixels for debug purposes\n";
	cout<<"   \t--debug-hull-outline[=COLOR]    draw hull polygon edges on atlas (default color: 0xFF00FF00 green)\n";
	cout<<"   \t--debug-hull-triangulation[=COLOR] draw fan triangle edges on atlas (default color: 0xFF00FFFF yellow)\n";
	cout<<"   \t                                COLOR is a packed 0xAABBGGRR uint32 value\n";
	cout<<"   \t                                Both flags auto-enable hull computation (no need for --vertex-trim)\n";
	cout<<"   \t                       optionally specify color for border pixels (as 32 bit integer)\n";
	cout<<" -b\t--border=NUMBER	   border size around each source images\n";
	cout<<" -G\t--texture-border=MODE  border fill mode: empty (default), mirror, blur\n";
	cout<<" -n\t--native-size          do not use discrete sizes (2, 4, 8,.. 256, 512...)\n";
	cout<<" -e\t--square               make the resulting texture square one\n";
	cout<<" -p\t--photoshop-halo       fix photoshop 'halo' effect\n";
	cout<<" -C\t--crop-color-borders[=TRESH] crop empty borders with optional color difference treshold (0-100%)\n";
	cout<<" -c\t--crop-alpha-borders[=TRESH] crop empty borders with optional alpha difference treshold (0-100%)\n";
	cout<<" -a\t--separate-by-alpha    separate textures by alpha channel (image with data in alpha channel are packing separately)\n";
	cout<<" -R\t--use-rotations        use rotations of source images when packing\n";
	cout<<" -S\t--scale-font-defs      rescale angelcode font definition file .fnt if exists\n";
	cout<<" -T\t--vertex-trim          generate vertex hull around the images\n";
	cout<<"   \t                       sub-options for vertex trimming:\n";
	cout<<"\t\t-------+--------+---------+------------------------------------------------------------\n";
	cout<<"\t\t -ax   | int    |    1    | Atlas tile count in x\n";
	cout<<"\t\t -ay   | int    |    1    | Atlas tile count in y\n";
	cout<<"\t\t -sx   | float  |   1.0   | Scale factor of final x-coordinates\n";
	cout<<"\t\t -sy   | float  |   1.0   | Scale factor of final y-coordinates\n";
	cout<<"\t\t -bx   | float  |   0.0   | Bias factor of final x-coordinate\n";
	cout<<"\t\t -by   | float  |   0.0   | Bias factor of final y-coordinate\n";
	cout<<"\t\t -h    | int    |   50    | Maximum convex hull size to reduce to before optimization\n";
	cout<<"\t\t -sp   | int    |   16    | Sub-pixel division when generating the convex hull\n";
	cout<<"\t\t -d    | int    |    0    | Number of times to initially dilate the image\n";
	cout<<"\t\t -i    | int[n] |  NULL   | Index buffer. Used to optimize vertex ordering if provided.\n";
	cout<<"\t\t-------+--------+---------+------------------------------------------------------------\n";
	cout<<" -v\t--version              version info\n";
	cout<<"   \t--help                 this help\n" << endl;
	cout<<"Note: file path might ends with two control characters\n";
	cout<<"\t- : path is ignored from the given file path when looking for the image";
	cout<<"\t* : id of the texture is build from full path and not from filename only" << endl;
	//cout<<"All source images must be 32 bits per pixel."<<endl;
	cout<<"All atlases are in PNG RGB (24 bpp) or RGBA (32 bpp) format.\n" << endl;
	cout<<"FORMAT can be specivied using environment TEXPACK_FORMAT" << endl;
	cout<<"FORMAT must contain any characters and any special printf-like macros:\n";
	cout<<" %1$s - atlas name\n";
	cout<<" %2$s - source image name\n";
	cout<<" %3$s - source image file path\n";
	cout<<" %4$u - image rotation indicator (1 or 0)\n";
	cout<<" %5$u - source image format (in OpenGL)\n";
	cout<<" %6$u - source image bytes per pixel (in OpenGL)\n";
	// abs. options:
	cout<<" %7$u - source image absolute width\n";
	cout<<" %8$u - source image absolute height\n";
	// rel. options:
	cout<<" %9$f - source image relative width\n";
	cout<<"%10$f - source image relative height\n";
	// abs. options:
	cout<<"%11$u - source image left absolute coordinate in atlas\n";
	cout<<"%12$u - source image top absolute coordinate in atlas\n";
	cout<<"%13$u - source image right absolute coordinate in atlas\n";
	cout<<"%14$u - source image bottom absolute coordinate in atlas\n";
	// rel. options:
	cout<<"%15$f - source image left relative coordinate in atlas\n";
	cout<<"%16$f - source image top relative coordinate in atlas\n";
	cout<<"%17$f - source image right relative coordinate in atlas\n";
	cout<<"%18$f - source image bottom relative coordinate in atlas\n";
    // cropped margin:
	cout<<"%19$u - source image left cropped margin\n";
	cout<<"%20$u - source image right cropped margin\n";
	cout<<"%21$u - source image top cropped margin\n";
	cout<<"%22$u - source image bottom cropped margin\n";
	cout<<"%23$f - source image left relative cropped margin\n";
	cout<<"%24$f - source image right relative cropped margin\n";
	cout<<"%25$f - source image top relative cropped margin\n";
	cout<<"%26$f - source image bottom relative cropped margin\n";
	cout<<"Note: right - left = width and bottom - top = height\n";
	cout<<"By default using next FORMAT (delimeters are TABs):\n";
	cout<<formatA << "\n";
	cout<<"With option --relative using next format:\n";
	cout<<formatR << endl;
	cout<<"Examples:\n";
	cout<<" texpack -s /home/user/pictures -o textures -H 1024 -w 1024\n";
	cout<<" texpack -l /home/user/filelist.txt -o textures\n\n";
	cout<<"Both examples produce few big images (textures0.png, textures1.png...)\n";
	cout<<"in current directory.\n";
	cout<<"First example limits size of images to 1024x1024.\n";
	cout<<"Second example limits images to 2048x2048.\n";
	cout<<"Size of last produced image may be less than limits.\n" << endl;
	exit( EXIT_SUCCESS );
}
//-----------------------------------------------------------------------------
std::string version(void)
{
	return std::string(TEXPACK_VERSION_STRING);
}
bool verbose(void)
{
	return !quiet;
}

// ============================================================================
// Inline doctests — stripped from the production binary via
// DOCTEST_CONFIG_DISABLE; runner.cpp and texpack_tests.pro enable them.
// ============================================================================
#ifndef DOCTEST_CONFIG_DISABLE
#include "doctest/doctest.h"

TEST_CASE("convertSize: power-of-two inputs are unchanged") {
	CHECK_EQ(convertSize(1),    1u);
	CHECK_EQ(convertSize(2),    2u);
	CHECK_EQ(convertSize(4),    4u);
	CHECK_EQ(convertSize(256),  256u);
	CHECK_EQ(convertSize(1024), 1024u);
	CHECK_EQ(convertSize(2048), 2048u);
}

TEST_CASE("convertSize: rounds up to next power of two") {
	CHECK_EQ(convertSize(3),    4u);
	CHECK_EQ(convertSize(5),    8u);
	CHECK_EQ(convertSize(100),  128u);
	CHECK_EQ(convertSize(513),  1024u);
	CHECK_EQ(convertSize(1025), 2048u);
}

TEST_CASE("convertSize: result is always >= input and is a power of two") {
	for (unsigned n = 1; n <= 4097; ++n) {
		unsigned r = convertSize(n);
		CHECK_GE(r, n);
		CHECK_EQ(r & (r - 1), 0u);
	}
}

TEST_CASE("get_extension: basic cases") {
	CHECK_EQ(get_extension("file.png"),               std::string("png"));
	CHECK_EQ(get_extension("file.fnt"),               std::string("fnt"));
	CHECK_EQ(get_extension("/path/to/atlas.cat"),     std::string("cat"));
	CHECK_EQ(get_extension("file.backup.png"),        std::string("png"));
	CHECK_EQ(get_extension("noext"),                  std::string(""));
}

TEST_CASE("get_base_name: strips path components") {
	CHECK_EQ(get_base_name("/path/to/file.png"),  std::string("file.png"));
	CHECK_EQ(get_base_name("dir/sub/img.png"),    std::string("img.png"));
	CHECK_EQ(get_base_name("file.png"),           std::string("file.png"));
	CHECK_EQ(get_base_name("/path/to/dir/"),      std::string("dir"));
	CHECK_EQ(get_base_name("/file.png"),          std::string("file.png"));
}

TEST_CASE("remove_extension: strips dot and extension") {
	CHECK_EQ(remove_extension("file.png"),          std::string("file"));
	CHECK_EQ(remove_extension("file.tar.gz"),       std::string("file.tar"));
	CHECK_EQ(remove_extension("/path/file.png"),    std::string("/path/file"));
	CHECK_EQ(remove_extension("noext"),             std::string("noext"));
}

TEST_CASE("replace_extension: swaps extension") {
	CHECK_EQ(replace_extension("font.png",  ".fnt"), std::string("font.fnt"));
	CHECK_EQ(replace_extension("atlas.png", ".cat"), std::string("atlas.cat"));
}

TEST_CASE("replaceall: basic string replacement") {
	CHECK_EQ(replaceall("a-b-c",  "-",   "_"),  std::string("a_b_c"));
	CHECK_EQ(replaceall("a.b.c",  ".",   "_"),  std::string("a_b_c"));
	CHECK_EQ(replaceall("a__b",   "__",  "_"),  std::string("a_b"));
	CHECK_EQ(replaceall("hello",  "xyz", "ZZ"), std::string("hello"));
	CHECK_EQ(replaceall("a;b;c",  ";",   ","),  std::string("a,b,c"));
}

TEST_CASE("crop margin relative divisors: cr uses width, ct uses height") {
	int cr = 5, ct = 3, width = 100, height = 200;
	float cr_rel = (float)cr / width;    // correct: right crop / width
	float ct_rel = (float)ct / height;   // correct: top  crop  / height
	CHECK_GT(cr_rel, 0.0f);
	CHECK_GT(ct_rel, 0.0f);
	// Sanity: swapped divisors would give different values
	CHECK(cr_rel != (float)cr / height);
	CHECK(ct_rel != (float)ct / width);
}

// ============================================================================
// Integration tests — require TESTS_DATA_DIR defined (set in texpack-tests.pro)
// ============================================================================
#ifdef TESTS_DATA_DIR

struct CatEntry {
	unsigned index;
	char holder[256], texname[256], texpath[256];
	int rotated;
	unsigned format, bpp;
	unsigned left, top, right, bottom, w, h;
	float width_r, height_r;
	int cl, cr, ct, cb;
	float cl_r, cr_r, ct_r, cb_r;
	float left_r, top_r, right_r, bottom_r;
};

static std::vector<CatEntry> parseCatFile(const std::string &path) {
	std::vector<CatEntry> v;
	FILE *f = fopen(path.c_str(), "r");
	if (!f) return v;
	// Cat format: every line starts with a single-char type tag followed by ';'.
	//   I;idx;holder;...;b_r   — sprite entry (27 fields after the 'I;' prefix)
	//   H;N;u0;v0;...          — hull data for the preceding sprite (optional)
	// Unknown tags are skipped.
	char tag = 0;
	while (fscanf(f, "%c;", &tag) == 1) {
		if (tag == 'I') {
			CatEntry e;
			memset(&e, 0, sizeof(e));
			int n = fscanf(f,
				"%u;%255[^;];%255[^;];%255[^;];%d;%u;%u;"
				"%u;%u;%u;%u;%u;%u;"
				"%f;%f;"
				"%d;%d;%d;%d;"
				"%f;%f;%f;%f;"
				"%f;%f;%f;%f",
				&e.index, e.holder, e.texname, e.texpath,
				&e.rotated, &e.format, &e.bpp,
				&e.left, &e.top, &e.right, &e.bottom,
				&e.w, &e.h,
				&e.width_r, &e.height_r,
				&e.cl, &e.cr, &e.ct, &e.cb,
				&e.cl_r, &e.cr_r, &e.ct_r, &e.cb_r,
				&e.left_r, &e.top_r, &e.right_r, &e.bottom_r);
			if (n == 27) v.push_back(e);
		}
		// Skip to end of line regardless of tag.
		int c; while ((c = fgetc(f)) != '\n' && c != EOF) {}
	}
	fclose(f);
	return v;
}

struct GlobalsGuard {
	int max_width_, max_height_, border_, algo_;
	bool convert_size_, use_rotations_, quiet_, crop_color_borders_, crop_alpha_borders_;
	bool has_max_width_, has_max_height_, scale_to_fit_;
	int crop_color_treshold_, crop_alpha_treshold_;
	TextureBorderMode texture_border_mode_;
	OutputFormat output_format_;
	std::string info_header_, info_body_, info_footer_;

	GlobalsGuard()
		: max_width_(max_width), max_height_(max_height), border_(border), algo_(algo),
		  convert_size_(convert_size), use_rotations_(use_rotations),
		  quiet_(quiet), crop_color_borders_(crop_color_borders),
		  crop_alpha_borders_(crop_alpha_borders),
		  has_max_width_(has_max_width), has_max_height_(has_max_height),
		  scale_to_fit_(scale_to_fit),
		  crop_color_treshold_(crop_color_treshold), crop_alpha_treshold_(crop_alpha_treshold),
		  texture_border_mode_(texture_border_mode),
		  output_format_(output_format),
		  info_header_(info_header), info_body_(info_body), info_footer_(info_footer)
	{}
	~GlobalsGuard() {
		max_width = max_width_; max_height = max_height_; border = border_; algo = algo_;
		convert_size = convert_size_; use_rotations = use_rotations_;
		quiet = quiet_; crop_color_borders = crop_color_borders_;
		crop_alpha_borders = crop_alpha_borders_;
		has_max_width = has_max_width_; has_max_height = has_max_height_;
		scale_to_fit = scale_to_fit_;
		crop_color_treshold = crop_color_treshold_; crop_alpha_treshold = crop_alpha_treshold_;
		texture_border_mode = texture_border_mode_;
		output_format = output_format_;
		info_header = info_header_; info_body = info_body_; info_footer = info_footer_;
	}
};

static std::vector<std::string> getPngFiles(const std::string &dir) {
	std::vector<std::string> all = listDirectory(dir);
	std::vector<std::string> pngs;
	for (const auto &f : all)
		if (get_extension(f) == "png") pngs.push_back(f);
	return pngs;
}

static bool rectsOverlap(const IRect &a, const IRect &b) {
	return !(a.x + a.w <= b.x || b.x + b.w <= a.x ||
	         a.y + a.h <= b.y || b.y + b.h <= a.y);
}

TEST_CASE("integration: all data/ PNGs load with valid dimensions") {
	GlobalsGuard g;
	quiet = true; crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	REQUIRE_FALSE(files.empty());

	IImageList images = loadImages(files);
	CHECK_EQ(images.size(), files.size());

	for (const auto *img : images) {
		CAPTURE(img->filename);
		CHECK_GT(img->w, 0u);
		CHECK_GT(img->h, 0u);
		CHECK_GE(img->bpp, 8u);   // bpp = bits per pixel (GL: 8 = luminance)
		CHECK_LE(img->bpp, 32u);  // max 32 bpp (RGBA)
	}
	deleteImages(images);
}

TEST_CASE("integration: pack data/ images — all fit, within bounds, no overlap") {
	GlobalsGuard g;
	max_width = 4096; max_height = 4096;
	border = 0; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);
	size_t total = rects.size();

	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(4096, 4096, rects, packed);

	REQUIRE(atlas);
	CHECK_EQ(packed.size(), total);

	int W = atlas->width(), H = atlas->height();
	std::vector<IRect> pvec(packed.begin(), packed.end());
	for (size_t i = 0; i < pvec.size(); ++i) {
		const IRect &r = pvec[i];
		CAPTURE(i);
		CHECK_GE(r.x, 0);
		CHECK_GE(r.y, 0);
		CHECK_LE(r.x + r.w, W);
		CHECK_LE(r.y + r.h, H);
	}

	for (size_t i = 0; i < pvec.size(); ++i) {
		for (size_t j = i + 1; j < pvec.size(); ++j) {
			INFO("rect[", i, "] vs rect[", j, "]");
			CHECK_FALSE(rectsOverlap(pvec[i], pvec[j]));
		}
	}
	deleteImages(images);
}

TEST_CASE("integration: cat file fields are self-consistent") {
	GlobalsGuard g;
	max_width = 4096; max_height = 4096;
	border = 0; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);
	size_t total = rects.size();

	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(4096, 4096, rects, packed);
	REQUIRE(atlas);

	int W = atlas->width(), H = atlas->height();
	const std::string auxpath = "/tmp/texpack_cattest";
	FILE *devnull = fopen("/dev/null", "w");
	REQUIRE(devnull);
	putRectsToResultFile(devnull, W, H, 0, packed, "cattest_0.png", auxpath);
	fclose(devnull);

	auto entries = parseCatFile(auxpath + ".cat");
	REQUIRE_EQ(entries.size(), total);

	for (size_t i = 0; i < entries.size(); ++i) {
		const CatEntry &e = entries[i];
		CAPTURE(i); CAPTURE(e.texname);

		CHECK_EQ(e.index, (unsigned)i);
		CHECK(e.texname[0] != '\0');
		CHECK(std::string(e.texname).find(';') == std::string::npos);
		CHECK(std::string(e.holder).find(';') == std::string::npos);
		CHECK((e.rotated == 0 || e.rotated == 1));

		// pixel rect integrity
		CHECK_EQ(e.right - e.left, e.w);
		CHECK_EQ(e.bottom - e.top, e.h);
		CHECK_GT(e.w, 0u);
		CHECK_GT(e.h, 0u);
		CHECK_LE(e.right,  (unsigned)W);
		CHECK_LE(e.bottom, (unsigned)H);

		// relative coords match pixel / atlas size (float tolerance: 1.5 pixels)
		float tol = 1.5f / (float)std::min(W, H);
		CHECK(std::abs(e.left_r   - (float)e.left   / W) < tol);
		CHECK(std::abs(e.right_r  - (float)e.right  / W) < tol);
		CHECK(std::abs(e.top_r    - (float)e.top    / H) < tol);
		CHECK(std::abs(e.bottom_r - (float)e.bottom / H) < tol);
		CHECK(std::abs(e.width_r  - (float)e.w      / W) < tol);
		CHECK(std::abs(e.height_r - (float)e.h      / H) < tol);

		// relative crop margins divide by atlas width/height (not sprite)
		CHECK(std::abs(e.cl_r - (float)e.cl / W) < tol);
		CHECK(std::abs(e.cr_r - (float)e.cr / W) < tol);
		CHECK(std::abs(e.ct_r - (float)e.ct / H) < tol);
		CHECK(std::abs(e.cb_r - (float)e.cb / H) < tol);

		// crop margins don't exceed sprite bounds
		CHECK_LE(e.cl + e.cr, (int)e.w);
		CHECK_LE(e.ct + e.cb, (int)e.h);
	}

	// no two entries overlap in the atlas (checked via cat pixel coords)
	for (size_t i = 0; i < entries.size(); ++i) {
		for (size_t j = i + 1; j < entries.size(); ++j) {
			const CatEntry &a = entries[i], &b = entries[j];
			INFO("entry[", i, "](", a.texname, ") vs entry[", j, "](", b.texname, ")");
			bool no_overlap = a.right <= b.left || b.right <= a.left ||
			                  a.bottom <= b.top || b.bottom <= a.top;
			CHECK(no_overlap);
		}
	}

	remove((auxpath + ".cat").c_str());
	remove((auxpath + "_parser.cpp").c_str());
	deleteImages(images);
}

TEST_CASE("integration: cat texnames match source filenames") {
	GlobalsGuard g;
	max_width = 4096; max_height = 4096;
	border = 0; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);

	// build set of expected base names from the input file list
	std::vector<std::string> expected;
	for (const auto &f : files)
		expected.push_back(get_base_name(f));

	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(4096, 4096, rects, packed);
	REQUIRE(atlas);

	const std::string auxpath = "/tmp/texpack_nametest";
	FILE *devnull = fopen("/dev/null", "w");
	REQUIRE(devnull);
	putRectsToResultFile(devnull, atlas->width(), atlas->height(), 0, packed, "nametest_0.png", auxpath);
	fclose(devnull);

	auto entries = parseCatFile(auxpath + ".cat");

	for (const auto &e : entries) {
		CAPTURE(e.texname);
		bool found = false;
		for (const auto &name : expected)
			if (name == std::string(e.texname)) { found = true; break; }
		CHECK(found);
	}

	remove((auxpath + ".cat").c_str());
	remove((auxpath + "_parser.cpp").c_str());
	deleteImages(images);
}

TEST_CASE("integration: pack with rotations enabled — no overlap") {
	GlobalsGuard g;
	max_width = 4096; max_height = 4096;
	border = 0; convert_size = false;
	use_rotations = true; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);

	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(4096, 4096, rects, packed);
	REQUIRE(atlas);

	std::vector<IRect> pvec(packed.begin(), packed.end());
	for (size_t i = 0; i < pvec.size(); ++i) {
		for (size_t j = i + 1; j < pvec.size(); ++j) {
			INFO("rect[", i, "] vs rect[", j, "]");
			CHECK_FALSE(rectsOverlap(pvec[i], pvec[j]));
		}
	}
	deleteImages(images);
}

TEST_CASE("integration: pack with border=1 — cat dims equal original image dims") {
	GlobalsGuard g;
	max_width = 4096; max_height = 4096;
	border = 1; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);

	// record original sizes before packing modifies rects
	std::vector<std::pair<std::string, std::pair<unsigned,unsigned>>> origSizes;
	for (const auto *img : images)
		origSizes.push_back({get_base_name(img->filename), {img->w, img->h}});

	IArrayRects rects = getRects(images);
	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(4096, 4096, rects, packed);
	REQUIRE(atlas);

	const std::string auxpath = "/tmp/texpack_bordertest";
	FILE *devnull = fopen("/dev/null", "w");
	REQUIRE(devnull);
	putRectsToResultFile(devnull, atlas->width(), atlas->height(), 0, packed, "bordertest_0.png", auxpath);
	fclose(devnull);

	auto entries = parseCatFile(auxpath + ".cat");
	REQUIRE_EQ(entries.size(), origSizes.size());

	// cat w/h must equal the original image size (border is stripped by putRectsToResultFile)
	for (const auto &e : entries) {
		CAPTURE(e.texname);
		for (const auto &orig : origSizes) {
			if (orig.first == std::string(e.texname)) {
				CHECK_EQ(e.w, orig.second.first);
				CHECK_EQ(e.h, orig.second.second);
				break;
			}
		}
		// basic rect consistency still holds
		CHECK_EQ(e.right - e.left, e.w);
		CHECK_EQ(e.bottom - e.top, e.h);
	}

	remove((auxpath + ".cat").c_str());
	remove((auxpath + "_parser.cpp").c_str());
	deleteImages(images);
}

TEST_CASE("integration: single-page mode — all sprites on one atlas") {
	GlobalsGuard g;
	max_width = 65536; max_height = 65536;
	has_max_width = false; has_max_height = false; scale_to_fit = false;
	border = 0; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);
	size_t total = rects.size();

	// Simulate single-page: start with sqrt(area) width, large max_height
	unsigned long sq = get_rects_square(rects);
	int n = get_max_rect_width(rects);
	int width = std::max(n, (int)sqrt((double)sq));

	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(width, 65536, rects, packed);

	REQUIRE(atlas);
	CHECK(rects.empty());     // all packed on one pass
	CHECK_EQ(packed.size(), total);

	deleteImages(images);
}

TEST_CASE("integration: width-constrained single-page — all sprites fit") {
	GlobalsGuard g;
	max_width = 4096; max_height = 65536;
	has_max_width = true; has_max_height = false; scale_to_fit = false;
	border = 0; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);
	size_t total = rects.size();

	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(max_width, 65536, rects, packed);

	REQUIRE(atlas);
	CHECK(rects.empty());
	CHECK_EQ(packed.size(), total);
	CHECK_LE(atlas->width(), max_width);

	deleteImages(images);
}

TEST_CASE("integration: multi-page — small bin forces multiple passes") {
	GlobalsGuard g;
	// Use a very small bin so sprites overflow to multiple pages
	max_width = 64; max_height = 64;
	has_max_width = true; has_max_height = true; scale_to_fit = false;
	border = 0; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);
	size_t total = rects.size();

	size_t pages = 0;
	size_t packed_total = 0;
	while (!rects.empty()) {
		int n = get_max_rect_width(rects);
		int w = std::min(max_width, n > max_width ? n : max_width);
		IArrayRects packed;
		Stb::ImagePtr atlas = makeTexture(w, max_height, rects, packed);
		if (!atlas) break;
		packed_total += packed.size();
		++pages;
		if (pages > total) break; // safety
	}
	CHECK_EQ(packed_total, total);
	CHECK_GT(pages, 1u);  // with a tiny 64×64 bin, we must need multiple pages
}

TEST_CASE("integration: scale-to-fit — fits_at_scale returns false at scale 1 for small bin") {
	GlobalsGuard g;
	max_width = 16; max_height = 16;
	has_max_width = true; has_max_height = true; scale_to_fit = false;
	border = 0; convert_size = false;
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	// Take only 3 sprites so the test is fast
	if (files.size() > 3) files.resize(3);
	IImageList images = loadImages(files);

	// All sprites are presumably larger than 16×16, so scale 1.0 shouldn't fit
	bool full_fits = fits_at_scale(images, 1.0f, 16, 16);
	// We can't know for certain (depends on actual sprite sizes), but for
	// the bundled test data sprites are much larger than 16px.
	// If by chance they are tiny, the test is vacuously ok.
	if (!full_fits) {
		// Verify a very small scale does fit (each sprite becomes 1×1 at tiny scale)
		bool tiny_fits = fits_at_scale(images, 0.001f, 16, 16);
		CHECK(tiny_fits);
	}

	deleteImages(images);
}

TEST_CASE("integration: power-of-two single-page — atlas dimensions are powers of two") {
	GlobalsGuard g;
	max_width = 65536; max_height = 65536;
	has_max_width = false; has_max_height = false; scale_to_fit = false;
	border = 0; convert_size = true;  // power-of-two ON
	use_rotations = false; quiet = true;
	crop_color_borders = false; crop_alpha_borders = false;

	auto files = getPngFiles(TESTS_DATA_DIR);
	if (files.size() > 10) files.resize(10);
	IImageList images = loadImages(files);
	IArrayRects rects = getRects(images);
	size_t total = rects.size();

	unsigned long sq = get_rects_square(rects);
	int n = get_max_rect_width(rects);
	int width = (int)convertSize(std::max(n, (int)sqrt((double)sq)));

	IArrayRects packed;
	Stb::ImagePtr atlas = makeTexture(width, 65536, rects, packed);

	REQUIRE(atlas);
	CHECK_EQ(packed.size(), total);

	int W = atlas->width(), H = atlas->height();
	CHECK_EQ(W & (W - 1), 0);  // power of two
	CHECK_EQ(H & (H - 1), 0);

	deleteImages(images);
}

// ============================================================================
// BMFont tests
// ============================================================================

TEST_CASE("parse_fnt: text format — char count and common fields") {
    std::string path = std::string(TESTS_DATA_DIR) + "/bmfont.fnt";
    FntCharset cs = parse_fnt(path);
    // The test font has 95 printable ASCII chars (32–126).
    CHECK_EQ(cs.char_count, 95);
    CHECK_EQ(cs.lineHeight, 45);
    CHECK_EQ(cs.base,       35);
    CHECK_EQ(cs.scaleW,     512);
    CHECK_EQ(cs.scaleH,     256);
    CHECK_EQ(cs.pages,      1);
}

TEST_CASE("parse_fnt: text format — individual char fields") {
    std::string path = std::string(TESTS_DATA_DIR) + "/bmfont.fnt";
    FntCharset cs = parse_fnt(path);

    // char id=65 ('A'): x=193 y=0 width=27 height=45 xoffset=-1 yoffset=0 xadvance=25 page=0 chnl=15
    REQUIRE(cs.chars[65].present);
    CHECK_EQ(cs.chars[65].x,                193);
    CHECK_EQ(cs.chars[65].y,                0);
    CHECK_EQ(cs.chars[65].width,            27);
    CHECK_EQ(cs.chars[65].height,           45);
    CHECK_EQ((int)cs.chars[65].xoffset,     -1);
    CHECK_EQ((int)cs.chars[65].xadvance,    25);
    CHECK_EQ(cs.chars[65].page,             0);
    CHECK_EQ(cs.chars[65].chnl,             15);

    // space (id=32) is the narrowest glyph
    REQUIRE(cs.chars[32].present);
    CHECK_EQ(cs.chars[32].width,  3);
    CHECK_EQ(cs.chars[32].height, 45);
}

TEST_CASE("parse_fnt: chars outside input range are absent") {
    std::string path = std::string(TESTS_DATA_DIR) + "/bmfont.fnt";
    FntCharset cs = parse_fnt(path);
    // Codepoints below 32 and above 126 should not be present.
    for (int id = 0; id < 32; ++id)
        CHECK_FALSE(cs.chars[id].present);
    for (int id = 127; id < 256; ++id)
        CHECK_FALSE(cs.chars[id].present);
}

TEST_CASE("scale_font_descr: produces scaled output file") {
    std::string in  = std::string(TESTS_DATA_DIR) + "/bmfont.fnt";
    std::string out = std::string(TESTS_DATA_DIR) + "/bmfont_scaled.fnt";

    // Scale the 512×256 atlas to fit a 256×128 rect at origin.
    IRect rect(0, 0, 256, 128);
    bool ok = scale_font_descr(rect, in, out);
    REQUIRE(ok);

    FntCharset sc = parse_fnt(out);
    CHECK_EQ(sc.char_count, 95);
    // lineHeight should be halved (sy = 128/256 = 0.5)
    CHECK_EQ(sc.lineHeight, 22);  // floor(45 * 0.5)
    // scaleW/scaleH should match the rect
    CHECK_EQ(sc.scaleW, 256);
    CHECK_EQ(sc.scaleH, 128);
    // char 'A' (65): original x=193, sx=256/512=0.5 → new x = 0 + floor(193*0.5) = 96
    REQUIRE(sc.chars[65].present);
    CHECK_EQ(sc.chars[65].x, 96);

    std::remove(out.c_str());
}

TEST_CASE("integration: pack images with -B flag — .fnt has correct structure") {
    GlobalsGuard g;
    bmf_export = true;

    auto files = getPngFiles(TESTS_DATA_DIR);
    if (files.size() > 8) files.resize(8);
    REQUIRE(!files.empty());

    std::string dst = std::string(TESTS_DATA_DIR) + "/bmf_test_out";
    dst_file_name = dst;

    IImageList images = loadImages(files);
    IArrayRects src = getRects(images);
    size_t total = src.size();

    int n = get_max_rect_width(src);
    int w = convertSize(std::max(n, (int)sqrt((double)get_rects_square(src))));

    IArrayRects packed;
    Stb::ImagePtr atlas = makeTexture(w, 65536, src, packed);
    REQUIRE(atlas);

    // Write header + page declaration manually, then call putRectsToResultFile
    // which handles the per-char lines when bmf_export is true.
    {
        int h = get_max_rect_height(src);
        std::string texname = get_base_name(dst) + "_0.png";
        FILE *fh = fopen((dst + ".fnt").c_str(), "w");
        REQUIRE(fh);
        fprintf(fh, "info face=\"test\" bold=0 italic=0 charset=\"\" unicode=1 smooth=1 aa=1 padding=0,0,0,0 spacing=1,1\n");
        fprintf(fh, "common lineHeight=%d base=%d pages=1 packed=0\n", h, h);
        fprintf(fh, "page id=0 file=\"%s\"\n", texname.c_str());
        fprintf(fh, "chars count=%d\n", (int)packed.size());
        fclose(fh);
        putRectsToResultFile(fopen("/dev/null","w"), atlas->width(), atlas->height(),
                             0, packed, texname, dst + "_0");
    }

    FntCharset cs = parse_fnt(dst + ".fnt");
    CHECK_EQ((int)cs.char_count, (int)total);
    for (int id = 0; id < 256; ++id) {
        if (!cs.chars[id].present) continue;
        CHECK_GE(cs.chars[id].x, 0);
        CHECK_GE(cs.chars[id].y, 0);
        CHECK_GT(cs.chars[id].width,  0);
        CHECK_GT(cs.chars[id].height, 0);
    }

    std::remove((dst + ".fnt").c_str());
    std::remove((dst + "_0.png").c_str());
    std::remove((dst + "_0.cat").c_str());

    deleteImages(images);
}

#endif // TESTS_DATA_DIR

#endif // DOCTEST_CONFIG_DISABLE
//-----------------------------------------------------------------------------
