// -------------------------------------------------------------------------------------------------------------------------------- 
// Crop border around the image if consist of the same pixels.
// Returns croppped border in vertical and horizontal and total number of removed pixels.

#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <map>
#include "rectpack.h"
#include "stb/stb_image++.h"

#define MAKERGBA(r, g, b, a) ((uint32_t) (((a) << 24) | ((b) << 16) | ((g) << 8) | (r)))
#define ALPHA(c)             ((uint32_t)(c) >> 24)

#define SCORE(c1,c2) ({float l1,a1,b1,l2,a2,b2;_rgba p1={.c=c1},p2={.c=c2};RGB2LAB(p1.r,p1.g,p1.b,&l1,&a1,&b1);RGB2LAB(p2.r,p2.g,p2.b,&l2,&a2,&b2);calculateDeltaE(l1,a1,b1,l2,a2,b2);})

#define CMPF1(x,y,a) ALPHA(image->pixel(x,y)) > a
#define CMP1(x,y,a)  if(CMPF1(x,y,a)) { t = false; break; } if(!t) break
#define CMPF2(x,y,t) SCORE(image->pixel(x,y), pix) > t
#define CMP2(x,y,t)  if(CMPF2(x,y,t)) { t = false; break; } if(!t) break

#define DELTA_E_K_L 2
#define DELTA_E_K_1 0.048
#define DELTA_E_K_2 0.014

//convert color from RGB to LAB
static void RGB2LAB(float r1,float g1, float b1, float *l2,float *a2, float *b2)
{
    //rgb to xyz
    r1/=255.0;
    g1/=255.0;
    b1/=255.0;
    if (r1>0.04045)  {
        r1=powf((r1+0.055)/1.055,2.4);
    } else {
        r1/=12.92;
    }
    if (g1>0.04045) {
        g1=powf((g1+0.055)/1.055,2.4);
    } else {
        g1/=12.92;
    }
    if (b1>0.04045) {
        b1=powf((b1+0.055)/1.055,2.4);
    } else {
        b1/=12.92;
    }
    r1*=100.0;
    g1*=100.0;
    b1*=100.0;
    float x = r1*0.4124+g1*0.3576+b1*0.1805;
    float y = r1*0.2126+g1*0.7152+b1*0.0722;
    float z = r1*0.0193+g1*0.1192+b1*0.9505;
    //xyz to lab
    x/=95.047;
    y/=100.000;
    z/=108.883;
    if (x>0.008856)  {
        x=powf(x,0.3333);
    } else {
        x=(7.787*x)+0.1379;
    }
    if (y>0.008856) {
        y=powf(y,0.3333);
    } else {
        y=(7.787*y)+0.1379;
    }
    if (z>0.008856) {
        z=powf(z,0.3333);
    } else {
        z=(7.787*z)+0.1379;
    }    
    *l2=(116.0*y)-16.0;
    *a2=500.0*(x-y);
    *b2=200.0*(y-z);
}

//calculate delta E
//* Just noticeable difference (JND) for CIE 1976 formula is 2.3.
//* JND for CIE94 formula is about 1.0.
//* Smaller values represent better color matching results
static float calculateDeltaE(float l1, float a1, float b1, float l2, float a2, float b2)
{
    float deltaL=l1-l2;
    float c1=sqrtf(a1*a1+b1*b1);
    float c2=sqrtf(a2*a2+b2*b2);
    float deltaC=c1-c2;
    float deltaA=a1-a2;
    float deltaB=b1-b2;
    float deltaHSquared=deltaA*deltaA+deltaB*deltaB-deltaC*deltaC;
    float deltaH;
    if (deltaHSquared>0) {
        deltaH=sqrtf(deltaHSquared);
    } else {
        deltaH=0;
    }
    const float q1=deltaL/DELTA_E_K_L;
    const float q2=deltaC/(1+DELTA_E_K_1*c1);
    const float q3=deltaH/(1+DELTA_E_K_2*c2);
    const float deltaE=sqrtf(q1*q1+q2*q2+q3*q3);
    return deltaE;
}

Stb::ImagePtr CropBorders(const Stb::ImagePtr &image,
			  bool cropColors, float cropColorThreshold,
			  bool cropAlpha, float cropAlphaThreshold,
			  uint &c_l, uint &c_r, uint &c_t, uint &c_b)
{
  if (!cropColors && !cropAlpha) return image; // nothing to crop
  
  const int width = image->width();
  const int height = image->height();

  c_l = c_r = c_t = c_b = 0;
  int w = width, h = height, x = 0, y = 0;
  bool t;

  union _rgba {
    struct {
      uint8_t r;
      uint8_t g;
      uint8_t b;
      uint8_t a;
    };
    uint32_t c;
  };

  if (cropColors) {
    //crop by color (0-1.0):
    if (cropColorThreshold > 100)
      cropColorThreshold = 1;
    else if (cropColorThreshold < 0)
      cropColorThreshold = 0;
    else
      cropColorThreshold /= 100.;
    std::map<uint32_t, int> hash;
    // corners pixels
    hash[image->pixel(0, 0)];
    hash[image->pixel(width - 1, 0)];
    hash[image->pixel(width - 1, height - 1)];
    hash[image->pixel(0, height - 1)];
    for(std::map<uint32_t, int>::iterator i = hash.begin(); i != hash.end(); ++i)
      for(std::map<uint32_t, int>::iterator j = hash.begin(); j != hash.end(); ++j) {
	const uint32_t &px1 = i->first;
	const uint32_t &px2 = j->first;
	if (SCORE(px1,px2) <= cropColorThreshold) hash[px1]++;
      }
    
    for(std::map<uint32_t, int>::iterator i = hash.begin(); i != hash.end(); ++i) {
      if(i->second > 2) {

	int w1 = width, h1 = height, x1 = 0, y1 = 0;
	const uint32_t &pix = i->first;
	
	t = true; for(; y1 < height; y++) {
	  for(int j = 0; j < width; j++)
	    CMP2(j, y1, cropColorThreshold);
	}
	t = true; for(; x1 < width; x++) {
	  for(int j = y1; j < height; j++)
	    CMP2(x1, j, cropColorThreshold);
	}
	t = true; for(; w1 > 0; w1--) {
	  for(int j = y1; j < height; j++)
	    CMP2(w1 - 1, j, cropColorThreshold);
	}
	t = true; for(; h1 > 0; h1--) {
	  for(int j = x1; j < w1; j++)
	    CMP2(j, h1 - 1, cropColorThreshold);
	}

	if ((w1-x1)*(h1-y1) < w*h) { // better cropping found

	  x = x1;
	  y = y1;
	  w = w1 - x1;
	  h = h1 - y1;

	  if (w < 0 || h < 0)
	    std::cerr << "Invalid cropped h/w: " << w << "x" << h << std::endl;
	  
	  c_l = x;
	  c_r = width - x;
	  c_t = y;
	  c_b = height - y;
	}
      }
    }
  }
  
  // continue with alpha testing:
  
  if (cropAlpha && (w > 1 || h > 1)) {
    //crop by alpha (0-0xff):
    if (cropAlphaThreshold > 100)
      cropAlphaThreshold = 0xff;
    else if (cropAlphaThreshold < 0)
      cropAlphaThreshold = 0;
    else
      cropAlphaThreshold *= 2.55;

    int w1 = w, h1 = h, x1 = x, y1 = y;
    
    t = true; for(; y1 < h; y1++) {
      for(int j = 0; j < w; j++)
	CMP1(j, y1, cropAlphaThreshold);
    }
    t = true; for(; x1 < w; x1++) {
      for(int j = y1; j < h; j++)
	CMP1(x1, j, cropAlphaThreshold);
    }
    t = true; for(; w1 > 0; w1--) {
      for(int j = y1; j < h1; j++)
	CMP1(w1 - 1, j, cropAlphaThreshold);
    }
    t = true; for(; h1 > 0; h1--) {
      for(int j = x1; j < w1; j++)
	CMP1(j, h1 - 1, cropAlphaThreshold);
    }

    x = x1;
    y = y1;
    w = w1 - x1;
    h = h1 - y1;

    if (w < 0 || h < 0)
      std::cerr << "Invalid cropped h/w: " << w << "x" << h << std::endl;
    
    c_l = x;
    c_r = width - x;
    c_t = y;
    c_b = height - y;
  }
  
  return image->copy_pixels(x, y, w, h);
}
