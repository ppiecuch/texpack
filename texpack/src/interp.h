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

#ifndef _INTERP_H
#define _INTERP_H

#include <cstdint>

typedef uint16_t uint16;
typedef int16_t  int16;
typedef int32_t  int32;

#define NMAX    4096
#define NBUF    80
#define BIG_BUF 255
#define NBOX    20
#define NHIST   65536
#define SMALL   1.0e-8
#define NWINDOW 16

#define MAX_DATA_VAL  32767
#define MIN_DATA_VAL -32767

typedef int16 (*PFI16)();

int16 lagrange(double x, double y, int16 **data, int nrow, int ncol, int16 fill);
int16 sinc(double x, double y, int16 **data, int nrow, int ncol, int16 fill);
int16 bilinear(double x, double y, int16 **data, int nrow, int ncol, int16 fill);
int16 bincol(double x, double y, int16 **data, int nrow, int ncol, int16 fill);
int16 binrow(double x, double y, int16 **data, int nrow, int ncol, int16 fill);
void  initsinc(double dx, double dy);

#endif /* _INTERP_H */
