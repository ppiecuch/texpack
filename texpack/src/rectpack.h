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
#ifndef _RECTPACK_H
#define _RECTPACK_H

#include <list>
#include <cstring>

/**
 * \brief This class defining a rectangle with some properties
 */
class IRect {
 public:
  int x, y;	///< result coordinates
  int w, h;	///< size of rectangle
  int cl, cr;   ///< cropped margin on left and right
  int ct, cb;   ///< cropped margin on top and bottom
  void *id;	///< optional identifier of rectangle
  bool rotated;

 IRect() : x(0), y(0), w(0), h(0), cl(0), cr(0), ct(0), cb(0), id(0), rotated(false) {}
 IRect(int X, int Y, int W, int H,
       int CL = 0, int CR = 0, int CT = 0, int CB = 0,
       void * ID = 0 ) : x(X), y(Y), w(W), h(H), cl(CL), cr(CR), ct(CT), cb(CB), id(ID), rotated(false) {}
 IRect(int W, int H, void * ID = 0 ) : x(0), y(0), w(W), h(H), cl(0), cr(0), ct(0), cb(0), id(ID), rotated(false) {}

  inline bool operator==(const IRect &r) const {
    return x==r.x && y==r.y && w==r.w && h==r.h &&
           cl==r.cl && cr==r.cr && ct==r.ct && cb==r.cb &&
           id==r.id && rotated==r.rotated;
  }
  inline bool operator!=(const IRect &r) const { return !(*this == r); }
  inline const IRect & rotate(void) {
    rotated = !rotated;
    std::swap(w, h);
    return *this;
  }
  inline void flip() { rotate(); }
  int fits(const IRect& r) const {
    if(w == r.w && h == r.h) return 3;
    if(h == r.w && w == r.h) return 4;
    if(w <= r.w && h <= r.h) return 1;
    if(h <= r.w && w <= r.h) return 2;
    return 0;
  }
  long area() const { return (long)w * h; }
  int perimeter() const { return 2*w + 2*h; }

  int l() const { return x; }
  int r() const { return x+w; }
  int t() const { return y; }
  int b() const { return y+h; }
};

/**
 * \brief Array of rectangles
*/
typedef std::list<IRect> IArrayRects;
//-----------------------------------------------------------------------------
int get_min_rect_width( const IArrayRects &rects );
int get_max_rect_width( const IArrayRects &rects );
int get_min_rect_height( const IArrayRects &rects );
int get_max_rect_height( const IArrayRects &rects );
//-----------------------------------------------------------------------------
/**
 * Находит все прямоугольники с максимальной высотой
 * @param rects - набор прямоугольников
 * @return набор прямоугольников
 */
IArrayRects find_rects_with_max_height( const IArrayRects &rects );
//-----------------------------------------------------------------------------
/**
 * Находит все прямоугольники с максимальной шириной
 * @param rects - набор прямоугольников
 * @return набор прямоугольников
 */
IArrayRects find_rects_with_max_width( const IArrayRects &rects );
//-----------------------------------------------------------------------------
/**
 * Находит все прямоугольники с минимальной высотой
 * @param rects - набор прямоугольников
 * @return набор прямоугольников
 */
IArrayRects find_rects_with_min_height( const IArrayRects &rects );
//-----------------------------------------------------------------------------
/**
 * Находит все прямоугольники с минимальной шириной
 * @param rects - набор прямоугольников
 * @return набор прямоугольников
 */
IArrayRects find_rects_with_min_width( const IArrayRects &rects );
//-----------------------------------------------------------------------------
unsigned long get_rects_square( const IArrayRects &rects );
//-----------------------------------------------------------------------------
void sortRectsByHeight( IArrayRects &rects, bool rotate = false );
//-----------------------------------------------------------------------------
void removeRects(IArrayRects &from, const IArrayRects &what );
//-----------------------------------------------------------------------------
IArrayRects divideArray( IArrayRects &rects );
//-----------------------------------------------------------------------------
IArrayRects packRectangles( IRect &dest_rect, IArrayRects &source_rects, int max_height = 0, bool rotate = false );
IArrayRects packRectsBP1( IRect & dest_rect, IArrayRects & source_rects, int max_height = 0, bool rotate = false );
IArrayRects packRectsBP2( IRect & dest_rect, IArrayRects & source_rects, int max_height = 0, bool rotate = false );
IArrayRects packRectsGuillotine( IRect & dest_rect, IArrayRects & source_rects, int max_height = 0, bool rotate = false );
IArrayRects packMaxRectsBin( IRect & dest_rect, IArrayRects & source_rects, int max_height = 0, bool rotate = false );

//-----------------------------------------------------------------------------
#endif //_RECTPACK_H
