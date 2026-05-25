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
#ifndef _IIMAGE_H
#define _IIMAGE_H

#include <string>
#include "stb/stb_image++.h"
#include "hull_mesh.h"

/**
 * @author Sergey Belyashov
*/
class IImage {
	private:
	protected:
	public:
		std::string filename;
		std::string path;
		Stb::ImagePtr img;

		unsigned w_b, h_b;	     // width and height of base picture
		unsigned c_l, c_r, c_b, c_t; // cropping margins
		unsigned w, h;
		unsigned format, bpp;
		bool alpha;
		bool full_id;		     // id for the image should be created from path+filename
		HullMesh hull_mesh;          // convex hull + triangulation (populated when --vertex-trim is active)

		IImage ( const std::string &file_name,
			 bool cropColor, uint cropColorThreshold, bool cropAlpha, uint cropAlphaThreshold,
			 bool ignore_path = false, bool full_id = false );
		~IImage();
};
//-----------------------------------------------------------------------------

#endif	//_IIMAGE_H
