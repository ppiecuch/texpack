/**************************************************************************
 *                                                                        *
 * Copyright (c) 1996 Michael Richmond and Richard Treffers               *
 *                                                                        *
 *                    This software may be copied and distributed for     *
 *                    educational, research and not for profit services   *
 *                    provided that this copyright and statement are      *
 *                    included in all such copies.                        *
 *                                                                        *
 **************************************************************************/

/*	***	2D IMAGE INTERPOLATION ROUTINES		***

	This file contains a set of functions to be used for
	interpolating between image pixels, to find the value
	of the image at fractional pixel locations.

	Functions:	BINSET		Set up the interpolation protocol
					for the other functions
			SINCBIN		Sets up 2 1D sinc arrays for repeated
					row and column interpolation
			BINCOL		Just interpolate along image columns
			BINROW		Just interpolate along rows
			bilinear	Use 2D bilinear interpolation
			XBIN		Use high accuracy 2D sinc interpolation
			OUTBIN		Use lower (but faster) sinc function

	Author:	Tod R. Lauer	5/5/83	Lick Observatory
		based on routines developed by Steve Kent at MIT

	7/7/94 - fill changed to int.
	3/3/96 - fill changed to int16
		   - finished translating sinc-interpolation and lagrangian
			   interpolation routines from FORTRAN to C
		   - removed "outbin" program
		   - cause "rowbin", "colbin", "sinc" to call "initsinc"
*/

#include "interp.h"
#include <cmath>
#include <cstdio>

int16 bilinear(double x, double y, int16 **data, int nrow, int ncol, int16 fill) {
	double rval;
	int ix = (int)x;
	int iy = (int)y;

	if ((ix < 0) || (ix >= ncol) || (iy < 0) || (iy >= nrow)) {
		return fill;
	}
	if (ix == (ncol - 1)) ix--;
	if (iy == (nrow - 1)) iy--;

	rval = data[iy][ix]     * (iy + 1.0 - y) * (ix + 1.0 - x)
	     + data[iy+1][ix]   * (y - iy)        * (ix + 1.0 - x)
	     + data[iy+1][ix+1] * (y - iy)        * (x - ix)
	     + data[iy][ix+1]   * (iy + 1.0 - y)  * (x - ix);

	return (int16)(rval + 0.5);
}

#define N2   51
#define N    (N2 / 2)
#define N02  25
#define N0   (N02 / 2)
#define BETA 0.25
#ifndef PI
#define PI   3.141593
#endif

static double ar[N2], ac[N2];
static int initsinc_flag = 0;

void initsinc(double dx, double dy) {
	int ix = (int)dx;
	int iy = (int)dy;
	dx -= ix;
	dy -= iy;

	if (dx > 0.5) { dx -= 1.0; ix += 1; }
	if (dy > 0.5) { dy -= 1.0; iy += 1; }  // was: dx -= 1.0 (bug fix)

	double sindx = (N % 2 == 1) ? -1.0 : 1.0;
	double sindy = sindx;
	if (dx < 0.0) sindx = -sindx;
	if (dy < 0.0) sindy = -sindy;

	const double Nd = N2 * 0.5;  // N = N2/2 as double, avoids integer-division-in-float warning
	int dxn = (int)(-Nd - dx);
	int dyn = (int)(-Nd - dy);
	const double beta_1 = BETA;

	for (int i = 0; i < N2; i++) {
		double ax = i + dxn;
		double ay = i + dyn;

		double px = (ax == 0.0) ? 1.0
		          : (dx == 0.0) ? 0.0
		          : (sindx / ax) * std::exp(-(ax * beta_1) * (ax * beta_1));

		double py = (ay == 0.0) ? 1.0
		          : (dy == 0.0) ? 0.0
		          : (sindy / ay) * std::exp(-(ay * beta_1) * (ay * beta_1));

		ar[i] = py;
		ac[i] = px;
		sindx = -sindx;
		sindy = -sindy;
	}

	double sumr = 0.0, sumc = 0.0;
	for (int i = 0; i < N2; i++) { sumr += ar[i]; sumc += ac[i]; }
	sumr /= N2; sumc /= N2;
	for (int i = 0; i < N2; i++) { ar[i] /= sumr; ac[i] /= sumc; }

	initsinc_flag = 1;
}

int16 bincol(double x, double y, int16 **data, int nrow, int ncol, int16 fill) {
	int ix = (int)x;
	int iy = (int)y;
	double dx = x - ix;
	double dy = y - iy;

	if (initsinc_flag == 0) initsinc(dx, dy);

	if (iy < 0)     iy = 0;
	if (iy >= nrow) iy = nrow - 1;
	if (dx > 0.5)   ix++;

	int ixn = ix - N - 1;
	double retval = 0.0;
	for (int i = 0; i < N2; i++) {
		int nx = ixn + 1;
		if (nx < 0)     nx = 0;
		if (nx >= ncol) nx = ncol - 1;
		retval += ac[i] * data[nx][iy];
	}

	retval += 0.5;
	if (retval < MIN_DATA_VAL) return MIN_DATA_VAL;
	if (retval > MAX_DATA_VAL) return MAX_DATA_VAL;
	return (int16)retval;
}

int16 binrow(double x, double y, int16 **data, int nrow, int ncol, int16 fill) {
	int ix = (int)x;
	int iy = (int)y;
	double dx = x - ix;
	double dy = y - iy;

	if (initsinc_flag == 0) initsinc(dx, dy);

	if (ix < 0)     ix = 0;
	if (ix >= ncol) ix = ncol - 1;
	if (dy > 0.5)   iy++;

	int iyn = iy - N - 1;
	double retval = 0.0;
	for (int i = 0; i < N2; i++) {
		int ny = iyn + i;
		if (ny < 0)     ny = 0;
		if (ny >= nrow) ny = nrow - 1;
		retval += ar[i] * data[ix][ny];
	}

	retval += 0.5;
	if (retval < MIN_DATA_VAL) return MIN_DATA_VAL;
	if (retval > MAX_DATA_VAL) return MAX_DATA_VAL;
	return (int16)retval;
}

int16 sinc(double x, double y, int16 **data, int nrow, int ncol, int16 fill) {
	int ix = (int)x;
	int iy = (int)y;

	if (initsinc_flag == 0) {
		initsinc(x - ix, y - iy);
	}

	double retval = 0.0;
	int calcflag = 0;
	int ixn = ix - N - 1;
	int iyn = iy - N - 1;

	for (int i = 0; i < N2; i++) {
		double sum = 0.0;
		for (int j = 0; j < N2; j++) {
			int nx = ixn + j; if (nx < 0) nx = 0; if (nx >= ncol) nx = ncol - 1;
			int ny = iyn + i; if (ny < 0) ny = 0; if (ny >= nrow) ny = nrow - 1;
			sum += ac[j] * data[nx][ny];
			calcflag = 1;
		}
		retval += ar[i] * sum;
	}

	if (!calcflag) retval = (double)fill;

	retval += 0.5;
	if (retval < MIN_DATA_VAL) return MIN_DATA_VAL;
	if (retval > MAX_DATA_VAL) return MAX_DATA_VAL;
	return (int16)retval;
}

int16 lagrange(double x, double y, int16 **data, int nrow, int ncol, int16 fill) {
	int ix = (int)x;
	int iy = (int)y;

	if ((ix < 0) || (ix >= ncol)) return fill;
	if ((iy < 0) || (iy >= nrow)) return fill;  // was: ncol (bug fix)

	if (ix == 0)           ix = 1;
	if (ix >= ncol - 2)    ix = ncol - 3;
	if (iy == 0)           iy = 1;
	if (iy >= nrow - 2)    iy = nrow - 3;

	double px = x - ix;
	double py = y - iy;

	double cx0 = -px * (px - 1.0) * (px - 2.0) * 0.16666667;
	double cx1 =  (px * px - 1.0) * (px - 2.0) * 0.500000;
	double cx2 = -px * (px + 1.0) * (px - 2.0) * 0.500000;
	double cx3 =  px * (px * px - 1.0) * 0.1666667;
	double cy0 = -py * (py - 1.0) * (py - 2.0) * 0.16666667;
	double cy1 =  (py * py - 1.0) * (py - 2.0) * 0.500000;
	double cy2 = -py * (py + 1.0) * (py - 2.0) * 0.500000;
	double cy3 =  py * (py * py - 1.0) * 0.1666667;

	double fy0 = cx0*data[ix-1][iy-1] + cx1*data[ix][iy-1] + cx2*data[ix+1][iy-1] + cx3*data[ix+2][iy-1];
	double fy1 = cx0*data[ix-1][iy]   + cx1*data[ix][iy]   + cx2*data[ix+1][iy]   + cx3*data[ix+2][iy];
	double fy2 = cx0*data[ix-1][iy+1] + cx1*data[ix][iy+1] + cx2*data[ix+1][iy+1] + cx3*data[ix+2][iy+1];
	double fy3 = cx0*data[ix-1][iy+2] + cx1*data[ix][iy+2] + cx2*data[ix+1][iy+2] + cx3*data[ix+2][iy+2];

	double retval = cy0*fy0 + cy1*fy1 + cy2*fy2 + cy3*fy3 + 0.5;
	if (retval < MIN_DATA_VAL) return MIN_DATA_VAL;
	if (retval > MAX_DATA_VAL) return MAX_DATA_VAL;
	return (int16)retval;
}
