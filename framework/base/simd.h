/*
 *	Copyright (c) 2009 Joel de Vahl
 *	              2009 Markus Ålind
 *	see LICENSE file for more info
 */

#pragma once

#include "base.h"
#include <cmath>

#define SIMD_NONE
//#define SIMD_ALTIVEC
//#define SIMD_SSE 2
//#define SIMD_SSE 3
//#define SIMD_SSE 4

#if defined SIMD_NONE
class vec128
{
public:
	union
	{
		fp32 x;
		uint32 x_u32;
	};
	union
	{
		fp32 y;
		uint32 y_u32;
	};
	union
	{
		fp32 z;
		uint32 z_u32;
	};
	union
	{
		fp32 w;
		uint32 w_u32;
	};

	vec128() {}
	vec128(fp32 _x, fp32 _y, fp32 _z, fp32 _w) : x(_x), y(_y), z(_z), w(_w) {}
	vec128(uint32 _x, uint32 _y, uint32 _z, uint32 _w) : x_u32(_x), y_u32(_y), z_u32(_z), w_u32(_w) {}
	vec128(fp32 f) : x(f), y(f), z(f), w(f) {}
	vec128(uint32 i) : x_u32(i), y_u32(i), z_u32(i), w_u32(i) {}
	vec128(const vec128& v) : x(v.x), y(v.y), z(v.z), w(v.w) {}
	const vec128& operator=(const vec128& v) { x = v.x; y = v.y; z = v.z; w = v.w; }
};

#elif defined SIMD_ALTIVEC
#	include <altivec.h>
#	undef bool
#	undef pixel
typedef vector fp32 vec128;



#elif defined SIMD_SPU
typedef vector fp32 vec128;



#elif defined SIMD_SSE
#	include <xmmintrin.h>

#	if SIMD_SSE >= 2
#		include <emmintrin.h>
#	endif

#	if SIMD_SSE >= 3
#		include <pmmintrin.h>
#	endif

#	if SIMD_SSE >= 4
#		include <smmintrin.h>
#	endif

typedef __m128 vec128;

#else
#error SIMD math not implemented for this platform
#endif

/*-----------------------------------------------------------------*\
 | ARITHMETIC OPERATION
\*-----------------------------------------------------------------*/

// These functions has variants for different types stored in vec128
F_FORCEINLINE vec128 vAdd				(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vAdd_u32			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vSub				(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vSub_u32			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vMul				(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vMul_u32			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vDiv				(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vDiv_u32			(vec128 v1, vec128 v2);

// These functions are defined for vec128 as 4x fp32 only
F_FORCEINLINE vec128 vMAdd			(vec128 v1, vec128 v2, vec128 v3);
F_FORCEINLINE vec128 vDot3			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vDot4			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vSqrt			(vec128 v);
F_FORCEINLINE vec128 vRce				(vec128 v);
F_FORCEINLINE vec128 vRc				(vec128 v);
F_FORCEINLINE vec128 vRsqe			(vec128 v);
F_FORCEINLINE vec128 vRsq				(vec128 v);

/*-----------------------------------------------------------------*\
 | COMPARSION OPERATIONS
\*-----------------------------------------------------------------*/

F_FORCEINLINE vec128 vCmpGE			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpGE_u32		(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpG			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpG_u32		(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpLE			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpLE_u32		(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpL			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpL_u32		(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpEQ			(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vCmpEQ_u32		(vec128 v1, vec128 v2);

/*-----------------------------------------------------------------*\
 | BIT AND BYTE TWIDDLING
\*-----------------------------------------------------------------*/

// Agnostic to the type stored in vec128
F_FORCEINLINE vec128 vRotR			(vec128 v);
F_FORCEINLINE vec128 vRotR2			(vec128 v);
F_FORCEINLINE vec128 vRotL			(vec128 v);
F_FORCEINLINE vec128 vRotL2			(vec128 v);
F_FORCEINLINE vec128 vSplat			(vec128 v, uint8 i);
F_FORCEINLINE vec128 vMuxLow			(vec128 l, vec128 h);
F_FORCEINLINE vec128 vMuxHigh			(vec128 l, vec128 h);
F_FORCEINLINE vec128 vMergeLow		(vec128 l, vec128 h);
F_FORCEINLINE vec128 vMergeHigh		(vec128 l, vec128 h);
F_FORCEINLINE vec128 vOr				(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vAnd				(vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vNot				(vec128 v);
F_FORCEINLINE vec128 vShiftLeftByte	(vec128 v, uint32 nBytes);

F_FORCEINLINE vec128 vSelMsk			(vec128 m, vec128 v1, vec128 v2);
F_FORCEINLINE vec128 vMskW			(vec128 _v, vec128 _w);

// Implemented as macros
//F_FORCEINLINE vec128 vShuffle1(vec128 v1, uint8 _i0, uint8 _i1, uint8 _i2, uint8 _i3);

/*-----------------------------------------------------------------*\
 | CONVERT, EXTRACT, LOAD AND STORE
\*-----------------------------------------------------------------*/

F_FORCEINLINE fp32 vExtract			(vec128 v, uint8 i);
F_FORCEINLINE uint32 vExtract_u32	(vec128 v, uint8 i);

F_FORCEINLINE vec128 vConv_s32float	(vec128 v);
F_FORCEINLINE vec128 vConv_floats32	(vec128 v);
F_FORCEINLINE vec128 vConv_floats32	(vec128 v, vec128 scale);

F_FORCEINLINE vec128 vInf				();
F_FORCEINLINE vec128 vNInf			();
F_FORCEINLINE vec128 vZero			();
F_FORCEINLINE vec128 vScalar			(fp32 f);
F_FORCEINLINE vec128 vScalar_u32		(uint32 u);
F_FORCEINLINE vec128 vLoad			(fp32 x, fp32 y, fp32 z, fp32 w);
F_FORCEINLINE vec128 vLoad_u32		(uint32 x, uint32 y, uint32 z, uint32 w);
F_FORCEINLINE vec128 vLoad			(fp32* p);
F_FORCEINLINE vec128 vLoad_u32		(uint32* p);
F_FORCEINLINE void vStore			(fp32* p, vec128 v);
F_FORCEINLINE void vStore_u32		(uint32* p, vec128 v);

/*-----------------------------------------------------------------*\
 | THE IMPLEMENTATION
\*-----------------------------------------------------------------*/


// macros

#if defined SIMD_ALTIVEC

#elif defined SIMD_SPU
#define F_SHUFFLE_MSK(_i0, _i1, _i2, _i3) ((vec128)((vector unsigned char){ _i0*4, _i0*4+1, _i0*4+2, _i0*4+3,\
	_i1*4, _i1*4+1, _i1*4+2, _i1*4+3,\
	_i2*4+16, _i2*4+1+16, _i2*4+2+16, _i2*4+3+16,\
	_i3*4+16, _i3*4+1+16, _i3*4+2+16, _i3*4+3+16}))
#elif defined SIMD_SSE
#define F_SHUFFLE_MSK(_i0, _i1, _i2, _i3) ((vec128)_MM_SHUFFLE(3-_i0, 3-_i1, 3-_i2, 3-_i3))
#else

#endif


#if defined SIMD_ALTIVEC
#define vShuffle2(v1, v2, _i0, _i1, _i2, _i3) \
		vec_perm(v1, v2, (vector unsigned char){ \
					_i0*4, _i0*4+1, _i0*4+2, _i0*4+3,\
					_i1*4, _i1*4+1, _i1*4+2, _i1*4+3,\
					_i2*4, _i2*4+1, _i2*4+2, _i2*4+3,\
					_i3*4, _i3*4+1, _i3*4+2, _i3*4+3,\
					})
#elif defined SIMD_SPU
#define vShuffle2(v1, v2, _i0, _i1, _i2, _i3) \
		spu_shuffle(v1, v2, (vector unsigned char){ \
					_i0*4, _i0*4+1, _i0*4+2, _i0*4+3,\
					_i1*4, _i1*4+1, _i1*4+2, _i1*4+3,\
					_i2*4, _i2*4+1, _i2*4+2, _i2*4+3,\
					_i3*4, _i3*4+1, _i3*4+2, _i3*4+3,\
					})
#elif defined SIMD_SSE
#else
#endif

#if defined SIMD_ALTIVEC
#define vMask(x, y, z, w) vLoad_u32(x * 0xffffffff, y * 0xffffffff, z * 0xffffffff, w * 0xffffffff)
#elif defined SIMD_SPU
//#define vMask(x, y, z, w) vLoad_u32(x * 0xffffffff, y * 0xffffffff, z * 0xffffffff, w * 0xffffffff)
#define vMask(x, y, z, w) ((vec128) spu_maskb((u16)((~(1-x)&0xf000) | (~(1-y)&0xf00) | (~(1-z)&0xf0) | (~(1-w)&0xf))))
//#define vMask(x, y, z, w) ((vec128) spu_maskw((uint8)((x?8:0) | (y?4:0) | (z?2:0) | (w?1:0))))
#elif defined SIMD_SSE
#define vMask(x, y, z, w) vLoad_u32(x * 0xffffffff, y * 0xffffffff, z * 0xffffffff, w * 0xffffffff)
#else
#define vMask(x, y, z, w) vLoad_u32(x * 0xffffffff, y * 0xffffffff, z * 0xffffffff, w * 0xffffffff)
#endif

#if defined SIMD_ALTIVEC || defined SIMD_SPU
#define vShuffle1(v, _i0, _i1, _i2, _i3) \
		vShuffle2(v, v, _i0, _i1, _i2, _i3)
#elif defined SIMD_SSE
#define vShuffle1(v, _i0, _i1, _i2, _i3) \
		_mm_shuffle_ps(v, v, _MM_SHUFFLE(_i3, _i2, _i1, _i0))
#else
#endif


/*
	Function: vAdd
		Element wise addition of two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		The two vectors added together.
*/
F_FORCEINLINE vec128 vAdd(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_add(v1, v2);
#elif defined SIMD_SPU
	return spu_add(v1, v2);
#elif defined SIMD_SSE
	return _mm_add_ps(v1, v2);
#else
	return vec128(v1.x+v2.x, v1.y+v2.y, v1.z+v2.z, v1.w+v2.w);
#endif
}

F_FORCEINLINE vec128 vAdd_u32(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return (vec128)vec_add((vector unsigned int)v1, (vector unsigned int)v2);
#elif defined SIMD_SPU
	return (vec128)spu_add((vector unsigned int)v1, (vector unsigned int)v2);
#elif defined SIMD_SSE
	return _mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return vec128(v1.x_u32+v2.x_u32, v1.y_u32+v2.y_u32, v1.z_u32+v2.z_u32, v1.w_u32+v2.w_u32);
#endif
}

/*
	Function: vSub
		Element wise subtraction of two vectors.
*/
F_FORCEINLINE vec128 vSub(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_sub(v1, v2);
#elif defined SIMD_SPU
	return spu_sub(v1, v2);
#elif defined SIMD_SSE
	return _mm_sub_ps(v1, v2);
#else
	return vec128(v1.x-v2.x, v1.y-v2.y, v1.z-v2.z, v1.w-v2.w);
#endif
}

F_FORCEINLINE vec128 vSub_u32(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return (vec128)vec_sub((vector unsigned int)v1, (vector unsigned int)v2);
#elif defined SIMD_SPU
	return (vec128)spu_sub((vector unsigned int)v1, (vector unsigned int)v2);
#elif defined SIMD_SSE
	return _mm_castsi128_ps(_mm_sub_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return vec128(v1.x_u32-v2.x_u32, v1.y_u32-v2.y_u32, v1.z_u32-v2.z_u32, v1.w_u32-v2.w_u32);
#endif
}

/*
	Function: vMul
		Element wise multiplication of two vectors.
*/
F_FORCEINLINE vec128 vMul(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_madd(v1, v2, vZero());
#elif defined SIMD_SPU
	return spu_mul(v1, v2);
#elif defined SIMD_SSE
	return _mm_mul_ps(v1, v2);
#else
	return vec128(v1.x*v2.x, v1.y*v2.y, v1.z*v2.z, v1.w*v2.w);
#endif
}

/*
	Function: vDiv
		Element wise division of two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		The first vector divided by the second.
*/
F_FORCEINLINE vec128 vDiv(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_madd(v1, vRc(v2), vZero());
#elif defined SIMD_SPU
	return spu_mul(v1, vRc(v2));
#elif defined SIMD_SSE
	return _mm_div_ps(v1, v2);
#else
	return vec128(v1.x/v2.x, v1.y/v2.y, v1.z/v2.z, v1.w/v2.w);
#endif
}

/*
	Function: vMadd
		Multiplies two vectors and adds a third. Operates element wise.

	Parameters:
		v1 - first vector
		v2 - second vector
		v3 - third vector (add)

	Returns:
		(v1 * v2) + v3
*/
F_FORCEINLINE vec128 vMAdd(vec128 v1, vec128 v2, vec128 v3)
{
#if defined SIMD_ALTIVEC
	return vec_madd(v1, v2, v3);
#elif defined SIMD_SPU
	return spu_madd(v1, v2, v3);
#elif defined SIMD_SSE
	return _mm_add_ps(_mm_mul_ps(v1, v2), v3);
#else
	return vec128(v1.x*v2.x+v3.x, v1.y*v2.y+v3.y, v1.z*v2.z+v3.z, v1.w*v2.w+v3.w);
#endif
}

/*
	Function: vDot3
		3 element dot product (scalar product) between two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		Vector containing the dot product in all fields.
*/
F_FORCEINLINE vec128 vDot3(vec128 v1, vec128 v2)
{
//	TODO: Clean this function up
#if defined SIMD_ALTIVEC
	const vec128 d = vMul(v1, v2);
	vec128 res = vSplat(d, 0);
	res = vAdd(res, vSplat(d, 1));
	res = vAdd(res, vSplat(d, 2));
	return res;
#elif defined SIMD_SPU
	const vec128 d = vMul(v1, v2);
	vec128 res = vSplat(d, 0);
	res = vAdd(res, vSplat(d, 1));
	res = vAdd(res, vSplat(d, 2));
	return res;
#elif defined SIMD_SSE
#	if SIMD_SSE >= 4
	return _mm_dp_ps(v1, v2, 0x77);
#	else
	const vec128 d = vMul(v1, v2);
	vec128 res = vSplat(d, 0);
	res = vAdd(res, vSplat(d, 1));
	res = vAdd(res, vSplat(d, 2));
	return res;
#	endif
#else
	return vec128(v1.x*v2.x + v1.y*v2.y + v1.z*v2.z);
#endif
}

/*
	Function: vDot4
		4 element dot product (scalar product) between two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		Vector containing the dot product in all fields.
*/
F_FORCEINLINE vec128 vDot4(vec128 v1, vec128 v2)
{
//	TODO: Clean this function up
#if defined SIMD_ALTIVEC
	const vec128 d = vMul(v1, v2);
	vec128 res = vSplat(d, 0);
	res = vAdd(res, vSplat(d, 1));
	res = vAdd(res, vSplat(d, 2));
	res = vAdd(res, vSplat(d, 3));
	return res;
#elif defined SIMD_SPU
	const vec128 d = vMul(v1, v2);
	vec128 res = vSplat(d, 0);
	res = vAdd(res, vSplat(d, 1));
	res = vAdd(res, vSplat(d, 2));
	res = vAdd(res, vSplat(d, 3));
	return res;
#elif defined SIMD_SSE
#	if SIMD_SSE >= 4
	return _mm_dp_ps(v1, v2, 0xff);
#	else
	const vec128 d = vMul(v1, v2);
	vec128 res = vSplat(d, 0);
	res = vAdd(res, vSplat(d, 1));
	res = vAdd(res, vSplat(d, 2));
	res = vAdd(res, vSplat(d, 3));
	return res;
#	endif
#else
	return vec128(v1.x*v2.x + v1.y*v2.y + v1.z*v2.z + v1.w*v2.w);
#endif
}


/*
	Function: vSqrt
		Element wise square root of vector.
*/
F_FORCEINLINE vec128 vSqrt(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_madd(v, vRsq(v), vZero());
#elif defined SIMD_SPU
	return spu_madd(v, vRsq(v), vZero());
#elif defined SIMD_SSE
	return _mm_sqrt_ps(v);
#else
	return vec128(sqrt(v.x), sqrt(v.y), sqrt(v.z), sqrt(v.w));
#endif
}

/*
	Function: vRce
		Element wise reciprocal (1/x) estimate.
*/
F_FORCEINLINE vec128 vRce(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_re(v);
#elif defined SIMD_SPU
	return spu_re(v);
#elif defined SIMD_SSE
	return _mm_rcp_ps(v);
#else
	return vec128(1.0f/v.x, 1.0f/v.y, 1.0f/v.z, 1.0f/v.w);
#endif
}

/*
	Function: vRc
		Element wise reciprocal (1/x).
		Calulated using the reciprocal estimate and performing a one step Newton-Raphson refinement.
*/
F_FORCEINLINE vec128 vRc(vec128 v)
{
#if defined SIMD_ALTIVEC
	vec128 e = vec_re(v); // initial estimate
	vec128 r = vec_madd(vec_nmsub(e, v, vScalar(1.0f)), e, e); // one step of newton-raphson
	vector __bool int not_nan = vec_cmpeq(r, r); // did we get a NaN in the previous step?
	return vec_sel(e, r, not_nan); // use the estimate (-Inf or Inf) instead of NaN
#elif defined SIMD_SPU
	vec128 e = spu_re(v); // initial estimate
	vec128 r = spu_madd(spu_nmsub(e, v, vScalar(1.0f)), e, e); // one step of newton-raphson
	vector unsigned not_nan = spu_cmpeq(r, r); // did we get a NaN in the previous step?
	return spu_sel(e, r, not_nan); // use the estimate (-Inf or Inf) instead of NaN
#elif defined SIMD_SSE
//	TODO: Is this fast or slow?
	return vDiv(vScalar(1.0f), v);
#else
	return vec128(1.0f/v.x, 1.0f/v.y, 1.0f/v.z, 1.0f/v.w);
#endif
}

/*
	Function: vRsqe
		Element wise reciprocal square root (1/sqrt(x)) estimate.
*/
F_FORCEINLINE vec128 vRsqe(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_rsqrte(v);
#elif defined SIMD_SPU
	return spu_rsqrte(v);
#elif defined SIMD_SSE
	return _mm_rsqrt_ps(v);
#else
	return vec128(1.0f/sqrt(v.x), 1.0f/sqrt(v.y), 1.0f/sqrt(v.z), 1.0f/sqrt(v.w));
#endif
}

/*
	Function: vRsq
		Element wise reciprocal square root (1/sqrt(x)).
		Calulated using the reciprocal square root estimate and performing a one step Newton-Raphson refinement.
*/
F_FORCEINLINE vec128 vRsq(vec128 v)
{
#if defined SIMD_ALTIVEC
	vec128 zero = vZero();
	vec128 half = vScalar(0.5f);
	vec128 one =  vScalar(1.0f);
	vec128 e = vec_rsqrte(v); // initial estimate
	vec128 es = vec_madd(e, e, zero);
	vec128 eh = vec_madd(e, half, zero);
	return vec_madd(vec_nmsub(v, es, one), eh, e); // one step newton-raphson
#elif defined SIMD_SPU
	vec128 zero = vZero();
	vec128 half = vScalar(0.5f);
	vec128 one =  vScalar(1.0f);
	vec128 e = spu_rsqrte(v); // initial estimate
	vec128 es = spu_madd(e, e, zero);
	vec128 eh = spu_madd(e, half, zero);
	return spu_madd(spu_nmsub(v, es, one), eh, e); // one step newton-raphson
#elif defined SIMD_SSE
//	TODO: Truly horrible
	return vDiv(vScalar(1.0f), _mm_sqrt_ps(v));
#else
	return vec128(1.0f/sqrt(v.x), 1.0f/sqrt(v.y), 1.0f/sqrt(v.z), 1.0f/sqrt(v.w));
#endif
}

/*
	Function: vMin
		Element wise min of two vectors
*/
F_FORCEINLINE vec128 vMin(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_min(v1, v2);
#elif defined SIMD_SPU
	return spu_sel(v1, v2, spu_cmpgt(v1, v2));
#elif defined SIMD_SSE
	return _mm_min_ps(v1, v2);
#else
	return vec128(
	           FMin(v1.x, v2.x),
	           FMin(v1.y, v2.y),
	           FMin(v1.z, v2.z),
	           FMin(v2.w, v2.w)
	       );
#endif
}

/*
	Function: vMax
		Element wise max of two vectors
*/
F_FORCEINLINE vec128 vMax(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_max(v1, v2);
#elif defined SIMD_SPU
	return spu_sel(v2, v1, spu_cmpgt(v1, v2));
#elif defined SIMD_SSE
	return _mm_max_ps(v1, v2);
#else
	return vec128(
	           FMax(v1.x, v2.x),
	           FMax(v1.y, v2.y),
	           FMax(v1.z, v2.z),
	           FMax(v2.w, v2.w)
	       );
#endif
}

F_FORCEINLINE vec128 vCmpGE(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_cmpge(v1, v2);
#elif defined SIMD_SPU
	return (vector fp32)spu_or(spu_cmpgt(v1, v2), spu_cmpeq(v1, v2));
#elif defined SIMD_SSE
	return _mm_cmpge_ps(v1, v2);
#else
	return vec128(
	           v1.x >= v2.x ? 1.0f : 0.0f,
	           v1.y >= v2.z ? 1.0f : 0.0f,
	           v1.z >= v2.y ? 1.0f : 0.0f,
	           v1.w >= v2.w ? 1.0f : 0.0f
	       );
#endif
}

F_FORCEINLINE vec128 vCmpG(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_cmpgt(v1, v2);
#elif defined SIMD_SPU
	return (vector fp32)spu_cmpgt(v1, v2);
#elif defined SIMD_SSE
	return _mm_cmpgt_ps(v1, v2);
#else
	return vec128(
	           v1.x > v2.x ? 1.0f : 0.0f,
	           v1.y > v2.z ? 1.0f : 0.0f,
	           v1.z > v2.y ? 1.0f : 0.0f,
	           v1.w > v2.w ? 1.0f : 0.0f
	       );
#endif
}

F_FORCEINLINE vec128 vCmpLE(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_cmple(v1, v2);
#elif defined SIMD_SPU
	return (vector fp32)spu_xor(spu_cmpgt(v1, v2), (vector unsigned int)spu_splats((unsigned char)0xff));
#elif defined SIMD_SSE
	return _mm_cmple_ps(v1, v2);
#else
	return vec128(
	           v1.x <= v2.x ? 1.0f : 0.0f,
	           v1.y <= v2.z ? 1.0f : 0.0f,
	           v1.z <= v2.y ? 1.0f : 0.0f,
	           v1.w <= v2.w ? 1.0f : 0.0f
	       );
#endif
}

F_FORCEINLINE vec128 vCmpL(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_cmplt(v1, v2);
#elif defined SIMD_SPU
	return (vector fp32)spu_nor(spu_cmpgt(v1, v2), spu_cmpeq(v1, v2));
#elif defined SIMD_SSE
	return _mm_cmplt_ps(v1, v2);
#else
	return vec128(
	           v1.x < v2.x ? 1.0f : 0.0f,
	           v1.y < v2.z ? 1.0f : 0.0f,
	           v1.z < v2.y ? 1.0f : 0.0f,
	           v1.w < v2.w ? 1.0f : 0.0f
	       );
#endif
}

F_FORCEINLINE vec128 vCmpEQ(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_cmpeq(v1, v2);
#elif defined SIMD_SPU
	return (vector fp32)spu_cmpeq(v1, v2);
#elif defined SIMD_SSE
	return _mm_cmpeq_ps(v1, v2);
#else
	return vec128(
	           v1.x == v2.x ? 1.0f : 0.0f,
	           v1.y == v2.z ? 1.0f : 0.0f,
	           v1.z == v2.y ? 1.0f : 0.0f,
	           v1.w == v2.w ? 1.0f : 0.0f
	       );
#endif
}

F_FORCEINLINE vec128 vRotR(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_perm(v, v, (vector unsigned char) {
		12, 13, 14, 15,
		  0,  1,  2,  3,
		  4,  5,  6,  7,
		  8,  9, 10, 11
	  });
#elif defined SIMD_SPU
	return spu_shuffle(v, v, (vector unsigned char) {
		12, 13, 14, 15,
		  0,  1,  2,  3,
		  4,  5,  6,  7,
		  8,  9, 10, 11
	  });
#elif defined SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 0, 1, 2));
#else
	return vec128(v.w, v.x, v.y, v.z);
#endif
}

F_FORCEINLINE vec128 vRotR2(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_perm(v, v, (vector unsigned char) {
		8,  9, 10, 11,
		 12, 13, 14, 15,
		 0,  1,  2,  3,
		 4,  5,  6,  7
	 });
#elif defined SIMD_SPU
	return spu_shuffle(v, v, (vector unsigned char) {
		8,  9, 10, 11,
		 12, 13, 14, 15,
		 0,  1,  2,  3,
		 4,  5,  6,  7
	 });
#elif defined SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 3, 0, 1));
#else
	return vec128(v.z, v.w, v.x, v.y);
#endif
}

F_FORCEINLINE vec128 vRotL(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_perm(v, v, (vector unsigned char) {
		4,  5,  6,  7,
		 8,  9, 10, 11,
		 12, 13, 14, 15,
		 0,  1,  2,  3
	 });
#elif defined SIMD_SPU
	return spu_shuffle(v, v, (vector unsigned char) {
		4,  5,  6,  7,
		 8,  9, 10, 11,
		 12, 13, 14, 15,
		 0,  1,  2,  3
	 });
#elif defined SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 2, 3, 0));
#else
	return vec128(v.y, v.z, v.w, v.x);
#endif
}

F_FORCEINLINE vec128 vRotL2(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_perm(v, v, (vector unsigned char) {
		8,  9, 10, 11,
		 12, 13, 14, 15,
		 0,  1,  2,  3,
		 4,  5,  6,  7
	 });
#elif defined SIMD_SPU
	return spu_shuffle(v, v, (vector unsigned char) {
		8,  9, 10, 11,
		 12, 13, 14, 15,
		 0,  1,  2,  3,
		 4,  5,  6,  7
	 });
#elif defined SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 3, 0, 1));
#else
	return vec128(v.z, v.w, v.x, v.y);
#endif
}

F_FORCEINLINE vec128 vSplat(vec128 v, uint8 i)
{
#if defined SIMD_ALTIVEC
	switch(i)
	{
		case 0:
			return vec_splat(v, 0);
		case 1:
			return vec_splat(v, 1);
		case 2:
			return vec_splat(v, 2);
	}

	return vec_splat(v, 3);
#elif defined SIMD_SPU
	//return vShuffle1(v, i,i,i,i);
	return spu_splats(spu_extract(v, i));
	/*	switch(i)
		{
		case 0:
			return spu_splats(spu_extract(v, 0));
		case 1:
			return spu_splats(spu_extract(v, 1));
		case 2:
			return spu_splats(spu_extract(v, 2));
		}

		return spu_splats(spu_extract(v, 3));*/
#elif defined SIMD_SSE
	switch(i)
	{
		case 0:
			return _mm_shuffle_ps(v, v, _MM_SHUFFLE(0, 0, 0, 0));
		case 1:
			return _mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 1, 1, 1));
		case 2:
			return _mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 2, 2, 2));
	}

	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3));
#else
	switch(i)
	{
		case 0:
			return vec128(v.x);
		case 1:
			return vec128(v.y);
		case 2:
			return vec128(v.z);
	}

	return vec128(v.w);
#endif
}

// vMergeLow(vLoad(0,1,2,3), vLoad(4,5,6,7)) = (0.000000 4.000000 1.000000 5.000000)
F_FORCEINLINE vec128 vMergeLow(vec128 l, vec128 h)
{
#if defined SIMD_ALTIVEC
	return vec_mergel(l, h);
#elif defined SIMD_SPU
	return spu_shuffle(l, h, (vector unsigned char) {
		8,  9, 10, 11,
		 24, 25, 26, 27,
		 12, 13, 14, 15,
		 28, 29, 30, 31
	 });
#elif defined SIMD_SSE
	return _mm_unpackhi_ps(l, h);
#else
	return vec128(l.z, h.z, l.w, h.w);
#endif
}

// vMergeHigh(vLoad(0,1,2,3), vLoad(4,5,6,7)) = (2.000000 6.000000 3.000000 7.000000)
F_FORCEINLINE vec128 vMergeHigh(vec128 l, vec128 h)
{
#if defined SIMD_ALTIVEC
	return vec_mergeh(l, h);
#elif defined SIMD_SPU
	return spu_shuffle(l, h, (vector unsigned char) {
		0,  1,  2,  3,
		 16, 17, 18, 18,
		 4,  5,  6,  7,
		 20, 21, 22, 23
	 });
#elif defined SIMD_SSE
	return _mm_unpacklo_ps(l, h);
#else
	return vec128(l.x, h.x, l.y, h.y);
#endif
}

F_FORCEINLINE vec128 vMuxLow(vec128 l, vec128 h)
{
#if defined SIMD_ALTIVEC
	return vec_perm(l, h, (vector unsigned char) {
		0,  1,  2,  3,
		 4,  5,  6,  7,
		 16, 17, 18, 18,
		 20, 21, 22, 23
	 });
#elif defined SIMD_SPU
	return spu_shuffle(l, h, (vector unsigned char) {
		0,  1,  2,  3,
		 4,  5,  6,  7,
		 16, 17, 18, 18,
		 20, 21, 22, 23
	 });
#elif defined SIMD_SSE
	return _mm_movelh_ps(l, h);
#else
	return vec128(l.x, l.y, h.x, h.y);
#endif
}

F_FORCEINLINE vec128 vMuxHigh(vec128 l, vec128 h)
{
#if defined SIMD_ALTIVEC
	return vec_perm(l, h, (vector unsigned char) {
		8,  9, 10, 11,
		 12, 13, 14, 15,
		 24, 25, 26, 27,
		 28, 29, 30, 31
	 });
#elif defined SIMD_SPU
	return spu_shuffle(l, h, (vector unsigned char) {
		8,  9, 10, 11,
		 12, 13, 14, 15,
		 24, 25, 26, 27,
		 28, 29, 30, 31
	 });
#elif defined SIMD_SSE
	return _mm_movehl_ps(l, h);
#else
	return vec128(l.z, l.w, h.z, h.w);
#endif
}

F_FORCEINLINE vec128 vSelMsk(vec128 m, vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_sel(v2, v1, (vector unsigned int)m);
#elif defined SIMD_SPU
	return spu_sel(v2, v1, (vector unsigned int)m);
#elif defined SIMD_SSE
	return vOr(vAnd(m, v1), _mm_andnot_ps(m, v2));
#else
	return vec128((m.x_u32 & v1.x_u32) | (~m.x_u32 & v2.x_u32),
	            (m.y_u32 & v1.y_u32) | (~m.y_u32 & v2.y_u32),
	            (m.z_u32 & v1.z_u32) | (~m.z_u32 & v2.z_u32),
	            (m.w_u32 & v1.w_u32) | (~m.w_u32 & v2.w_u32));
#endif
}


F_FORCEINLINE vec128 vMskW(vec128 _v, vec128 _w)
{
	return vSelMsk(vMask(1,1,1,0), _v, _w);
}

F_FORCEINLINE vec128 vOr(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_or(v1, v2);
#elif defined SIMD_SPU
	return spu_or(v1, v2);
#elif defined SIMD_SSE
	return _mm_castsi128_ps(_mm_or_si128(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return vec128(v1.x_u32 | v2.x_u32, v1.y_u32 | v2.y_u32, v1.z_u32 | v2.z_u32, v1.w_u32 | v2.w_u32);
#endif
}

F_FORCEINLINE vec128 vAnd(vec128 v1, vec128 v2)
{
#if defined SIMD_ALTIVEC
	return vec_and(v1, v2);
#elif defined SIMD_SPU
	return spu_and(v1, v2);
#elif defined SIMD_SSE
	return _mm_castsi128_ps(_mm_and_si128(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return vec128(v1.x_u32 & v2.x_u32, v1.y_u32 & v2.y_u32, v1.z_u32 & v2.z_u32, v1.w_u32 & v2.w_u32);
#endif
}

F_FORCEINLINE vec128 vNot(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_xor(v, vScalar_u32(0xffffffff));
#elif defined SIMD_SPU
	return spu_nand(v, v);
#elif defined SIMD_SSE
	return _mm_xor_ps(v, vScalar_u32(0xffffffff));
#else
	return vec128(~v.x_u32, ~v.y_u32, ~v.z_u32, ~v.w_u32);
#endif
}

F_FORCEINLINE vec128 vShiftLeftByte(vec128 v, uint32 nBytes)
{
#if defined SIMD_ALTIVEC
	switch(nBytes)
	{
		case 0:	return vec_sld(v,v, 0);
		case 1:	return vec_sld(v,v, 1);
		case 2:	return vec_sld(v,v, 2);
		default:return vec_sld(v,v, 3);
	}
#elif defined SIMD_SPU
#elif defined SIMD_SSE
	switch(nBytes)
	{
		case 0: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 0));
		case 1: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 1));
		case 2: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 2));
		default: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 3));
	}
#else
	uint32 nBits = nBytes*8;
	return vec128(v.x_u32 << nBits, v.y_u32 << nBits, v.z_u32 << nBits, v.w_u32 << nBits);
#endif
}

F_FORCEINLINE uint32 vExtract_u32(vec128 v, uint8 i)
{
#if defined SIMD_ALTIVEC
	uint32 lU[4];
	vStore_u32(&lU[0], v);
	return lU[i];
	//return vec_extract(v, i);
#elif defined SIMD_SPU
	return spu_extract((vector unsigned int)v, i);
#elif defined SIMD_SSE
	switch(i)
	{
		case 0: return _mm_cvtsi128_si32(_mm_shuffle_epi32((__m128i&)v, _MM_SHUFFLE(0,0,0,0)));
		case 1: return _mm_cvtsi128_si32(_mm_shuffle_epi32((__m128i&)v, _MM_SHUFFLE(0,0,0,1)));
		case 2: return _mm_cvtsi128_si32(_mm_shuffle_epi32((__m128i&)v, _MM_SHUFFLE(0,0,0,2)));
		default: return _mm_cvtsi128_si32(_mm_shuffle_epi32((__m128i&)v, _MM_SHUFFLE(0,0,0,3)));
	}
#else
	uint32 lU[4];
	vStore_u32(&lU[0], v);
	return lU[i];
#endif
}


F_FORCEINLINE fp32 vExtract(vec128 v, uint8 i)
{
#if defined SIMD_ALTIVEC
	fp32 lF[4];
	vStore(&lF[0], v);
	return lF[i];
//	return vec_extract(v, i);
#elif defined SIMD_SPU
	return spu_extract(v, i);
#elif defined SIMD_SSE
	switch(i)
	{
		case 0:	return _mm_cvtss_f32(v);
		case 1:	return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(0,0,0,1)));
		case 2:	return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(0,0,0,2)));
		default: return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(0,0,0,3)));
	}
#else
	fp32 lF[4];
	vStore(&lF[0], v);
	return lF[i];
#endif
}

F_FORCEINLINE vec128 vConv_floats32(vec128 v)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_cts(v, 0);
#elif defined SIMD_SPU
	return (vector fp32)spu_convts(v, 0);
#elif defined SIMD_SSE
	return _mm_castsi128_ps(_mm_cvtps_epi32(v));
#else
	return v;
#endif
}

F_FORCEINLINE vec128 vConv_floatu32(vec128 v)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_ctu(v, 0);
#elif defined SIMD_SPU
	return (vector fp32)spu_convtu(v, 0);
#elif defined SIMD_SSE
	return _mm_castsi128_ps(_mm_cvttps_epi32(vMax(v, vScalar(0.0f))));
#else
	return v;
#endif
}

F_FORCEINLINE vec128 vConv_s32float(vec128 v)
{
#if defined SIMD_ALTIVEC
	return vec_ctf((vector unsigned int)v, 0);
#elif defined SIMD_SPU
	return spu_convtf((vector unsigned int)v, 0);
#elif defined SIMD_SSE
	return _mm_cvtepi32_ps(_mm_castps_si128(v));
#else
	return v;
#endif
}

/*
F_FORCEINLINE vec128 vConvfloats32(vec128 v)
{
#if defined SIMD_ALTIVEC
#elif defined SIMD_SPU
#elif defined SIMD_SSE
#else
#endif
}


F_FORCEINLINE vec128 vConvfloats32(vec128 v)
{
#if defined SIMD_ALTIVEC
#elif defined SIMD_SPU
#elif defined SIMD_SSE
#else
#endif
}

F_FORCEINLINE vec128 vConvfloats32(vec128 v)
{
#if defined SIMD_ALTIVEC
#elif defined SIMD_SPU
#elif defined SIMD_SSE
#else
#endif
}
*/



F_FORCEINLINE vec128 vInf()
{
#if defined SIMD_ALTIVEC
	return vScalar(F_FP32_INF);
#elif defined SIMD_SPU
	return vScalar(F_FP32_INF);
#elif defined SIMD_SSE
	return vScalar(F_FP32_INF);
#else
	return vec128(F_FP32_INF);
#endif
}

F_FORCEINLINE vec128 vNInf()
{
#if defined SIMD_ALTIVEC
	return vScalar(F_FP32_NINF);
#elif defined SIMD_SPU
	return vScalar(F_FP32_NINF);
#elif defined SIMD_SSE
	return vScalar(F_FP32_NINF);
#else
	return vec128(F_FP32_NINF);
#endif
}

F_FORCEINLINE vec128 vZero()
{
#if defined SIMD_ALTIVEC
	return (vec128) {0.0f, 0.0f, 0.0f, 0.0f};
#elif defined SIMD_SPU
	return (vec128) {0.0f, 0.0f, 0.0f, 0.0f};
#elif defined SIMD_SSE
	return  _mm_setzero_ps();
#else
	return vec128(0.0f);
#endif
}

F_FORCEINLINE vec128 vScalar(fp32 f)
{
#if defined SIMD_ALTIVEC
	return (vec128) {f, f, f, f};
#elif defined SIMD_SPU
	return spu_splats(f);
#elif defined SIMD_SSE
	return _mm_set1_ps(f);
#else
	return vec128(f);
#endif
}

F_FORCEINLINE vec128 vScalar_u32(uint32 u)
{
#if defined SIMD_ALTIVEC
	return (vec128)((vector unsigned int) {u, u, u, u});
#elif defined SIMD_SPU
	return (vec128)spu_splats(u);
#elif defined SIMD_SSE
	const uint32 F_ALIGN(16) p[4] = {u, u, u, u};
	return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#else
	return vec128(u);
#endif
}

F_FORCEINLINE vec128 vLoad(fp32 x, fp32 y, fp32 z, fp32 w)
{
#if defined SIMD_ALTIVEC
	return (vec128) {x, y, z, w};
#elif defined SIMD_SPU
	return (vec128) {x, y, z, w};
#elif defined SIMD_SSE
	const fp32 F_ALIGN(16) p[4] = {x,y,z,w};
	return _mm_load_ps(p);
#else
	return vec128(x, y, z, w);
#endif
}

F_FORCEINLINE vec128 vLoad_u32(uint32 x, uint32 y, uint32 z, uint32 w)
{
#if defined SIMD_ALTIVEC
	return (vec128)((vector unsigned int) {x, y, z, w});
#elif defined SIMD_SPU
	return (vec128)((vector unsigned int) {x, y, z, w});
#elif defined SIMD_SSE
	const uint32 F_ALIGN(16) p[4] = {x,y,z,w};
	return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#else
	return vec128(x, y, z, w);
#endif
}

F_FORCEINLINE vec128 vLoad(fp32* p)
{
#if defined SIMD_ALTIVEC
	return vec_ld(0, p);
#elif defined SIMD_SPU
	vector fp32 r = *(vector fp32*) p;
	return r;
#elif defined SIMD_SSE
	return _mm_load_ps(p);
#else
	return vec128(p[0], p[1], p[2], p[3]);
#endif
}

F_FORCEINLINE vec128 vLoad_u32(uint32* p)
{
#if defined SIMD_ALTIVEC
	return (vector fp32)vec_ld(0, p);
#elif defined SIMD_SPU
	vector unsigned int r = *(vector unsigned int*) p;
	return (vector fp32)r;
#elif defined SIMD_SSE
	return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#else
	return vec128(p[0], p[1], p[2], p[3]);
#endif
}

F_FORCEINLINE void vStore(fp32* p, vec128 v)
{
#if defined SIMD_ALTIVEC
	vec_st(v, 0, p);
#elif defined SIMD_SPU
	fp32* pv = (fp32*)&v;
	p[0] = pv[0];
	p[1] = pv[1];
	p[2] = pv[2];
	p[3] = pv[3];
#elif defined SIMD_SSE
	_mm_store_ps(p, v);
#else
	p[0] = v.x; p[1] = v.y; p[2] = v.z; p[3] = v.w;
#endif
}

F_FORCEINLINE void vStore_u32(uint32* p, vec128 v)
{
#if defined SIMD_ALTIVEC
	vec_st((vector unsigned int)v, 0, p);
#elif defined SIMD_SPU
	unsigned int* pv = (unsigned int*)&v;
	p[0] = pv[0];
	p[1] = pv[1];
	p[2] = pv[2];
	p[3] = pv[3];
#elif defined SIMD_SSE
	_mm_store_si128((__m128i*)p, (__m128i&)v);
#else
	p[0] = v.x_u32; p[1] = v.y_u32; p[2] = v.z_u32; p[3] = v.w_u32;
#endif
}
