/* vim: set ai noet ts=4 sw=4 tw=115: */
//
// Copyright (c) 2014 Nikolay Zapolnov (zapolnov@gmail.com).
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//

#include <memory>
#include <stdexcept>

#include "stb_image++.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"
#include "stb_image.h"
#include "stb_image_write.h"

#include "bitmap_image.h"

#if defined(__GNUC__) || defined(__clang__)
 #define LIKELY(x) (__builtin_expect(!!(x), 1))
 #define UNLIKELY(x) (__builtin_expect(!!(x), 0))
#elif defined(_MSC_VER)
 #define LIKELY(x) (x)
 #define UNLIKELY(x) (x)
#else
 #define LIKELY(x) (x)
 #define UNLIKELY(x) (x)
#endif


#define MAX std::max
#define MIN std::min

typedef unsigned char ubyte;
typedef ubyte* ubyteptr;
typedef ushort* ushortptr;
typedef uint* uintptr;

//-----------------------------------------------------------------------------
namespace do_not_use_me
{
  template <class TYPE, class... ARGS> struct make_ptr_proxy : public TYPE
  {
    inline make_ptr_proxy(ARGS&&... args) : TYPE(std::forward<ARGS>(args)...) {}
  };
}

template <class TYPE, class... ARGS> std::shared_ptr<TYPE> make_ptr(ARGS&&... args)
{
  return std::static_pointer_cast<TYPE>(
					std::make_shared<do_not_use_me::make_ptr_proxy<TYPE, ARGS...> >(std::forward<ARGS>(args)...)
					);
}
//-----------------------------------------------------------------------------
void istream_check_error(std::istream & stream, const char * message)
{
  if (UNLIKELY(stream.bad() || stream.fail()))
    throw std::runtime_error(message);
}
size_t istream_read(std::istream & stream, void * buf, size_t size, const std::nothrow_t &)
{
  char * p = reinterpret_cast<char *>(buf);
  size_t totalBytesRead = 0;

  do
    {
      if (stream.eof() || stream.bad() || stream.fail())
	break;
      
      std::ios_base::iostate state = stream.rdstate();

      stream.read(p, static_cast<std::streamsize>(size));
      size_t bytesRead = static_cast<size_t>(stream.gcount());

      if (stream.eof())
	stream.clear(state | std::ios_base::eofbit);

      totalBytesRead += bytesRead;
      p += bytesRead;
      size -= bytesRead;
    }
  while (size > 0);
  
  return totalBytesRead;
}
size_t istream_read(std::istream & stream, void * buf, size_t size)
{
  size_t bytesRead = istream_read(stream, buf, size, std::nothrow);
  istream_check_error(stream, "read failed.");
  return bytesRead;
}
//-----------------------------------------------------------------------------
// temporary bitmap from shared buffer:
class bitmap_image_tmp : public bitmap_image {
public:
  bitmap_image_tmp(const Stb::ImagePtr &img)
  {
    data_ = (unsigned char *)img->data();
    width_ = img->width();
    height_ = img->height();
    bytes_per_pixel_ = img->format();
    length_ = width_ * height_ * bytes_per_pixel_;
    row_increment_ = width_ * bytes_per_pixel_;
  }
  bitmap_image_tmp(unsigned char * data, const unsigned int width, const unsigned int height, const unsigned int channels)
  {
    data_ = data;
    bytes_per_pixel_ = channels;
    length_ = width * height * channels;
    width_ = width;
    height_ = height;
    row_increment_ = width * channels;
   }
  ~bitmap_image_tmp() { data_ = NULL; }
};
//-----------------------------------------------------------------------------
static char g_DummyData;

struct Stb::Image::Wrapper : public Stb::Image
{
  inline Wrapper() : Image(&g_DummyData) {}
};

static int stb_eof(void * user)
{
	try
	{
		std::istream * stream = reinterpret_cast<std::istream *>(user);
		return stream->eof() || stream->bad() || stream->fail();
	}
	catch (const std::exception & e)
	{
		std::cerr << "Error reading image: " << e.what() << std::endl;
		return 1;
	}
}

static int stb_read(void * user, char * data, int size)
{
	if (size < 0)
		size = 0;

	try
	{
	  std::istream * stream = reinterpret_cast<std::istream *>(user);
	  return static_cast<int>(istream_read(*stream, data, static_cast<size_t>(size)));
	}
	catch (const std::exception & e)
	{
	  std::cerr << "Error reading image: " << e.what() << std::endl;
	  return 0;
	}
}

static void stb_skip(void * user, int n)
{
	try
	{
		std::istream * stream = reinterpret_cast<std::istream *>(user);
		stream->ignore(static_cast<std::streamsize>(n));
	}
	catch (const std::exception & e)
	{
		std::cerr << "Error reading image: " << e.what() << std::endl;
	}
}

static const stbi_io_callbacks g_StbCB = {
	stb_read,
	stb_skip,
	stb_eof
};

Stb::ImagePtr Stb::Image::clone()
{
  ImagePtr image = make_ptr<Image::Wrapper>();

  image->m_Width = m_Width;
  image->m_Height = m_Height;
  image->m_Format = m_Format;
  image->m_Data = calloc(m_Width * m_Height, bytesPerPixel());
  if ( !image->m_Data )
    throw std::runtime_error("unable to copy pixels from the image.");
  memcpy(image->m_Data, m_Data, m_Width * m_Height * bytesPerPixel());

  return image;
}

Stb::Image::~Image()
{
  if (m_Data != &g_DummyData)
    stbi_image_free(m_Data);
}

bool Stb::Image::valid() const { return m_Data != &g_DummyData; }

Stb::ImagePtr Stb::Image::loadFromStream(std::istream & s, Format fmt)
{
	ImagePtr image = make_ptr<Image::Wrapper>();

	try
	{
		int imageFmt = UNKNOWN;

		image->m_Data = stbi_load_from_callbacks(&g_StbCB, &s, &image->m_Width, &image->m_Height, &imageFmt, fmt);
		if (!image->m_Data)
			throw std::runtime_error(stbi_failure_reason());

		image->m_Format = static_cast<Format>(fmt == UNKNOWN ? imageFmt : fmt);
		if (image->m_Format == UNKNOWN)
			throw std::runtime_error("unable to determine pixel format for the image.");
	}
	catch (const std::exception & e)
	{
		if (image->m_Data)
			stbi_image_free(image->m_Data);

		std::cerr << "WARNING: Error reading image with message: " << e.what() << std::endl;
		image->m_Data = &g_DummyData;
		image->m_Width = 0;
		image->m_Height = 0;
		image->m_Format = UNKNOWN;
	}

	return image;
}

Stb::ImagePtr Stb::Image::createNew(uint w, uint h, Format fmt)
{
	ImagePtr image = make_ptr<Image::Wrapper>();

	try
	{
		int imageFmt = (fmt == UNKNOWN ? RGBA : fmt);

		image->m_Data = calloc( w * h, imageFmt );
		if (!image->m_Data)
			throw std::runtime_error("cannot create a new image.");

		image->m_Format = static_cast<Format>(imageFmt);
		image->m_Width = w;
		image->m_Height = h;
	}
	catch (const std::exception & e)
	{
		if (image->m_Data)
			stbi_image_free(image->m_Data);

		std::cerr << "Error creating new image " << w << "x" << "h." << std::endl;
		image->m_Data = &g_DummyData;
		image->m_Width = 0;
		image->m_Height = 0;
		image->m_Format = UNKNOWN;
	}

	return image;
}

//-- operations:
//-----------------------------------------------------------------------------
Stb::ImagePtr Stb::Image::flip_image()
{
  const int channels = bytesPerPixel();
  
  unsigned char *img = (unsigned char*)calloc( m_Width * m_Height, channels );
  if (!img)
    throw std::runtime_error("cannot create a new image.");
  memcpy( img, data(), m_Width * m_Height * channels );

  bitmap_image_tmp bmp( img, m_Width, m_Height, channels );
  bmp.vertical_flip();

  ImagePtr image = make_ptr<Image::Wrapper>();
  image->m_Data = img;
  image->m_Width = m_Width;
  image->m_Height = m_Height;
  image->m_Format = m_Format;
  return image;
}
//-----------------------------------------------------------------------------
Stb::ImagePtr Stb::Image::rotate_image()
{
  const uint w = m_Width;
  const uint h = m_Height;
  const uint szPixel = bytesPerPixel();
  const uint szRow = szPixel*w;
  const uint szCol = szPixel*h;

  const char * src_data = (char*)m_Data;
  char * dst_data = (char*)calloc(w * h, szPixel);
  if (!dst_data)
    throw std::runtime_error("cannot create a new image.");
  const char *s;
  char *d;
  for(uint y = 0, yb = 0, xb = 0; y < h; ++y, yb += szRow, xb += szPixel ) {
    s = src_data + yb;
    d = dst_data + xb;
    for(uint x = 0; x < w; ++x) {
      memcpy(d, s, szPixel);
      d += szCol;
      s += szPixel;
    }
  }

  ImagePtr image = make_ptr<Image::Wrapper>();
  image->m_Data = dst_data;
  image->m_Width = h;
  image->m_Height = w;
  image->m_Format = m_Format;
  return image;
}
//-----------------------------------------------------------------------------
Stb::ImagePtr Stb::Image::gray_scale()
{
  ImagePtr image = make_ptr<Image::Wrapper>();
  image->m_Data = &g_DummyData;
  image->m_Width = 0;
  image->m_Height = 0;
  image->m_Format = UNKNOWN;

  const int channels = bytesPerPixel();

  if (channels < 3) {
    std::cerr << "gray_scale() is for RGB and ARGB formats." << std::endl;
    return image;
  }
  
  uint len = m_Width * m_Height;
  unsigned char * pixels = (unsigned char*)malloc(len);

  unsigned char *src = (unsigned char *)m_Data, *dest = pixels;
  do {
    *dest++ = (77 * src[0] + 151 * src[1] + 28 * src[2] + 128) >> 8;
    src += channels;
  } while (--len);

  image->m_Data = pixels;
  image->m_Width = m_Width;
  image->m_Height = m_Height;
  image->m_Format = ALPHA;

  return image;
}
//-----------------------------------------------------------------------------
Stb::ImagePtr Stb::Image::dilate()
{
  ImagePtr image = make_ptr<Image::Wrapper>();
  image->m_Data = &g_DummyData;
  image->m_Width = 0;
  image->m_Height = 0;
  image->m_Format = UNKNOWN;

  if (m_Format != ALPHA) {
    std::cerr << "dilate() is for ALPHA format only." << std::endl;
    return image;
  }

  int w = m_Width;
  int h = m_Height;

  unsigned char *pixels = (unsigned char*)malloc(w * h);
  unsigned char *dst = pixels;

  unsigned char *src = (unsigned char *)m_Data;

  for (int y = 0; y < h; y++){
    for (int x = 0; x < w; x++){
      int startX = MAX(x - 1, 0);
      int endX = MIN(x + 2, w);
      int startY = MAX(y - 1, 0);
      int endY = MIN(y + 2, h);

      int max = 0;
      for (int iy = startY; iy < endY; iy++)
	{
	  for (int ix = startX; ix < endX; ix++)
	    {
	      int c = src[iy * w + ix];
	      if (c > max)
		max = c;
	    }
	}

      *dst++ = max;
    }
  }

  image->m_Data = pixels;
  image->m_Width = m_Width;
  image->m_Height = m_Height;
  image->m_Format = ALPHA;

  return image;
}
//-----------------------------------------------------------------------------
bool Stb::Image::alpha() const
{
  bool alpha = false;
  if ( m_Format == RGBA ) {	// have alpha channel?
    const unsigned char * data = (const unsigned char *)m_Data + 3;	// only alpha channel is interesting
    const long size = m_Width * m_Height;
    for(long i = 0;(i < size) && (!alpha); ++i, data += 4)
      alpha = (*data != 255); // partially transparent pixel found alpha channel used
  }
  return alpha;
}
//-----------------------------------------------------------------------------

#define MAKERGBA(r,g,b,a) ((uint)(((a) << 24) | ((b) << 16) | ((g) << 8) | (r)))

uint Stb::Image::pixel(uint x, uint y) {
  switch(bytesPerPixel()) {
  case 1: return ubyteptr(m_Data)[y * m_Width + x];
  case 2: return ushortptr(m_Data)[y * m_Width + x];
  case 3: {
    const int perRow = m_Width * 3;
    ubyte r = ubyteptr(m_Data)[y * perRow + x * 3];
    ubyte g = ubyteptr(m_Data)[y * perRow + x * 3 + 1];
    ubyte b = ubyteptr(m_Data)[y * perRow + x * 3 + 2];
    return MAKERGBA(r,g,b,0xff);
  }
  case 4: return uintptr(m_Data)[y * m_Width + x];
  }
  std::cerr << "pixel(): unsupported pixel size " << bytesPerPixel() << std::endl;
  exit(-1);
}
uint Stb::Image::pixel(uint x, uint y, uint p) {
  switch(bytesPerPixel()) {
  case 4: return (uintptr(m_Data)[y * m_Width + x] = p);
  case 3: {
    const int perRow = m_Width * 3;
    union {
      struct {
	uint8_t r;
	uint8_t g;
	uint8_t b;
	uint8_t a;
      };
      uint32_t c;
    } _p = { .c=p };
    (ubyteptr(m_Data)[y * perRow + x * 3]) = _p.r;
    (ubyteptr(m_Data)[y * perRow + x * 3 + 1]) = _p.g;
    (ubyteptr(m_Data)[y * perRow + x * 3 + 2]) = _p.b;
    return p;
  }
  case 2: return (ushortptr(m_Data)[y * m_Width + x] = p);
  case 1: return (ubyteptr(m_Data)[y * m_Width + x] = p);
  }
  std::cerr << "pixel(): unsupported pixel size " << bytesPerPixel() << std::endl;
  exit(-1);
}
//-----------------------------------------------------------------------------
Stb::ImagePtr Stb::Image::copy_pixels(uint x, uint y, uint w, uint h)
{
  const int channels = bytesPerPixel();
  
  unsigned char *img = (unsigned char*)calloc( w * h, channels );
  if (!img)
    throw std::runtime_error("cannot create a new image.");

  bitmap_image_tmp dst( img, w, h, channels );
  bitmap_image_tmp bmp( (unsigned char*)m_Data, m_Width, m_Height, channels );
  if ( !bmp.region(x, y, w, h, dst) ) {
    std::cerr << "Failed to copy region: " << x << "x" << y << "/" << w << "x" << h << std::endl;
  }

  ImagePtr image = make_ptr<Image::Wrapper>();
  image->m_Data = img;
  image->m_Width = w;
  image->m_Height = h;
  image->m_Format = m_Format;
  return image;
}
//-----------------------------------------------------------------------------
bool Stb::Image::set_pixels(uint x, uint y, uint w, uint h, const Stb::ImagePtr &src)
{
  bitmap_image_tmp bmp( (unsigned char*)m_Data, m_Width, m_Height, bytesPerPixel() );
  bitmap_image_tmp src_bmp(src);
  return bmp.set_region(x, y, w, h, src_bmp);
}
//-----------------------------------------------------------------------------
Stb::ImagePtr Stb::Image::remove_channels(bool keepCh0, bool keepCh1, bool keepCh2, bool keepCh3)
{
  ImagePtr image = make_ptr<Image::Wrapper>();
  image->m_Format = UNKNOWN;

  const uint srcChannels = m_Format;
  if (srcChannels < 4) keepCh3 = false;
  if (srcChannels < 3) keepCh2 = false;
  if (srcChannels < 2) keepCh1 = false;

  if (!(keepCh0 || keepCh1 || keepCh2 || keepCh3)) return image; // empty
  const uint destChannels = int(keepCh0) + int(keepCh1) + int(keepCh2) + int(keepCh3);
  if (srcChannels == destChannels) return clone(); // same


  uint nPixels = m_Width * m_Height;
  const uint bpc = bytesPerPixel();

  ubyte *newPixels = new ubyte[nPixels * destChannels];

  if (bpc == 1) {
    ubyte *src = (ubyte *) m_Data;
    ubyte *dst = (ubyte *) newPixels;
    do {
      if (keepCh0) *dst++ = src[0];
      if (keepCh1) *dst++ = src[1];
      if (keepCh2) *dst++ = src[2];
      if (keepCh3) *dst++ = src[3];
      src += srcChannels;
    } while (--nPixels);
  } else if (bpc == 2) {
    ushort *src = (ushort *) m_Data;
    ushort *dst = (ushort *) newPixels;
    do {
      if (keepCh0) *dst++ = src[0];
      if (keepCh1) *dst++ = src[1];
      if (keepCh2) *dst++ = src[2];
      if (keepCh3) *dst++ = src[3];
      src += srcChannels;
    } while (--nPixels);
  } else {
    uint *src = (uint *) m_Data;
    uint *dst = (uint *) newPixels;
    do {
      if (keepCh0) *dst++ = src[0];
      if (keepCh1) *dst++ = src[1];
      if (keepCh2) *dst++ = src[2];
      if (keepCh3) *dst++ = src[3];
      src += srcChannels;
    } while (--nPixels);
  }

  image->m_Data = newPixels;
  image->m_Width = m_Width;
  image->m_Height = m_Height;
  image->m_Format = (Stb::Image::Format)(destChannels - srcChannels);
  return image;
}
//-----------------------------------------------------------------------------
void Stb::Image::save(std::string filename) const {
  stbi_write_png(filename.c_str(), m_Width, m_Height, m_Format, m_Data, 0);
}
