
/* * * * * * * * * * * * * Author's note * * * * * * * * * * * *\
*   _       _   _       _   _       _   _       _     _ _ _ _   *
*  |_|     |_| |_|     |_| |_|_   _|_| |_|     |_|  _|_|_|_|_|  *
*  |_|_ _ _|_| |_|     |_| |_|_|_|_|_| |_|     |_| |_|_ _ _     *
*  |_|_|_|_|_| |_|     |_| |_| |_| |_| |_|     |_|   |_|_|_|_   *
*  |_|     |_| |_|_ _ _|_| |_|     |_| |_|_ _ _|_|  _ _ _ _|_|  *
*  |_|     |_|   |_|_|_|   |_|     |_|   |_|_|_|   |_|_|_|_|    *
*                                                               *
*                     http://www.humus.name                     *
*                                                                *
* This file is a part of the work done by Humus. You are free to   *
* use the code in any way you like, modified, unmodified or copied   *
* into your own work. However, I expect you to respect these points:  *
*  - If you use this file and its contents unmodified, or use a major *
*    part of this file, please credit the author and leave this note. *
*  - For use in anything commercial, please request my approval.     *
*  - Share your work and ideas too as much as you can.             *
*                                                                *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#ifndef _CONVEXHULL_H_
#define _CONVEXHULL_H_

#include <math.h>
#include <stdlib.h>
#include <sys/types.h>

#ifndef _min
# define _min(x, y) (((x) < (y))? (x) : (y))
#endif

#ifndef _max
# define _max(x, y) (((x) > (y))? (x) : (y))
#endif

/* --------------------------------------------------------------------------------- */

struct vec2 {
	float x, y;

	vec2() {}
	vec2(const float ixy) {
		x = y = ixy;
	}
	vec2(const float ix, const float iy) {
		x = ix;
		y = iy;
	}

	operator float *() const { return (float *) &x; }

	void operator += (const float s);
	void operator += (const vec2 &v);
	void operator -= (const float s);
	void operator -= (const vec2 &v);
	void operator *= (const float s);
	void operator *= (const vec2 &v);
	void operator /= (const float s);
	void operator /= (const vec2 &v);
};

vec2 operator + (const vec2 &u, const vec2 &v);
vec2 operator + (const vec2 &v, const float s);
vec2 operator + (const float s, const vec2 &v);

vec2 operator - (const vec2 &u, const vec2 &v);
vec2 operator - (const vec2 &v, const float s);
vec2 operator - (const float s, const vec2 &v);

vec2 operator - (const vec2 &v);

vec2 operator * (const vec2 &u, const vec2 &v);
vec2 operator * (const float s, const vec2 &v);
vec2 operator * (const vec2 &v, const float s);

vec2 operator / (const vec2 &u, const vec2 &v);
vec2 operator / (const vec2 &v, const float s);
vec2 operator / (const float s, const vec2 &v);

bool operator == (const vec2 &u, const vec2 &v);

/* --------------------------------------------------------------------------------- */
inline void vec2::operator += (const float s){
	x += s;
	y += s;
}

inline void vec2::operator += (const vec2 &v){
	x += v.x;
	y += v.y;
}

inline void vec2::operator -= (const float s){
	x -= s;
	y -= s;
}

inline void vec2::operator -= (const vec2 &v){
	x -= v.x;
	y -= v.y;
}

inline void vec2::operator *= (const float s){
	x *= s;
	y *= s;
}

inline void vec2::operator *= (const vec2 &v){
	x *= v.x;
	y *= v.y;
}

inline void vec2::operator /= (const float s){
	x /= s;
	y /= s;
}

inline void vec2::operator /= (const vec2 &v){
	x /= v.x;
	y /= v.y;
}

inline vec2 operator + (const vec2 &u, const vec2 &v){
	return vec2(u.x + v.x, u.y + v.y);
}

inline vec2 operator + (const vec2 &v, const float s){
	return vec2(v.x + s, v.y + s);
}

inline vec2 operator + (const float s, const vec2 &v){
	return vec2(v.x + s, v.y + s);
}

inline vec2 operator - (const vec2 &u, const vec2 &v){
	return vec2(u.x - v.x, u.y - v.y);
}

inline vec2 operator - (const vec2 &v, const float s){
	return vec2(v.x - s, v.y - s);
}

inline vec2 operator - (const float s, const vec2 &v){
	return vec2(v.x - s, v.y - s);
}

inline vec2 operator - (const vec2 &v){
	return vec2(-v.x, -v.y);
}

inline vec2 operator * (const vec2 &u, const vec2 &v){
	return vec2(u.x * v.x, u.y * v.y);
}

inline vec2 operator * (const float s, const vec2 &v){
	return vec2(v.x * s, v.y * s);
}

inline vec2 operator * (const vec2 &v, const float s){
	return vec2(v.x * s, v.y * s);
}

inline vec2 operator / (const vec2 &u, const vec2 &v){
	return vec2(u.x / v.x, u.y / v.y);
}

inline vec2 operator / (const vec2 &v, const float s){
	return vec2(v.x / s, v.y / s);
}

inline vec2 operator / (const float s, const vec2 &v){
	return vec2(s / v.x, s / v.y);
}

inline bool operator == (const vec2 &u, const vec2 &v){
	return (u.x == v.x && u.y == v.y);
}

/* --------------------------------------------------------------------------------- */

inline float rsqrtf(const float v){
	union {
		float vh;
		int i0;
	};

	union {
		float vr;
		int i1;
	};

	vh = v * 0.5f;
	i1 = 0x5f3759df - (i0 >> 1);
	return vr * (1.5f - vh * vr * vr);
}

inline float dot(const vec2 &u, const vec2 &v){
	return u.x * v.x + u.y * v.y;
}

inline float lerp(const float u, const float v, const float x){
	return u + x * (v - u);
}

inline vec2 lerp(const vec2 &u, const vec2 &v, const float x){
	return u + x * (v - u);
}

inline vec2 lerp(const vec2 &u, const vec2 &v, const vec2 &x){
	return u + x * (v - u);
}

inline float cerp(const float u0, const float u1, const float u2, const float u3, float x){
	float p = (u3 - u2) - (u0 - u1);
	float q = (u0 - u1) - p;
	float r = u2 - u0;
	return x * (x * (x * p + q) + r) + u1;
}

inline vec2 cerp(const vec2 &u0, const vec2 &u1, const vec2 &u2, const vec2 &u3, float x){
	vec2 p = (u3 - u2) - (u0 - u1);
	vec2 q = (u0 - u1) - p;
	vec2 r = u2 - u0;
	return x * (x * (x * p + q) + r) + u1;
}

inline float sign(const float v){
	return (v > 0)? 1.0f : (v < 0)? -1.0f : 0.0f;
}

inline vec2 sign(const vec2 &v){
	return vec2(sign(v.x), sign(v.y));
}

inline float clamp(const float v, const float c0, const float c1){
	return _min(_max(v, c0), c1);
}

inline vec2 normalize(const vec2 &v){
	float invLen = 1.0f / sqrtf(v.x * v.x + v.y * v.y);
	return v * invLen;
}

inline vec2 fastNormalize(const vec2 &v){
	float invLen = rsqrtf(v.x * v.x + v.y * v.y);
	return v * invLen;
}

inline float length(const vec2 &v){
	return sqrtf(v.x * v.x + v.y * v.y);
}

inline float distance(const vec2 &u, const vec2 &v){
    vec2 d = u - v;
	return dot(d, d);
}

inline float sCurve(const float t){
	return t * t * (3 - 2 * t);
}

/* --------------------------------------------------------------------------------- */
typedef vec2 float2;

/* --------------------------------------------------------------------------------- */
struct CHNode
{
	CHNode *Prev;
	CHNode *Next;
	float2 Point;
};

class ConvexHull
{
public:
	ConvexHull();
	~ConvexHull();

	void Clear();
	bool InsertPoint(const float2 &point);
	bool RemoveLeastRelevantEdge();
	uint FindOptimalPolygon(float2 *dest, uint vertex_count, float *area = NULL);

	bool GoToFirst() { return (m_Curr = m_Root) != NULL; }
	bool GoToNext () { return (m_Curr = m_Curr->Next) != m_Root; }

	const float2 &GetCurrPoint() const { return m_Curr->Point; }
	const float2 &GetNextPoint() const { return m_Curr->Next->Point; }
	const float2 &GetPrevPoint() const { return m_Curr->Prev->Point; }

	uint GetCount() const { return m_Count; }
	float GetArea() const;

protected:
	CHNode *m_Root;
	CHNode *m_Curr;
	uint m_Count;

};

#endif // _CONVEXHULL_H_
