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
#include "rectpack.h"
#include <vector>
#include <algorithm>
#include <limits>

//-----------------------------------------------------------------------------
/**
 * This class is needed for determine where is free space on form
 */
class IMatrix {
	typedef std::vector<char> IArrayChars;
	private:
		int get_max_width( IArrayChars::const_iterator & i, int count ) const;	///< recursion function to determine max number of free cells in matrix
		int get_min_width( IArrayChars::const_iterator & i, int count ) const;	///< recursion function to determine max number of free cells in matrix
	protected:

		IArrayChars *m_data;
		int m_width, m_height;
		int get_free_x( int y ) const;
		int get_free_y( int x, int start_y ) const;
		bool get(int x, int y) const;
	public:
		IMatrix( int w, int h, bool data = false );
		~IMatrix() { delete m_data; };
		inline bool operator()(int x, int y) const;
		void set_height( int height, bool data = false );
		inline int get_height(void) const;
		void fill(int x, int y, int w, int h, bool data = true );
		int get_free_top(void) const;	///< get lowest free y position
		IRect get_max_rect(void) const;	///< get free rect with maximal height
		void fill_small_rects( int max_width, bool data = true );
		int find_top_for_width( int min_width ) const;
};
//-----------------------------------------------------------------------------
bool IMatrix::operator()(int x, int y) const {
	return get(x,y);
}
//-----------------------------------------------------------------------------
int IMatrix::get_height(void) const {
	return m_height;
}
//-------------------------------------------------
IMatrix::IMatrix( int w, int h, bool data ) :
m_width( w ),
m_height( h ) {
	m_data = new IArrayChars( w * h, (IArrayChars::value_type)data );
}
//-------------------------------------------------
bool IMatrix::get(int x, int y) const {
	return (*m_data)[ y * m_width + x ];
}
//-------------------------------------------------
void IMatrix::set_height( int height, bool data ) {
	m_height = height;
	m_data->resize( height * m_width, (IArrayChars::value_type)data );
}
//-------------------------------------------------
void IMatrix::fill(int x, int y, int w, int h, bool data ) {
	IArrayChars::iterator a = m_data->begin() + y * m_width + x;
	IArrayChars::iterator b;
	for(int i = 0; i < h; i++, a += m_width ) {
		b = a;
		if ( a >= m_data->end() )
			throw 0;
		for( int j = 0; j < w && b < m_data->end(); j++, b++ )
			*b = (IArrayChars::value_type)data;
	}
}
//-------------------------------------------------
int IMatrix::get_free_top(void) const {
	int x = m_width / 2;
	int py = 0, y = m_height - 1;

	if ( get(x, y) )	// in most cases this is false
		x = get_free_x( y );

	while( 1 ) {
		y = get_free_y( x, y ) - 1;
		if ( y < 0 )
			return 0;
		x = get_free_x( y );
		if ( x < 0 )
			return y + 1;
		//y--;
	}
	return py;
}
//-------------------------------------------------
int IMatrix::get_free_x( int y ) const {
	int x = 0;
	IArrayChars::const_iterator a = m_data->begin() + ( y * m_width );

	for( ; x < m_width; x++, a++ )
		if ( *a == (IArrayChars::value_type)false )
			break;

	return ( x >= m_width ) ? -1 : x;
}
//-------------------------------------------------
int IMatrix::get_free_y( int x, int start_y ) const {
	IArrayChars::const_iterator a = m_data->begin() + start_y * m_width + x;

	while( start_y >= 0 ) {
		if ( *a == (IArrayChars::value_type)true )
			break;
		start_y--;
		a -= m_width;
	}

	return start_y + 1;
}
//-------------------------------------------------
IRect IMatrix::get_max_rect(void) const {
	int y = get_free_top();
	if ( y >= m_height )
		return IRect(0,0,0,0);
	IArrayChars::const_iterator i, b = m_data->begin() + ( y * m_width );
	i = b;
	int w = get_max_width( i, m_width );
	int x = i - b;
	return IRect(x, y, w, m_height - y );
}
//-------------------------------------------------
int IMatrix::get_max_width( IArrayChars::const_iterator & i, int count ) const {
	int n;
	for( ; count > 0; count--, i++ )
		if ( *i == (IArrayChars::value_type)false )
			break;

	IArrayChars::const_iterator j = i;
	for( n = 0; count > 0; count--, j++, n++ )
		if ( *j == (IArrayChars::value_type)true )
			break;

	if ( count ) {
		count = get_max_width( j, count );
		if ( count > n ) {
			n = count;
			i = j;
		}
	}

	return n;
}
//-------------------------------------------------
int IMatrix::get_min_width( IArrayChars::const_iterator & i, int count ) const {
	int n;
	for( ; count > 0; count--, i++ )
		if ( *i == (IArrayChars::value_type)false )
			break;

	IArrayChars::const_iterator j = i;
	for( n = 0; count > 0; count--, j++, n++ )
		if ( *j == (IArrayChars::value_type)true )
			break;

	if ( count ) {
		count = get_min_width( j, count );
		if ( ( count < n ) && ( count > 0) ) {
			n = count;
			i = j;
		}
	}

	return n;
}
//-------------------------------------------------
void IMatrix::fill_small_rects( int max_width, bool data ) {
	while( 1 ) {
		int y = get_free_top();
		if ( y >= m_height )
			break;
		IArrayChars::const_iterator i, j = m_data->begin() + (y * m_width);
		i = j;
		int n = get_min_width( i, m_width );
		int x = i - j;
		if ( ( n > 0 ) && ( n < max_width ) ) {
			if ( x + n < m_width )
				j = i + n;
			if ( x > 0 )
				i--;
			int k;
			for(k = 0 ; y < m_height; k++, y++, j += m_width, i += m_width )
				if ( ( ( *i == (IArrayChars::value_type)false ) && ( x > 0 ) ) || ( ( x + n < m_width ) && ( *j == (IArrayChars::value_type)false ) ) )
					break;
			//if ( y <= m_height )
			fill(x, get_free_top(), n, k, data);
		} else
			break;
	}
}
//-----------------------------------------------------------------------------
int IMatrix::find_top_for_width( int min_width ) const {
	int y = get_free_top();
	IArrayChars::const_iterator p = m_data->begin() + y * m_width;
	for( ; y < m_height; y++, p += m_width ) {
		IArrayChars::const_iterator t = p;
		if ( get_max_width( t, m_width ) >= min_width )
			break;
	}
	return y;
}
//-----------------------------------------------------------------------------
int get_min_rect_width( const IArrayRects & rects ) {
	if ( rects.empty() ) return 0;
	unsigned w = (unsigned)-1;
	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		if ( (unsigned)i->w < w )
			w = i->w;
	return w;
}
//-----------------------------------------------------------------------------
int get_max_rect_width( const IArrayRects & rects ) {
	int w = 0;
	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ ) {
		if ( i->w > w )
			w = i->w;
	}
	return w;
}
//-----------------------------------------------------------------------------
int get_min_rect_height( const IArrayRects & rects ) {
	if ( rects.empty() ) return 0;
	unsigned h = (unsigned)-1;
	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		if ( (unsigned)i->h < h )
			h = i->h;
	return h;
}
//-----------------------------------------------------------------------------
int get_max_rect_height( const IArrayRects & rects ) {
	int h = 0;
	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		if ( i->h > h )
			h = i->h;
	return h;
}
//-----------------------------------------------------------------------------
IArrayRects find_rects_with_max_height( const IArrayRects & rects ) {
	int h = get_max_rect_height( rects );
	IArrayRects result;

	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		if ( i->h == h )
			result.push_back( *i );

	return result;
}
//-----------------------------------------------------------------------------
IArrayRects find_rects_with_max_width( const IArrayRects & rects ) {
	int w = get_max_rect_width( rects );
	IArrayRects result;

	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		if ( i->w == w )
			result.push_back( *i );

	return result;
}
//-----------------------------------------------------------------------------
IArrayRects find_rects_with_min_height( const IArrayRects & rects ) {
	int h = get_min_rect_height( rects );
	IArrayRects result;

	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		if ( i->h == h )
			result.push_back( *i );

	return result;
}
//-----------------------------------------------------------------------------
IArrayRects find_rects_with_min_width( const IArrayRects & rects ) {
	int w = get_min_rect_width( rects );
	IArrayRects result;

	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		if ( i->w == w )
			result.push_back( *i );

	return result;
}
//-----------------------------------------------------------------------------
IRect * get_best_rect_for( const IRect & rect, IArrayRects & rects, bool rotate = false) {
	IRect * x = 0;
	for( IArrayRects::iterator i = rects.begin(); i != rects.end(); ++i ) {
		if ( ( rect.h >= i->h ) && ( rect.w >= i->w ) ) {	//if both dimensions are less or equal to rect sizes
			if ( (!x) || ( i->w > x->w ) || ( ( i->w == x->w ) && ( i->h > x->h ) ) )	//if new width is greater than previous or equal but height is greater
				x = &*i;
		}
		if (rotate) {
			if ( ( rect.w >= i->h ) && ( rect.h >= i->w ) ) {	//if both dimensions are less or equal to rect sizes
				if ( (!x) || ( i->h > x->w ) || ( ( i->h == x->w ) && ( i->w > x->h ) ) ) {	//if new width is greater than previous or equal but height is greater
					i->rotate();
					x = &*i;
				}
			}
		}
	}
	return x;
}
//-----------------------------------------------------------------------------
unsigned long get_rects_square( const IArrayRects & rects ) {
	unsigned long s = 0;
	for( IArrayRects::const_iterator i = rects.begin(); i != rects.end(); i++ )
		s += i->w * i->h;
	return s;
}
//-----------------------------------------------------------------------------
void sortRectsByHeight( IArrayRects & rects, bool rotate )
{
	if ( rects.size() < 2 ) return;
	for( IArrayRects::iterator i = rects.begin(); i != --rects.end(); i++ ) {
		for( IArrayRects::iterator j = i; ++j != rects.end(); ) {
			if ( (j->h < j->w) && rotate)
				j->rotate();

			if ( ( i->h <= j->h ) && ( ( i->h < j->h ) || ( i->w < j->w ) ) ) {
				IRect t(*i);
				*i = *j;
				*j = t;
			}
		}
	}
}
//-----------------------------------------------------------------------------
void removeRects(IArrayRects & from, const IArrayRects & what ) {
	for( IArrayRects::const_iterator i = what.begin(); i != what.end(); i++ ) {
		for( IArrayRects::iterator j = from.begin(); j != from.end(); j++ )
			if ( j->id == i->id ) {
				from.erase( j );
				break;
			}
	}
}
//-----------------------------------------------------------------------------
IArrayRects divideArray( IArrayRects & rects )
{
	IArrayRects result;
	sortRectsByHeight( rects );
	IArrayRects::iterator i = rects.begin();
	while( i != rects.end() ) {
		//cout<<rects.size()<<","<<i - rects.begin()<<endl;
		result.push_back( *i );
		rects.erase(i);
		if ( ++i != rects.end() )
			++i;
	}
	return result;
}
//-----------------------------------------------------------------------------
IArrayRects packRectangles( IRect & dest_rect, IArrayRects & source_rects, int max_height, bool rotate ) {
	IMatrix matrix( dest_rect.w, ( dest_rect.h > 0 ) ? dest_rect.h : 1 );
	IArrayRects ready;
	sortRectsByHeight( source_rects, rotate );
	while( ! source_rects.empty() ) {
		//printf("packing: %d\n", ready.size() );
		IRect s( matrix.get_max_rect() );
		IRect * d = get_best_rect_for( s, source_rects, rotate );
		if ( d ) {
			IArrayRects::iterator i;
			for( i = source_rects.begin(); i != source_rects.end(); i++ )
				if ( *i == *d )
					break;
			d->x = s.x;
			d->y = s.y;
			matrix.fill( d->x, d->y, d->w, d->h );
			ready.push_back(*d);
			source_rects.erase(i);
		} else {//if all rects are lager than current best rect then resize matrix
			//int mh = get_max_rect_height( source_rects );
			IRect &s = source_rects.front(); //find_rects_with_max_width( find_rects_with_max_height( source_rects ) ).front();
			int mh = s.h;
			int top = matrix.find_top_for_width( s.w );
			if ( matrix.get_height() - top < mh ) {
				int h = top + mh;
				if ( matrix.get_height() < max_height )
					h = ( h <= max_height ) ? h : max_height;
				else if ( matrix.get_height() >= max_height )
					break;
				matrix.set_height( h );
			}
			else
				throw 0;	// it is impossible //matrix.set_height( matrix.get_height() + 1 );
		}
		matrix.fill_small_rects( get_min_rect_width(source_rects) );
	}
	dest_rect.h = matrix.get_height();
	return ready;
}



//-----------------------------------------------------------------------------

struct bin {
  IRect size;
  std::vector<IRect*> rects;
};

struct rect_ltrb : public IRect {
    rect_ltrb() : IRect(0, 0, 0, 0) { }
    rect_ltrb(int l, int t, int r, int b) : IRect(l ,t, r-l, b-t) { }
};

bool area(IRect* a, IRect* b)      { return a->area() > b->area(); }
bool perimeter(IRect* a, IRect* b) { return a->perimeter() > b->perimeter(); }
bool max_side(IRect* a, IRect* b)  { return std::max(a->w, a->h) > std::max(b->w, b->h); }
bool max_width(IRect* a, IRect* b) { return a->w > b->w; }
bool max_height(IRect* a, IRect* b){ return a->h > b->h; }


// just add another comparing function name to cmpf to perform another packing attempt
// more functions == slower but probably more efficient cases covered and hence less area wasted
bool (*cmpf[])(IRect*, IRect*) = { 
	area, 
	perimeter, 
	max_side, 
	max_width,
	max_height
};

// if you find the algorithm running too slow you may double this factor to increase speed but also decrease efficiency
// 1 == most efficient, slowest
// efficiency may be still satisfying at 64 or even 256 with nice speedup

int discard_step = 128;

/* For every sorting function, algorithm will perform packing attempts beginning with a bin with width and height equal to max_side,
and decreasing its dimensions if it finds out that rectangles did actually fit, increasing otherwise.
Although, it's doing that in sort of binary search manner, so for every comparing function it will perform at most log2(max_side) packing attempts looking for the smallest possible bin size.
discard_step means that if the algorithm will break of the searching loop if the rectangles fit but "it may be possible to fit them in a bin smaller by discard_step"  

may be pretty slow in debug mode anyway (std::vector and stuff like that in debug mode is always slow)

the algorithm was based on http://www.blackpawn.com/texts/lightmaps/default.html
the algorithm reuses the node tree so it doesn't reallocate them between searching attempts

Thank you. */

struct node {
	struct pnode {
	  node* pn;
	  bool fill;

	  pnode() : fill(false), pn(0) {}
	  void set(int l, int t, int r, int b) {
	    if(!pn) pn = new node(rect_ltrb(l, t, r, b));
	    else {
	      (*pn).rc = rect_ltrb(l, t, r, b);
	      (*pn).id = false;
	    }
	    fill = true;
	  }
	};

	pnode c[2];
	rect_ltrb rc;
	bool id;
	node(rect_ltrb rc = rect_ltrb()) : id(false), rc(rc) {}

	void reset(const IRect& r) {
	  id = false;
	  rc = rect_ltrb(0, 0, r.w, r.h);
	  delcheck();
	}

	node* insert(IRect& img) {
		if(c[0].pn && c[0].fill) {
		  node* newn;
		  if(newn = c[0].pn->insert(img)) return newn;
		  return    c[1].pn->insert(img);
		}

		if(id) return 0;
		int f = img.fits(IRect(rc));

		switch(f) {
            case 0: return 0;
            case 1: img.rotated = false; break;
            case 2: img.rotated = true; break;
            case 3: id = &img; img.rotated = false; return this;
            case 4: id = &img; img.rotated = true;  return this;
		}

		int iw = (img.rotated ? img.h : img.w), ih = (img.rotated ? img.w : img.h);

		if(rc.w - iw > rc.h - ih) {
		  c[0].set(rc.l(), rc.t(), rc.l()+iw, rc.b());
		  c[1].set(rc.l()+iw, rc.t(), rc.r(), rc.b());
		} else {
		  c[0].set(rc.l(), rc.t(), rc.r(), rc.t()+ih);
		  c[1].set(rc.l(), rc.t() + ih, rc.r(), rc.b());
		}

		return c[0].pn->insert(img);
	}

	void delcheck() {
	  if(c[0].pn) { c[0].fill = false; c[0].pn->delcheck(); }
	  if(c[1].pn) { c[1].fill = false; c[1].pn->delcheck(); }
	}

	~node() {
	  if(c[0].pn) delete c[0].pn;
	  if(c[1].pn) delete c[1].pn;
	}
};

IRect _rect2D(IRect* const * v, int n, int max_s, std::vector<IRect*>& succ, std::vector<IRect*>& unsucc) {
	node root;

	const int funcs = (sizeof(cmpf)/sizeof(bool (*)(IRect*, IRect*)));

	IRect** order[funcs];

	for(int f = 0; f < funcs; ++f) { 
		order[f] = new IRect*[n];
		memcpy(order[f], v, sizeof(IRect*) * n);
		std::sort(order[f], order[f]+n, cmpf[f]);
	}

	IRect min_bin = IRect(max_s, max_s);
	int min_func = -1, best_func = 0, step, fit, i;
	long best_area = 0, _area = 0;

	bool fail = false;

	for(int f = 0; f < funcs; ++f) {
		v = order[f];
		step = min_bin.w / 2;
		root.reset(min_bin);

		while(true) {
			if(root.rc.w > min_bin.w) {
				if(min_func > -1) break;
				_area = 0;

				root.reset(min_bin);
				for(i = 0; i < n; ++i)
					if(root.insert(*v[i]))
						_area += v[i]->area();

				fail = true;
				break;
			}

			fit = -1;

			for(i = 0; i < n; ++i)
				if(!root.insert(*v[i])) {
					fit = 1;
					break;
				}

				if(fit == -1 && step <= discard_step)
					break;

				root.reset(IRect(root.rc.w + fit*step, root.rc.h + fit*step));

				step /= 2;
				if(!step) 
					step = 1;
		}

		if(!fail && (min_bin.area() >= root.rc.area())) {
			min_bin = IRect(root.rc);
			min_func = f;
		}

		else if(fail && (_area > best_area)) {
			best_area = _area;
			best_func = f;
		}
		fail = false;
	}

	v = order[min_func == -1 ? best_func : min_func];

	int clip_x = 0, clip_y = 0;
	node* ret;

	root.reset(min_bin);

	for(i = 0; i < n; ++i) {
		if(ret = root.insert(*v[i])) {
			v[i]->x = ret->rc.l();
			v[i]->y = ret->rc.t();

			if(v[i]->rotated) {
				v[i]->rotated = false;
				v[i]->rotate();
			}

			clip_x = std::max(clip_x, ret->rc.r());
			clip_y = std::max(clip_y, ret->rc.b());

			succ.push_back(v[i]);
		}
		else {
			unsucc.push_back(v[i]);

			v[i]->rotated = false;
		}
	}

	for(int f = 0; f < funcs; ++f)
		delete [] order[f];

	return IRect(clip_x, clip_y);
}


bool pack(IRect* const * v, int n, int max_s, std::vector<bin>& bins) {
	IRect _rect(max_s, max_s);

	for(int i = 0; i < n; ++i) 
		if(!v[i]->fits(_rect)) return false;

	std::vector<IRect*> vec[2], *p[2] = { vec, vec+1 };
	vec[0].resize(n);
	vec[1].clear();
	memcpy(&vec[0][0], v, sizeof(IRect*)*n);

	bin* b = 0;

	while(true) {
	  bins.push_back(bin());
	  b = &bins[bins.size()-1];

	  b->size = _rect2D(&((*p[0])[0]), p[0]->size(), max_s, b->rects, *p[1]);
	  b->rects.shrink_to_fit();
	  p[0]->clear();

	  if(!p[1]->size()) break;

	  std::swap(p[0], p[1]);
	}

	return true;
}

IArrayRects packRectsBP1( IRect & dest_rect, IArrayRects & source_rects, int max_height, bool rotate ) {
    if (source_rects.empty()) return IArrayRects();

    std::vector<IRect*> ptrs;
    ptrs.reserve(source_rects.size());
    for (IArrayRects::iterator i = source_rects.begin(); i != source_rects.end(); ++i)
        ptrs.push_back(&*i);

    int max_s = std::max(dest_rect.w, max_height > 0 ? max_height : dest_rect.w);

    std::vector<IRect*> succ, unsucc;
    IRect bounds = _rect2D(&ptrs[0], (int)ptrs.size(), max_s, succ, unsucc);

    dest_rect.h = bounds.h; // _rect2D returns IRect(clip_x, clip_y): clip_y is stored in .h

    IArrayRects ready;
    for (size_t i = 0; i < succ.size(); ++i)
        ready.push_back(*succ[i]);

    source_rects.clear();
    for (size_t i = 0; i < unsucc.size(); ++i)
        source_rects.push_back(*unsucc[i]);

    return ready;
}

IArrayRects packRectsBP2( IRect & dest_rect, IArrayRects & source_rects, int max_height, bool rotate ) {
    // Same BSP tree algo with tighter binary search (discard_step = 1)
    int old_step = discard_step;
    discard_step = 1;
    IArrayRects result = packRectsBP1(dest_rect, source_rects, max_height, rotate);
    discard_step = old_step;
    return result;
}



//-----------------------------------------------------------------------------

/** GuillotineBinPack implements different variants of bin packer algorithms that use the GUILLOTINE data structure
    to keep track of the free space of the bin where rectangles may be placed. */
class GuillotineBinPack
{
public:
	/// The initial bin size will be (0,0). Call Init to set the bin size.
	GuillotineBinPack();
	/// Initializes a new bin of the given size.
	GuillotineBinPack(int width, int height);
	/// (Re)initializes the packer to an empty bin of width x height units. Call whenever
	/// you need to restart with a new bin.
	void Init(int width, int height);
	/// Specifies the different choice heuristics that can be used when deciding which of the free subrectangles
	/// to place the to-be-packed rectangle into.
	enum FreeRectChoiceHeuristic {
		RectBestAreaFit, ///< -BAF
		RectBestShortSideFit, ///< -BSSF
		RectBestLongSideFit, ///< -BLSF
		RectWorstAreaFit, ///< -WAF
		RectWorstShortSideFit, ///< -WSSF
		RectWorstLongSideFit ///< -WLSF
	};
	/// Specifies the different choice heuristics that can be used when the packer needs to decide whether to
	/// subdivide the remaining free space in horizontal or vertical direction.
	enum GuillotineSplitHeuristic {
		SplitShorterLeftoverAxis, ///< -SLAS
		SplitLongerLeftoverAxis, ///< -LLAS
		SplitMinimizeArea, ///< -MINAS, Try to make a single big rectangle at the expense of making the other small.
		SplitMaximizeArea, ///< -MAXAS, Try to make both remaining rectangles as even-sized as possible.
		SplitShorterAxis, ///< -SAS
		SplitLongerAxis ///< -LAS
	};
	/// Inserts a single rectangle into the bin. The packer might rotate the rectangle, in which case the returned
	/// struct will have the width and height values swapped.
	/// @param merge If true, performs free Rectangle Merge procedure after packing the new rectangle. This procedure
	///		tries to defragment the list of disjoint free rectangles to improve packing performance, but also takes up 
	///		some extra time.
	/// @param rectChoice The free rectangle choice heuristic rule to use.
	/// @param splitMethod The free rectangle split heuristic rule to use.
	IRect Insert(int width, int height, bool merge, FreeRectChoiceHeuristic rectChoice, GuillotineSplitHeuristic splitMethod);
	/// Inserts a list of rectangles into the bin.
	/// @param rects The list of rectangles to add. This list will be destroyed in the packing process.
	/// @param merge If true, performs Rectangle Merge operations during the packing process.
	/// @param rectChoice The free rectangle choice heuristic rule to use.
	/// @param splitMethod The free rectangle split heuristic rule to use.
	void Insert(std::vector<IRect> &rects, bool merge, FreeRectChoiceHeuristic rectChoice, GuillotineSplitHeuristic splitMethod);
	/// Computes the ratio of used/total surface area. 0.00 means no space is yet used, 1.00 means the whole bin is used.
	float Occupancy() const;
	/// Returns the internal list of disjoint rectangles that track the free area of the bin. You may alter this vector
	/// any way desired, as long as the end result still is a list of disjoint rectangles.
	std::vector<IRect> &GetFreeRectangles() { return freeRectangles; }
	/// Returns the list of packed rectangles. You may alter this vector at will, for example, you can move a Rect from
	/// this list to the Free Rectangles list to free up space on-the-fly, but notice that this causes fragmentation.
	std::vector<IRect> &GetUsedRectangles() { return usedRectangles; }
	/// Performs a Rectangle Merge operation. This procedure looks for adjacent free rectangles and merges them if they
	/// can be represented with a single rectangle. Takes up Theta(|freeRectangles|^2) time.
	void MergeFreeList();

private:
	int binWidth;
	int binHeight;
	/// Stores a list of all the rectangles that we have packed so far. This is used only to compute the Occupancy ratio,
	/// so if you want to have the packer consume less memory, this can be removed.
	std::vector<IRect> usedRectangles;
	/// Stores a list of rectangles that represents the free area of the bin. This rectangles in this list are disjoint.
	std::vector<IRect> freeRectangles;
#ifdef _DEBUG
	/// Used to track that the packer produces proper packings.
	DisjointRectCollection disjointRects;
#endif
	/// Goes through the list of free rectangles and finds the best one to place a rectangle of given size into.
	/// Running time is Theta(|freeRectangles|).
	/// @param nodeIndex [out] The index of the free rectangle in the freeRectangles array into which the new
	///		rect was placed.
	/// @return A Rect structure that represents the placement of the new rect into the best free rectangle.
	IRect FindPositionForNewNode(int width, int height, FreeRectChoiceHeuristic rectChoice, int *nodeIndex);
	static int ScoreByHeuristic(int width, int height, const IRect &freeRect, FreeRectChoiceHeuristic rectChoice);
	// The following functions compute (penalty) score values if a rect of the given size was placed into the 
	// given free rectangle. In these score values, smaller is better.
	static int ScoreBestAreaFit(int width, int height, const IRect &freeRect);
	static int ScoreBestShortSideFit(int width, int height, const IRect &freeRect);
	static int ScoreBestLongSideFit(int width, int height, const IRect &freeRect);
	static int ScoreWorstAreaFit(int width, int height, const IRect &freeRect);
	static int ScoreWorstShortSideFit(int width, int height, const IRect &freeRect);
	static int ScoreWorstLongSideFit(int width, int height, const IRect &freeRect);
	/// Splits the given L-shaped free rectangle into two new free rectangles after placedRect has been placed into it.
	/// Determines the split axis by using the given heuristic.
	void SplitFreeRectByHeuristic(const IRect &freeRect, const IRect &placedRect, GuillotineSplitHeuristic method);
	/// Splits the given L-shaped free rectangle into two new free rectangles along the given fixed split axis.
	void SplitFreeRectAlongAxis(const IRect &freeRect, const IRect &placedRect, bool splitHorizontal);
};

GuillotineBinPack::GuillotineBinPack() : binWidth(0), binHeight(0) {}

GuillotineBinPack::GuillotineBinPack(int width, int height) { Init(width, height); }

void GuillotineBinPack::Init(int width, int height)
{
    binWidth = width;
    binHeight = height;
    usedRectangles.clear();
    freeRectangles.clear();
    freeRectangles.push_back(IRect(0, 0, width, height));
}

IRect GuillotineBinPack::Insert(int width, int height, bool merge,
    FreeRectChoiceHeuristic rectChoice, GuillotineSplitHeuristic splitMethod)
{
    int freeNodeIndex = 0;
    IRect newRect = FindPositionForNewNode(width, height, rectChoice, &freeNodeIndex);
    if (newRect.h == 0)
        return newRect;
    SplitFreeRectByHeuristic(freeRectangles[freeNodeIndex], newRect, splitMethod);
    freeRectangles.erase(freeRectangles.begin() + freeNodeIndex);
    if (merge)
        MergeFreeList();
    usedRectangles.push_back(newRect);
    return newRect;
}

void GuillotineBinPack::Insert(std::vector<IRect> &rects, bool merge,
    FreeRectChoiceHeuristic rectChoice, GuillotineSplitHeuristic splitMethod)
{
    while (!rects.empty()) {
        int bestFreeRect = 0, bestRect = 0;
        bool bestFlipped = false;
        int bestScore = std::numeric_limits<int>::max();

        for (size_t i = 0; i < freeRectangles.size(); ++i) {
            for (size_t j = 0; j < rects.size(); ++j) {
                if (rects[j].w == freeRectangles[i].w && rects[j].h == freeRectangles[i].h) {
                    bestFreeRect = i; bestRect = j; bestFlipped = false;
                    bestScore = std::numeric_limits<int>::min();
                    i = freeRectangles.size(); break;
                } else if (rects[j].h == freeRectangles[i].w && rects[j].w == freeRectangles[i].h) {
                    bestFreeRect = i; bestRect = j; bestFlipped = true;
                    bestScore = std::numeric_limits<int>::min();
                    i = freeRectangles.size(); break;
                } else if (rects[j].w <= freeRectangles[i].w && rects[j].h <= freeRectangles[i].h) {
                    int score = ScoreByHeuristic(rects[j].w, rects[j].h, freeRectangles[i], rectChoice);
                    if (score < bestScore) { bestFreeRect = i; bestRect = j; bestFlipped = false; bestScore = score; }
                } else if (rects[j].h <= freeRectangles[i].w && rects[j].w <= freeRectangles[i].h) {
                    int score = ScoreByHeuristic(rects[j].h, rects[j].w, freeRectangles[i], rectChoice);
                    if (score < bestScore) { bestFreeRect = i; bestRect = j; bestFlipped = true; bestScore = score; }
                }
            }
        }

        if (bestScore == std::numeric_limits<int>::max())
            return;

        IRect newNode = rects[bestRect]; // preserves id, cl, cr, ct, cb
        newNode.x = freeRectangles[bestFreeRect].x;
        newNode.y = freeRectangles[bestFreeRect].y;
        if (bestFlipped) { std::swap(newNode.w, newNode.h); newNode.rotated = !newNode.rotated; }

        SplitFreeRectByHeuristic(freeRectangles[bestFreeRect], newNode, splitMethod);
        freeRectangles.erase(freeRectangles.begin() + bestFreeRect);
        rects.erase(rects.begin() + bestRect);
        if (merge) MergeFreeList();
        usedRectangles.push_back(newNode);
    }
}

float GuillotineBinPack::Occupancy() const
{
    unsigned long used = 0;
    for (size_t i = 0; i < usedRectangles.size(); ++i)
        used += (unsigned long)usedRectangles[i].w * usedRectangles[i].h;
    return (float)used / ((float)binWidth * binHeight);
}

int GuillotineBinPack::ScoreByHeuristic(int width, int height, const IRect &freeRect, FreeRectChoiceHeuristic rectChoice)
{
    switch (rectChoice) {
    case RectBestAreaFit:      return ScoreBestAreaFit(width, height, freeRect);
    case RectBestShortSideFit: return ScoreBestShortSideFit(width, height, freeRect);
    case RectBestLongSideFit:  return ScoreBestLongSideFit(width, height, freeRect);
    case RectWorstAreaFit:     return ScoreWorstAreaFit(width, height, freeRect);
    case RectWorstShortSideFit:return ScoreWorstShortSideFit(width, height, freeRect);
    case RectWorstLongSideFit: return ScoreWorstLongSideFit(width, height, freeRect);
    default:                   return std::numeric_limits<int>::max();
    }
}

int GuillotineBinPack::ScoreBestAreaFit(int w, int h, const IRect &r)       { return r.w*r.h - w*h; }
int GuillotineBinPack::ScoreBestShortSideFit(int w, int h, const IRect &r)  { return std::min(std::abs(r.w-w), std::abs(r.h-h)); }
int GuillotineBinPack::ScoreBestLongSideFit(int w, int h, const IRect &r)   { return std::max(std::abs(r.w-w), std::abs(r.h-h)); }
int GuillotineBinPack::ScoreWorstAreaFit(int w, int h, const IRect &r)      { return -ScoreBestAreaFit(w, h, r); }
int GuillotineBinPack::ScoreWorstShortSideFit(int w, int h, const IRect &r) { return -ScoreBestShortSideFit(w, h, r); }
int GuillotineBinPack::ScoreWorstLongSideFit(int w, int h, const IRect &r)  { return -ScoreBestLongSideFit(w, h, r); }

IRect GuillotineBinPack::FindPositionForNewNode(int width, int height,
    FreeRectChoiceHeuristic rectChoice, int *nodeIndex)
{
    IRect bestNode;
    int bestScore = std::numeric_limits<int>::max();

    for (size_t i = 0; i < freeRectangles.size(); ++i) {
        if (width == freeRectangles[i].w && height == freeRectangles[i].h) {
            bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
            bestNode.w = width; bestNode.h = height;
            *nodeIndex = i; break;
        } else if (height == freeRectangles[i].w && width == freeRectangles[i].h) {
            bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
            bestNode.w = height; bestNode.h = width;
            *nodeIndex = i; break;
        } else if (width <= freeRectangles[i].w && height <= freeRectangles[i].h) {
            int score = ScoreByHeuristic(width, height, freeRectangles[i], rectChoice);
            if (score < bestScore) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = width; bestNode.h = height;
                bestScore = score; *nodeIndex = i;
            }
        } else if (height <= freeRectangles[i].w && width <= freeRectangles[i].h) {
            int score = ScoreByHeuristic(height, width, freeRectangles[i], rectChoice);
            if (score < bestScore) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = height; bestNode.h = width;
                bestScore = score; *nodeIndex = i;
            }
        }
    }
    return bestNode;
}

void GuillotineBinPack::SplitFreeRectByHeuristic(const IRect &freeRect, const IRect &placedRect,
    GuillotineSplitHeuristic method)
{
    const int w = freeRect.w - placedRect.w;
    const int h = freeRect.h - placedRect.h;
    bool splitHorizontal;
    switch (method) {
    case SplitShorterLeftoverAxis: splitHorizontal = (w <= h); break;
    case SplitLongerLeftoverAxis:  splitHorizontal = (w > h);  break;
    case SplitMinimizeArea:        splitHorizontal = (placedRect.w * h > w * placedRect.h); break;
    case SplitMaximizeArea:        splitHorizontal = (placedRect.w * h <= w * placedRect.h); break;
    case SplitShorterAxis:         splitHorizontal = (freeRect.w <= freeRect.h); break;
    case SplitLongerAxis:          splitHorizontal = (freeRect.w > freeRect.h); break;
    default:                       splitHorizontal = true; break;
    }
    SplitFreeRectAlongAxis(freeRect, placedRect, splitHorizontal);
}

void GuillotineBinPack::SplitFreeRectAlongAxis(const IRect &freeRect, const IRect &placedRect,
    bool splitHorizontal)
{
    IRect bottom(freeRect.x, freeRect.y + placedRect.h, 0, freeRect.h - placedRect.h);
    IRect right(freeRect.x + placedRect.w, freeRect.y, freeRect.w - placedRect.w, 0);

    if (splitHorizontal) { bottom.w = freeRect.w;   right.h = placedRect.h; }
    else                 { bottom.w = placedRect.w;  right.h = freeRect.h; }

    if (bottom.w > 0 && bottom.h > 0) freeRectangles.push_back(bottom);
    if (right.w > 0  && right.h > 0)  freeRectangles.push_back(right);
}

void GuillotineBinPack::MergeFreeList()
{
    for (size_t i = 0; i < freeRectangles.size(); ++i) {
        for (size_t j = i + 1; j < freeRectangles.size(); ++j) {
            if (freeRectangles[i].w == freeRectangles[j].w && freeRectangles[i].x == freeRectangles[j].x) {
                if (freeRectangles[i].y == freeRectangles[j].y + freeRectangles[j].h) {
                    freeRectangles[i].y -= freeRectangles[j].h;
                    freeRectangles[i].h += freeRectangles[j].h;
                    freeRectangles.erase(freeRectangles.begin() + j); --j;
                } else if (freeRectangles[i].y + freeRectangles[i].h == freeRectangles[j].y) {
                    freeRectangles[i].h += freeRectangles[j].h;
                    freeRectangles.erase(freeRectangles.begin() + j); --j;
                }
            } else if (freeRectangles[i].h == freeRectangles[j].h && freeRectangles[i].y == freeRectangles[j].y) {
                if (freeRectangles[i].x == freeRectangles[j].x + freeRectangles[j].w) {
                    freeRectangles[i].x -= freeRectangles[j].w;
                    freeRectangles[i].w += freeRectangles[j].w;
                    freeRectangles.erase(freeRectangles.begin() + j); --j;
                } else if (freeRectangles[i].x + freeRectangles[i].w == freeRectangles[j].x) {
                    freeRectangles[i].w += freeRectangles[j].w;
                    freeRectangles.erase(freeRectangles.begin() + j); --j;
                }
            }
        }
    }
}

IArrayRects packRectsGuillotine( IRect & dest_rect, IArrayRects & source_rects, int max_height, bool rotate ) {
    if (source_rects.empty()) return IArrayRects();

    int bh = (max_height > 0) ? max_height : dest_rect.w;
    GuillotineBinPack packer(dest_rect.w, bh);

    // Sort by area descending for better utilization
    std::vector<IRect> sorted(source_rects.begin(), source_rects.end());
    std::sort(sorted.begin(), sorted.end(),
        [](const IRect& a, const IRect& b){ return a.area() > b.area(); });

    IArrayRects ready, unpacked;
    int clip_y = 0;

    for (size_t i = 0; i < sorted.size(); ++i) {
        IRect placed = packer.Insert(sorted[i].w, sorted[i].h, true,
            GuillotineBinPack::RectBestShortSideFit,
            GuillotineBinPack::SplitShorterLeftoverAxis);
        if (placed.h > 0) {
            placed.id  = sorted[i].id;
            placed.cl  = sorted[i].cl; placed.cr = sorted[i].cr;
            placed.ct  = sorted[i].ct; placed.cb = sorted[i].cb;
            placed.rotated = (placed.w != sorted[i].w);
            ready.push_back(placed);
            clip_y = std::max(clip_y, placed.y + placed.h);
        } else {
            unpacked.push_back(sorted[i]);
        }
    }

    dest_rect.h = clip_y;
    source_rects.clear();
    source_rects.insert(source_rects.end(), unpacked.begin(), unpacked.end());
    return ready;
}



//-----------------------------------------------------------------------------

/** MaxRectsBinPack implements the MAXRECTS data structure and different bin packing algorithms that 
    use this structure. */
class MaxRectsBinPack
{
public:
	/// Instantiates a bin of size (0,0). Call Init to create a new bin.
	MaxRectsBinPack();
	/// Instantiates a bin of the given size.
	MaxRectsBinPack(int width, int height);
	/// (Re)initializes the packer to an empty bin of width x height units. Call whenever
	/// you need to restart with a new bin.
	void Init(int width, int height);
	/// Specifies the different heuristic rules that can be used when deciding where to place a new rectangle.
	enum FreeRectChoiceHeuristic {
		RectBestShortSideFit, ///< -BSSF: Positions the rectangle against the short side of a free rectangle into which it fits the best.
		RectBestLongSideFit, ///< -BLSF: Positions the rectangle against the long side of a free rectangle into which it fits the best.
		RectBestAreaFit, ///< -BAF: Positions the rectangle into the smallest free rect into which it fits.
		RectBottomLeftRule, ///< -BL: Does the Tetris placement.
		RectContactPointRule ///< -CP: Choosest the placement where the rectangle touches other rects as much as possible.
	};
	/// Inserts the given list of rectangles in an offline/batch mode, possibly rotated.
	/// @param rects The list of rectangles to insert. This vector will be destroyed in the process.
	/// @param dst [out] This list will contain the packed rectangles. The indices will not correspond to that of rects.
	/// @param method The rectangle placement rule to use when packing.
	void Insert(std::vector<IRect> &rects, std::vector<IRect> &dst, FreeRectChoiceHeuristic method);
	/// Inserts a single rectangle into the bin, possibly rotated.
	IRect Insert(int width, int height, FreeRectChoiceHeuristic method);
	/// Computes the ratio of used surface area to the total bin area.
	float Occupancy() const;

private:
	int binWidth;
	int binHeight;
	std::vector<IRect> usedRectangles;
	std::vector<IRect> freeRectangles;
	/// Computes the placement score for placing the given rectangle with the given method.
	/// @param score1 [out] The primary placement score will be outputted here.
	/// @param score2 [out] The secondary placement score will be outputted here. This isu sed to break ties.
	/// @return This struct identifies where the rectangle would be placed if it were placed.
	IRect ScoreRect(int width, int height, FreeRectChoiceHeuristic method, int &score1, int &score2) const;
	/// Places the given rectangle into the bin.
	void PlaceRect(const IRect &node);
	/// Computes the placement score for the -CP variant.
	int ContactPointScoreNode(int x, int y, int width, int height) const;
	IRect FindPositionForNewNodeBottomLeft(int width, int height, int &bestY, int &bestX) const;
	IRect FindPositionForNewNodeBestShortSideFit(int width, int height, int &bestShortSideFit, int &bestLongSideFit) const;
	IRect FindPositionForNewNodeBestLongSideFit(int width, int height, int &bestShortSideFit, int &bestLongSideFit) const;
	IRect FindPositionForNewNodeBestAreaFit(int width, int height, int &bestAreaFit, int &bestShortSideFit) const;
	IRect FindPositionForNewNodeContactPoint(int width, int height, int &contactScore) const;
	/// @return True if the free node was split.
	bool SplitFreeNode(IRect freeNode, const IRect &usedNode);
	/// Goes through the free rectangle list and removes any redundant entries.
	void PruneFreeList();
};

static bool IsContainedIn(const IRect &a, const IRect &b)
{
    return a.x >= b.x && a.y >= b.y &&
           a.x + a.w <= b.x + b.w &&
           a.y + a.h <= b.y + b.h;
}

MaxRectsBinPack::MaxRectsBinPack() : binWidth(0), binHeight(0) {}

MaxRectsBinPack::MaxRectsBinPack(int width, int height) { Init(width, height); }

void MaxRectsBinPack::Init(int width, int height)
{
    binWidth = width; binHeight = height;
    usedRectangles.clear();
    freeRectangles.clear();
    freeRectangles.push_back(IRect(0, 0, width, height));
}

IRect MaxRectsBinPack::Insert(int width, int height, FreeRectChoiceHeuristic method)
{
    IRect newNode;
    int score1 = 0, score2 = 0;
    switch (method) {
    case RectBestShortSideFit: newNode = FindPositionForNewNodeBestShortSideFit(width, height, score1, score2); break;
    case RectBottomLeftRule:   newNode = FindPositionForNewNodeBottomLeft(width, height, score1, score2); break;
    case RectContactPointRule: newNode = FindPositionForNewNodeContactPoint(width, height, score1); break;
    case RectBestLongSideFit:  newNode = FindPositionForNewNodeBestLongSideFit(width, height, score2, score1); break;
    case RectBestAreaFit:      newNode = FindPositionForNewNodeBestAreaFit(width, height, score1, score2); break;
    }
    if (newNode.h == 0) return newNode;

    size_t n = freeRectangles.size();
    for (size_t i = 0; i < n; ++i)
        if (SplitFreeNode(freeRectangles[i], newNode)) { freeRectangles.erase(freeRectangles.begin()+i); --i; --n; }

    PruneFreeList();
    usedRectangles.push_back(newNode);
    return newNode;
}

void MaxRectsBinPack::Insert(std::vector<IRect> &rects, std::vector<IRect> &dst, FreeRectChoiceHeuristic method)
{
    dst.clear();
    while (!rects.empty()) {
        int bestScore1 = std::numeric_limits<int>::max();
        int bestScore2 = std::numeric_limits<int>::max();
        int bestRectIndex = -1;
        IRect bestNode;

        for (size_t i = 0; i < rects.size(); ++i) {
            int score1, score2;
            IRect newNode = ScoreRect(rects[i].w, rects[i].h, method, score1, score2);
            if (score1 < bestScore1 || (score1 == bestScore1 && score2 < bestScore2)) {
                bestScore1 = score1; bestScore2 = score2;
                bestNode = newNode; bestRectIndex = i;
            }
        }
        if (bestRectIndex == -1) return;

        bestNode.id = rects[bestRectIndex].id;
        bestNode.cl = rects[bestRectIndex].cl; bestNode.cr = rects[bestRectIndex].cr;
        bestNode.ct = rects[bestRectIndex].ct; bestNode.cb = rects[bestRectIndex].cb;
        bestNode.rotated = (bestNode.w != rects[bestRectIndex].w);

        PlaceRect(bestNode);
        dst.push_back(bestNode);
        rects.erase(rects.begin() + bestRectIndex);
    }
}

void MaxRectsBinPack::PlaceRect(const IRect &node)
{
    size_t n = freeRectangles.size();
    for (size_t i = 0; i < n; ++i)
        if (SplitFreeNode(freeRectangles[i], node)) { freeRectangles.erase(freeRectangles.begin()+i); --i; --n; }
    PruneFreeList();
    usedRectangles.push_back(node);
}

IRect MaxRectsBinPack::ScoreRect(int width, int height, FreeRectChoiceHeuristic method,
    int &score1, int &score2) const
{
    IRect newNode;
    score1 = score2 = std::numeric_limits<int>::max();
    switch (method) {
    case RectBestShortSideFit: newNode = FindPositionForNewNodeBestShortSideFit(width, height, score1, score2); break;
    case RectBottomLeftRule:   newNode = FindPositionForNewNodeBottomLeft(width, height, score1, score2); break;
    case RectContactPointRule: newNode = FindPositionForNewNodeContactPoint(width, height, score1); score1 = -score1; break;
    case RectBestLongSideFit:  newNode = FindPositionForNewNodeBestLongSideFit(width, height, score2, score1); break;
    case RectBestAreaFit:      newNode = FindPositionForNewNodeBestAreaFit(width, height, score1, score2); break;
    }
    if (newNode.h == 0) { score1 = score2 = std::numeric_limits<int>::max(); }
    return newNode;
}

float MaxRectsBinPack::Occupancy() const
{
    unsigned long used = 0;
    for (size_t i = 0; i < usedRectangles.size(); ++i)
        used += (unsigned long)usedRectangles[i].w * usedRectangles[i].h;
    return (float)used / ((float)binWidth * binHeight);
}

IRect MaxRectsBinPack::FindPositionForNewNodeBottomLeft(int width, int height,
    int &bestY, int &bestX) const
{
    IRect bestNode;
    bestY = std::numeric_limits<int>::max();
    for (size_t i = 0; i < freeRectangles.size(); ++i) {
        if (freeRectangles[i].w >= width && freeRectangles[i].h >= height) {
            int topSideY = freeRectangles[i].y + height;
            if (topSideY < bestY || (topSideY == bestY && freeRectangles[i].x < bestX)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = width; bestNode.h = height;
                bestY = topSideY; bestX = freeRectangles[i].x;
            }
        }
        if (freeRectangles[i].w >= height && freeRectangles[i].h >= width) {
            int topSideY = freeRectangles[i].y + width;
            if (topSideY < bestY || (topSideY == bestY && freeRectangles[i].x < bestX)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = height; bestNode.h = width;
                bestY = topSideY; bestX = freeRectangles[i].x;
            }
        }
    }
    return bestNode;
}

IRect MaxRectsBinPack::FindPositionForNewNodeBestShortSideFit(int width, int height,
    int &bestShortSideFit, int &bestLongSideFit) const
{
    IRect bestNode;
    bestShortSideFit = std::numeric_limits<int>::max();
    for (size_t i = 0; i < freeRectangles.size(); ++i) {
        if (freeRectangles[i].w >= width && freeRectangles[i].h >= height) {
            int leftoverHoriz = std::abs(freeRectangles[i].w - width);
            int leftoverVert  = std::abs(freeRectangles[i].h - height);
            int shortFit = std::min(leftoverHoriz, leftoverVert);
            int longFit  = std::max(leftoverHoriz, leftoverVert);
            if (shortFit < bestShortSideFit || (shortFit == bestShortSideFit && longFit < bestLongSideFit)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = width; bestNode.h = height;
                bestShortSideFit = shortFit; bestLongSideFit = longFit;
            }
        }
        if (freeRectangles[i].w >= height && freeRectangles[i].h >= width) {
            int leftoverHoriz = std::abs(freeRectangles[i].w - height);
            int leftoverVert  = std::abs(freeRectangles[i].h - width);
            int shortFit = std::min(leftoverHoriz, leftoverVert);
            int longFit  = std::max(leftoverHoriz, leftoverVert);
            if (shortFit < bestShortSideFit || (shortFit == bestShortSideFit && longFit < bestLongSideFit)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = height; bestNode.h = width;
                bestShortSideFit = shortFit; bestLongSideFit = longFit;
            }
        }
    }
    return bestNode;
}

IRect MaxRectsBinPack::FindPositionForNewNodeBestLongSideFit(int width, int height,
    int &bestShortSideFit, int &bestLongSideFit) const
{
    IRect bestNode;
    bestLongSideFit = std::numeric_limits<int>::max();
    for (size_t i = 0; i < freeRectangles.size(); ++i) {
        if (freeRectangles[i].w >= width && freeRectangles[i].h >= height) {
            int leftoverHoriz = std::abs(freeRectangles[i].w - width);
            int leftoverVert  = std::abs(freeRectangles[i].h - height);
            int shortFit = std::min(leftoverHoriz, leftoverVert);
            int longFit  = std::max(leftoverHoriz, leftoverVert);
            if (longFit < bestLongSideFit || (longFit == bestLongSideFit && shortFit < bestShortSideFit)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = width; bestNode.h = height;
                bestShortSideFit = shortFit; bestLongSideFit = longFit;
            }
        }
        if (freeRectangles[i].w >= height && freeRectangles[i].h >= width) {
            int leftoverHoriz = std::abs(freeRectangles[i].w - height);
            int leftoverVert  = std::abs(freeRectangles[i].h - width);
            int shortFit = std::min(leftoverHoriz, leftoverVert);
            int longFit  = std::max(leftoverHoriz, leftoverVert);
            if (longFit < bestLongSideFit || (longFit == bestLongSideFit && shortFit < bestShortSideFit)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = height; bestNode.h = width;
                bestShortSideFit = shortFit; bestLongSideFit = longFit;
            }
        }
    }
    return bestNode;
}

IRect MaxRectsBinPack::FindPositionForNewNodeBestAreaFit(int width, int height,
    int &bestAreaFit, int &bestShortSideFit) const
{
    IRect bestNode;
    bestAreaFit = std::numeric_limits<int>::max();
    for (size_t i = 0; i < freeRectangles.size(); ++i) {
        int areaFit = freeRectangles[i].w * freeRectangles[i].h - width * height;
        if (freeRectangles[i].w >= width && freeRectangles[i].h >= height) {
            int shortFit = std::min(std::abs(freeRectangles[i].w-width), std::abs(freeRectangles[i].h-height));
            if (areaFit < bestAreaFit || (areaFit == bestAreaFit && shortFit < bestShortSideFit)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = width; bestNode.h = height;
                bestShortSideFit = shortFit; bestAreaFit = areaFit;
            }
        }
        if (freeRectangles[i].w >= height && freeRectangles[i].h >= width) {
            int shortFit = std::min(std::abs(freeRectangles[i].w-height), std::abs(freeRectangles[i].h-width));
            if (areaFit < bestAreaFit || (areaFit == bestAreaFit && shortFit < bestShortSideFit)) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = height; bestNode.h = width;
                bestShortSideFit = shortFit; bestAreaFit = areaFit;
            }
        }
    }
    return bestNode;
}

static int CommonIntervalLength(int i1start, int i1end, int i2start, int i2end)
{
    if (i1end < i2start || i2end < i1start) return 0;
    return std::min(i1end, i2end) - std::max(i1start, i2start);
}

int MaxRectsBinPack::ContactPointScoreNode(int x, int y, int width, int height) const
{
    int score = 0;
    if (x == 0 || x + width == binWidth)  score += height;
    if (y == 0 || y + height == binHeight) score += width;
    for (size_t i = 0; i < usedRectangles.size(); ++i) {
        if (usedRectangles[i].x == x + width || usedRectangles[i].x + usedRectangles[i].w == x)
            score += CommonIntervalLength(usedRectangles[i].y, usedRectangles[i].y + usedRectangles[i].h, y, y + height);
        if (usedRectangles[i].y == y + height || usedRectangles[i].y + usedRectangles[i].h == y)
            score += CommonIntervalLength(usedRectangles[i].x, usedRectangles[i].x + usedRectangles[i].w, x, x + width);
    }
    return score;
}

IRect MaxRectsBinPack::FindPositionForNewNodeContactPoint(int width, int height,
    int &bestContactScore) const
{
    IRect bestNode;
    bestContactScore = -1;
    for (size_t i = 0; i < freeRectangles.size(); ++i) {
        if (freeRectangles[i].w >= width && freeRectangles[i].h >= height) {
            int score = ContactPointScoreNode(freeRectangles[i].x, freeRectangles[i].y, width, height);
            if (score > bestContactScore) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = width; bestNode.h = height;
                bestContactScore = score;
            }
        }
        if (freeRectangles[i].w >= height && freeRectangles[i].h >= width) {
            int score = ContactPointScoreNode(freeRectangles[i].x, freeRectangles[i].y, height, width);
            if (score > bestContactScore) {
                bestNode.x = freeRectangles[i].x; bestNode.y = freeRectangles[i].y;
                bestNode.w = height; bestNode.h = width;
                bestContactScore = score;
            }
        }
    }
    return bestNode;
}

bool MaxRectsBinPack::SplitFreeNode(IRect freeNode, const IRect &usedNode)
{
    if (usedNode.x >= freeNode.x + freeNode.w || usedNode.x + usedNode.w <= freeNode.x ||
        usedNode.y >= freeNode.y + freeNode.h || usedNode.y + usedNode.h <= freeNode.y)
        return false;

    if (usedNode.x < freeNode.x + freeNode.w && usedNode.x + usedNode.w > freeNode.x) {
        if (usedNode.y > freeNode.y && usedNode.y < freeNode.y + freeNode.h) {
            IRect n = freeNode; n.h = usedNode.y - n.y; freeRectangles.push_back(n);
        }
        if (usedNode.y + usedNode.h < freeNode.y + freeNode.h) {
            IRect n = freeNode; n.y = usedNode.y + usedNode.h;
            n.h = freeNode.y + freeNode.h - n.y; freeRectangles.push_back(n);
        }
    }
    if (usedNode.y < freeNode.y + freeNode.h && usedNode.y + usedNode.h > freeNode.y) {
        if (usedNode.x > freeNode.x && usedNode.x < freeNode.x + freeNode.w) {
            IRect n = freeNode; n.w = usedNode.x - n.x; freeRectangles.push_back(n);
        }
        if (usedNode.x + usedNode.w < freeNode.x + freeNode.w) {
            IRect n = freeNode; n.x = usedNode.x + usedNode.w;
            n.w = freeNode.x + freeNode.w - n.x; freeRectangles.push_back(n);
        }
    }
    return true;
}

void MaxRectsBinPack::PruneFreeList()
{
    for (size_t i = 0; i < freeRectangles.size(); ++i)
        for (size_t j = i + 1; j < freeRectangles.size(); ++j) {
            if (IsContainedIn(freeRectangles[i], freeRectangles[j])) {
                freeRectangles.erase(freeRectangles.begin() + i); --i; break;
            }
            if (IsContainedIn(freeRectangles[j], freeRectangles[i])) {
                freeRectangles.erase(freeRectangles.begin() + j); --j;
            }
        }
}

IArrayRects packMaxRectsBin( IRect & dest_rect, IArrayRects & source_rects, int max_height, bool rotate ) {
    if (source_rects.empty()) return IArrayRects();

    int bh = (max_height > 0) ? max_height : dest_rect.w;
    MaxRectsBinPack packer(dest_rect.w, bh);

    std::vector<IRect> rects(source_rects.begin(), source_rects.end());
    std::vector<IRect> dst;
    packer.Insert(rects, dst, MaxRectsBinPack::RectBestShortSideFit);

    IArrayRects ready;
    int clip_y = 0;
    for (size_t i = 0; i < dst.size(); ++i) {
        ready.push_back(dst[i]);
        clip_y = std::max(clip_y, dst[i].y + dst[i].h);
    }

    dest_rect.h = clip_y;
    source_rects.clear();
    source_rects.insert(source_rects.end(), rects.begin(), rects.end());
    return ready;
}

// ============================================================================
// Inline doctests for IRect and rectpack utility functions.
// ============================================================================
#ifndef DOCTEST_CONFIG_DISABLE
#include "doctest/doctest.h"

TEST_CASE("IRect: default constructor zeroes all fields") {
	IRect r;
	CHECK_EQ(r.x, 0); CHECK_EQ(r.y, 0);
	CHECK_EQ(r.w, 0); CHECK_EQ(r.h, 0);
	CHECK_EQ(r.cl, 0); CHECK_EQ(r.cr, 0);
	CHECK_EQ(r.ct, 0); CHECK_EQ(r.cb, 0);
	CHECK_EQ(r.rotated, false);
}

TEST_CASE("IRect: area and perimeter") {
	IRect r(0, 0, 10, 4);
	CHECK_EQ(r.area(),      40);
	CHECK_EQ(r.perimeter(), 28);
}

TEST_CASE("IRect: area is zero when either dimension is zero") {
	CHECK_EQ(IRect(0, 0, 0, 5).area(), 0);
	CHECK_EQ(IRect(0, 0, 7, 0).area(), 0);
}

TEST_CASE("IRect: rotate swaps w/h and toggles rotated") {
	IRect r(0, 0, 10, 4);
	CHECK_EQ(r.rotated, false);
	r.rotate();
	CHECK_EQ(r.w, 4); CHECK_EQ(r.h, 10); CHECK_EQ(r.rotated, true);
	r.rotate();
	CHECK_EQ(r.w, 10); CHECK_EQ(r.h, 4); CHECK_EQ(r.rotated, false);
}

TEST_CASE("IRect: rotate preserves area") {
	IRect r(0, 0, 13, 7);
	long before = r.area();
	r.rotate();
	CHECK_EQ(r.area(), before);
}

TEST_CASE("IRect: l/r/t/b accessors") {
	IRect r(3, 5, 10, 4);
	CHECK_EQ(r.l(), 3); CHECK_EQ(r.r(), 13);
	CHECK_EQ(r.t(), 5); CHECK_EQ(r.b(), 9);
}

TEST_CASE("IRect::fits: exact match returns 3, rotated exact returns 4") {
	IRect a(0, 0, 5, 8);
	IRect same(0, 0, 5, 8);
	IRect rotated_exact(0, 0, 8, 5);
	CHECK_EQ(a.fits(same),          3);
	CHECK_EQ(a.fits(rotated_exact), 4);
}

TEST_CASE("IRect::fits: smaller fits in larger without rotation") {
	IRect small(0, 0, 3, 3);
	IRect large(0, 0, 5, 5);
	CHECK_EQ(small.fits(large), 1);
}

TEST_CASE("IRect::fits: fits only with rotation") {
	IRect img(0, 0, 8, 3);
	IRect slot(0, 0, 4, 9);
	// 8>4 so no fit without rotation; 3<=4 and 8<=9 so fits with rotation
	CHECK_EQ(img.fits(slot), 2);
}

TEST_CASE("IRect::fits: does not fit at all returns 0") {
	IRect big(0, 0, 10, 10);
	IRect small(0, 0, 5, 5);
	CHECK_EQ(big.fits(small), 0);
}

TEST_CASE("IRect: equality and inequality") {
	IRect a(1, 2, 3, 4);
	IRect b(1, 2, 3, 4);
	IRect c(1, 2, 3, 5);
	CHECK(a == b);
	CHECK(a != c);
}

TEST_CASE("get_rects_square: sum of areas") {
	IArrayRects rects;
	rects.push_back(IRect(0, 0, 4, 4));   // 16
	rects.push_back(IRect(0, 0, 8, 2));   // 16
	rects.push_back(IRect(0, 0, 3, 3));   // 9
	CHECK_EQ(get_rects_square(rects), 41ul);
}

TEST_CASE("get_rects_square: empty list is zero") {
	IArrayRects empty;
	CHECK_EQ(get_rects_square(empty), 0ul);
}

TEST_CASE("get_max_rect_width and get_min_rect_width") {
	IArrayRects rects;
	rects.push_back(IRect(0, 0, 4, 10));
	rects.push_back(IRect(0, 0, 7, 5));
	rects.push_back(IRect(0, 0, 2, 8));
	CHECK_EQ(get_max_rect_width(rects), 7);
	CHECK_EQ(get_min_rect_width(rects), 2);
}

TEST_CASE("get_max_rect_height and get_min_rect_height") {
	IArrayRects rects;
	rects.push_back(IRect(0, 0, 4, 10));
	rects.push_back(IRect(0, 0, 7, 5));
	rects.push_back(IRect(0, 0, 2, 8));
	CHECK_EQ(get_max_rect_height(rects), 10);
	CHECK_EQ(get_min_rect_height(rects), 5);
}

TEST_CASE("sortRectsByHeight: orders tallest first") {
	IArrayRects rects;
	rects.push_back(IRect(0, 0, 5, 3));
	rects.push_back(IRect(0, 0, 5, 9));
	rects.push_back(IRect(0, 0, 5, 6));
	sortRectsByHeight(rects);
	IArrayRects::const_iterator it = rects.begin();
	int prev = it->h;
	for (++it; it != rects.end(); ++it) {
		CHECK_LE(it->h, prev);
		prev = it->h;
	}
}

TEST_CASE("IRect: area does not overflow for large dimensions") {
	IRect r(0, 0, 65536, 65536);
	CHECK_GT(r.area(), 0L);
	CHECK_EQ(r.area(), (long)65536 * 65536);
}

TEST_CASE("packRectsBP1: returns correct non-zero height") {
	IArrayRects src;
	src.push_back(IRect(0, 0, 64, 48));
	src.push_back(IRect(0, 0, 32, 32));
	src.push_back(IRect(0, 0, 16, 16));
	IRect dest(0, 0, 256, 1);
	IArrayRects result = packRectsBP1(dest, src, 256, false);
	CHECK_EQ((int)result.size(), 3);
	CHECK_GT(dest.h, 0);  // must not be zero (was always 0 before fix)
	CHECK_LE(dest.h, 256);
	// remaining should be empty (all packed)
	CHECK_EQ((int)src.size(), 0);
}

TEST_CASE("packRectsBP1: large mix of sprites packs without crash") {
	IArrayRects src;
	// Simulate a mix like the real test data: one large + many medium/small
	src.push_back(IRect(0, 0, 512, 256));  // large (like bmfont.png)
	for (int i = 0; i < 20; ++i)
		src.push_back(IRect(0, 0, 120, 120));
	for (int i = 0; i < 10; ++i)
		src.push_back(IRect(0, 0, 96, 96));
	IRect dest(0, 0, 2048, 1);
	IArrayRects result = packRectsBP1(dest, src, 65536, false);
	// All should be packed (no leftovers)
	CHECK_EQ((int)src.size(), 0);
	CHECK_GT((int)result.size(), 0);
	CHECK_GT(dest.h, 0);
	// Every packed rect must be within atlas bounds
	for (IArrayRects::const_iterator i = result.begin(); i != result.end(); ++i) {
		CHECK_GE(i->x, 0);
		CHECK_GE(i->y, 0);
		CHECK_LE(i->x + i->w, dest.w);
		CHECK_LE(i->y + i->h, dest.h);
	}
}

TEST_CASE("packRectangles: basic packing fits all rects") {
	IArrayRects src;
	src.push_back(IRect(0, 0, 32, 32));
	src.push_back(IRect(0, 0, 16, 16));
	src.push_back(IRect(0, 0, 64, 48));
	IRect dest(0, 0, 256, 1);
	IArrayRects result = packRectangles(dest, src, 256, false);
	// All three rects should be packed
	CHECK_EQ((int)result.size(), 3);
	// Each packed rect must have a valid position
	for (IArrayRects::const_iterator i = result.begin(); i != result.end(); ++i) {
		CHECK_GE(i->x, 0);
		CHECK_GE(i->y, 0);
		CHECK_GT(i->w, 0);
		CHECK_GT(i->h, 0);
	}
}

// Helper: verify no two rects overlap in a packed result
static bool no_overlap(const IArrayRects &rects) {
	for (IArrayRects::const_iterator a = rects.begin(); a != rects.end(); ++a) {
		IArrayRects::const_iterator b = a; ++b;
		for (; b != rects.end(); ++b) {
			if (a->x + a->w > b->x && b->x + b->w > a->x &&
			    a->y + a->h > b->y && b->y + b->h > a->y)
				return false;
		}
	}
	return true;
}

TEST_CASE("packRectsBP1: packed rects do not overlap") {
	IArrayRects src;
	src.push_back(IRect(0, 0, 100, 80));
	src.push_back(IRect(0, 0, 60, 60));
	src.push_back(IRect(0, 0, 40, 40));
	src.push_back(IRect(0, 0, 20, 20));
	IRect dest(0, 0, 256, 1);
	IArrayRects result = packRectsBP1(dest, src, 256, false);
	CHECK_EQ((int)result.size(), 4);
	CHECK(no_overlap(result));
}

TEST_CASE("packRectsGuillotine: packed rects do not overlap") {
	IArrayRects src;
	src.push_back(IRect(0, 0, 100, 80));
	src.push_back(IRect(0, 0, 60, 60));
	src.push_back(IRect(0, 0, 40, 40));
	IRect dest(0, 0, 256, 1);
	IArrayRects result = packRectsGuillotine(dest, src, 256, false);
	CHECK_EQ((int)result.size(), 3);
	CHECK(no_overlap(result));
}

TEST_CASE("packMaxRectsBin: packed rects do not overlap") {
	IArrayRects src;
	src.push_back(IRect(0, 0, 100, 80));
	src.push_back(IRect(0, 0, 60, 60));
	src.push_back(IRect(0, 0, 40, 40));
	IRect dest(0, 0, 256, 1);
	IArrayRects result = packMaxRectsBin(dest, src, 256, false);
	CHECK_EQ((int)result.size(), 3);
	CHECK(no_overlap(result));
}

TEST_CASE("all algos: empty input returns empty output") {
	IArrayRects empty;
	IRect dest(0, 0, 512, 512);
	CHECK(packRectangles(dest, empty, 512, false).empty());
	CHECK(packRectsBP1(dest, empty, 512, false).empty());
	CHECK(packRectsGuillotine(dest, empty, 512, false).empty());
	CHECK(packMaxRectsBin(dest, empty, 512, false).empty());
}

TEST_CASE("all algos: single rect packs to origin with correct size") {
	for (int a = 0; a < 4; ++a) {
		IArrayRects src;
		src.push_back(IRect(0, 0, 48, 32));
		IRect dest(0, 0, 256, 1);
		IArrayRects result;
		if      (a == 0) result = packRectangles(dest, src, 256, false);
		else if (a == 1) result = packRectsBP1(dest, src, 256, false);
		else if (a == 2) result = packRectsGuillotine(dest, src, 256, false);
		else             result = packMaxRectsBin(dest, src, 256, false);
		REQUIRE_EQ((int)result.size(), 1);
		CHECK_EQ(result.front().w, 48);
		CHECK_EQ(result.front().h, 32);
		CHECK_GE(result.front().x, 0);
		CHECK_GE(result.front().y, 0);
		CHECK_GT(dest.h, 0);
	}
}

TEST_CASE("packRectsBP1: height-constrained bin rejects oversized rect") {
	// A rect taller than max_height cannot fit; it should end up in leftovers.
	IArrayRects src;
	src.push_back(IRect(0, 0, 32, 600));  // 600 > max_height=512
	src.push_back(IRect(0, 0, 32, 32));
	IRect dest(0, 0, 512, 1);
	IArrayRects result = packRectsBP1(dest, src, 512, false);
	// The oversized rect should be left unpacked, only the small one fits
	CHECK_EQ((int)result.size(), 1);
	CHECK_EQ(result.front().w, 32);
	CHECK_EQ(result.front().h, 32);
}

// ---- Edge-case / robustness tests ------------------------------------------------

TEST_CASE("get_min_rect_width/height: empty list returns 0") {
	IArrayRects empty;
	CHECK_EQ(get_min_rect_width(empty), 0);
	CHECK_EQ(get_min_rect_height(empty), 0);
}

TEST_CASE("sortRectsByHeight: empty list does not crash") {
	IArrayRects empty;
	sortRectsByHeight(empty, false);
	CHECK(empty.empty());
}

TEST_CASE("sortRectsByHeight: single element does not crash") {
	IArrayRects one;
	one.push_back(IRect(0, 0, 64, 32));
	sortRectsByHeight(one, false);
	REQUIRE_EQ((int)one.size(), 1);
	CHECK_EQ(one.front().w, 64);
	CHECK_EQ(one.front().h, 32);
}

TEST_CASE("packRectangles: last-rect erase empties source without UINT_MAX fill_small_rects crash") {
	// Exercises the path where source_rects becomes empty on the last loop iteration,
	// and get_min_rect_width(empty) must return 0 (not UINT_MAX as int).
	IArrayRects src;
	src.push_back(IRect(0, 0, 32, 32));
	IRect dest(0, 0, 256, 1);
	IArrayRects result = packRectangles(dest, src, 256, false);
	REQUIRE_EQ((int)result.size(), 1);
	CHECK_EQ(result.front().w, 32);
	CHECK_EQ(result.front().h, 32);
}

// ---- Fuzz / property-based tests ------------------------------------------------

// Minimal seeded PRNG (xorshift32) — no stdlib dependency.
static unsigned xorshift32(unsigned &state) {
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}

static bool rects_within_bounds(const IArrayRects &result, int W, int H) {
	for (const IRect &r : result) {
		if (r.x < 0 || r.y < 0) return false;
		if (r.x + r.w > W)      return false;
		if (r.y + r.h > H)      return false;
	}
	return true;
}

TEST_CASE("fuzz: all algos pack random rects with no overlap and within bounds") {
	const int ATLAS = 512;
	const int TRIALS = 8;
	unsigned seed = 0xDEADBEEFu;

	for (int trial = 0; trial < TRIALS; ++trial) {
		// Build 5–20 rects with random sizes 4–128
		int n = 5 + (int)(xorshift32(seed) % 16);
		IArrayRects src;
		for (int k = 0; k < n; ++k) {
			int w = 4 + (int)(xorshift32(seed) % 124);
			int h = 4 + (int)(xorshift32(seed) % 124);
			src.push_back(IRect(0, 0, w, h));
		}

		// algo 0: matrix (packRectangles)
		{
			IArrayRects s = src;
			IRect dest(0, 0, ATLAS, 1);
			IArrayRects r = packRectangles(dest, s, ATLAS, false);
			CHECK(no_overlap(r));
			CHECK(rects_within_bounds(r, ATLAS, dest.h));
		}
		// algo 1: BP
		{
			IArrayRects s = src;
			IRect dest(0, 0, ATLAS, 1);
			IArrayRects r = packRectsBP1(dest, s, ATLAS, false);
			CHECK(no_overlap(r));
			CHECK(rects_within_bounds(r, ATLAS, dest.h));
		}
		// algo 2: Guillotine
		{
			IArrayRects s = src;
			IRect dest(0, 0, ATLAS, 1);
			IArrayRects r = packRectsGuillotine(dest, s, ATLAS, false);
			CHECK(no_overlap(r));
			CHECK(rects_within_bounds(r, ATLAS, dest.h));
		}
		// algo 3: MaxRects
		{
			IArrayRects s = src;
			IRect dest(0, 0, ATLAS, 1);
			IArrayRects r = packMaxRectsBin(dest, s, ATLAS, false);
			CHECK(no_overlap(r));
			CHECK(rects_within_bounds(r, ATLAS, dest.h));
		}
	}
}

TEST_CASE("fuzz: stress with many small rects (BP recursion depth)") {
	// 200 tiny rects — stress-tests BSP tree depth
	IArrayRects src;
	unsigned seed = 0xCAFEBABEu;
	for (int i = 0; i < 200; ++i) {
		int w = 4 + (int)(xorshift32(seed) % 28);
		int h = 4 + (int)(xorshift32(seed) % 28);
		src.push_back(IRect(0, 0, w, h));
	}
	IRect dest(0, 0, 2048, 1);
	IArrayRects result = packRectsBP1(dest, src, 2048, false);
	CHECK(no_overlap(result));
	CHECK(rects_within_bounds(result, 2048, dest.h));
	CHECK_GT((int)result.size(), 0);
}

TEST_CASE("fuzz: single oversized rect wider than atlas is skipped gracefully") {
	// A rect wider than ATLAS should not crash any algorithm
	const int ATLAS = 256;
	IArrayRects src;
	src.push_back(IRect(0, 0, ATLAS + 1, 32));  // too wide
	src.push_back(IRect(0, 0, 32, 32));          // fits

	// matrix
	{ IArrayRects s = src; IRect d(0,0,ATLAS,1); packRectangles(d, s, ATLAS, false); }
	// BP
	{ IArrayRects s = src; IRect d(0,0,ATLAS,1); packRectsBP1(d, s, ATLAS, false); }
	// Guillotine
	{ IArrayRects s = src; IRect d(0,0,ATLAS,1); packRectsGuillotine(d, s, ATLAS, false); }
	// MaxRects
	{ IArrayRects s = src; IRect d(0,0,ATLAS,1); packMaxRectsBin(d, s, ATLAS, false); }
}
#endif // DOCTEST_CONFIG_DISABLE
