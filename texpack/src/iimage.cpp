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
#include "iimage.h"
#include "ierror.h"
#include "crop_border.h"
#include <cstdio>
#include <fstream> // std::ifstream

bool verbose(void);

// Get the directory part of a filename.
inline static std::string Dirname (const std::string path) {
   size_t slash = path.find_last_of ("/");
   
   if (slash == std::string::npos) return ".";
   else return path.substr (0, slash);
}

//-----------------------------------------------------------------------------
IImage::IImage( const std::string &file_name,
		bool cropColor, uint cropColorThreshold,
		bool cropAlpha, uint cropAlphaThreshold,
		bool ignore_path, bool full_id )
  : filename( file_name ), path( ignore_path?"":Dirname(file_name) ), full_id(full_id) {

	std::ifstream fin(filename);
	Stb::ImagePtr image = Stb::Image::loadFromStream(fin);
	if ( !image->valid() )
		throw IError( std::string(filename+": Unable to load image.").c_str() );

	if ( cropColor || cropAlpha ) {
	  img = CropBorders(image, cropColor, cropColorThreshold, cropAlpha, cropAlphaThreshold, c_l, c_r, c_t, c_b);
	  if (verbose() && (c_l || c_r || c_t || c_b))
	    std::cerr << "Cropping " << filename << " of: " <<  c_l << "x" << c_r << "x" << c_t << "x" << c_b << " px" << std::endl;
	} else {
	  img = image;
	  c_l = c_r = c_t = c_b = 0;
	}
	// determine image size
	w = img->width();
	h = img->height();
	format = img->format();
	bpp = 8;
	alpha = false;
	if ( format == Stb::Image::RGBA ) {	// have alpha channel?
		const unsigned char *data = (const unsigned char *)img->data() + 3;	// only alpha channel is interesting
		const long size = w * h;
		for(long i = 0; (i < size) && (!alpha); ++i, data += 4)
			alpha = (*data != 255); // partially transparent pixel found alpha channel used
	}
}
//-----------------------------------------------------------------------------
IImage::~IImage() { }
//-----------------------------------------------------------------------------


