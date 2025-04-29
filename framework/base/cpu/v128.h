/*
 *	Copyright (c) 2009 Joel de Vahl
 *	              2009 Marcus Ålind
 *	see LICENSE file for more info
 */

#pragma once

#include <framework/base/base.h>
#include <framework/base/math/math.h>

#if defined F_CPU_SIMD_EMULATED
#	undef F_CPU_SIMD_SSE
#endif

// ----------------------------------------------------------------
// Intel SSE
#if defined F_CPU_SIMD_SSE
#	define _INC_CRTDEFS
#	include <xmmintrin.h>
#	if F_CPU_SIMD_SSE >= 2
#		include <emmintrin.h>
#	endif
#	if F_CPU_SIMD_SSE >= 3
#		include <pmmintrin.h>
#	endif
#	if F_CPU_SIMD_SSE >= 4
#		include <smmintrin.h>
#	endif

	typedef __m128 v128;

// ----------------------------------------------------------------
// C emulation for non-supported architectures
#else
	typedef union
	{
		fp32	f32[4];
		int32	i32[4];
	} v128;

	F_INLINE v128 v128_Construct(fp32 f)								{ v128 v; v.f32[0]=f; v.f32[1]=f; v.f32[2]=f; v.f32[3]=f; return v; }
	F_INLINE v128 v128_Construct(fp32 x, fp32 y, fp32 z, fp32 w)		{ v128 v; v.f32[0]=x; v.f32[1]=y; v.f32[2]=z; v.f32[3]=w; return v; }
	F_INLINE v128 v128_Construct(int32 i)								{ v128 v; v.i32[0]=i; v.i32[1]=i; v.i32[2]=i; v.i32[3]=i; return v; }
	F_INLINE v128 v128_Construct(int32 x, int32 y, int32 z, int32 w)	{ v128 v; v.i32[0]=x; v.i32[1]=y; v.i32[2]=z; v.i32[3]=w; return v; }
#endif

/*-----------------------------------------------------------------*\
 | ARITHMETIC OPERATION
\*-----------------------------------------------------------------*/

// These functions has variants for different types stored in v128
F_INLINE v128 v128_Add				(v128 v1, v128 v2);
F_INLINE v128 v128_Add_i32			(v128 v1, v128 v2);
F_INLINE v128 v128_Sub				(v128 v1, v128 v2);
F_INLINE v128 v128_Sub_i32			(v128 v1, v128 v2);
F_INLINE v128 v128_Mul				(v128 v1, v128 v2);
F_INLINE v128 v128_Mul_i32			(v128 v1, v128 v2); // SSE4 required

// These functions are defined for v128 as 4x fp32 only
F_INLINE v128 v128_Div				(v128 v1, v128 v2);
F_INLINE v128 v128_MAdd				(v128 v1, v128 v2, v128 v3);
F_INLINE v128 v128_Dot3				(v128 v1, v128 v2);
F_INLINE v128 v128_Dot4				(v128 v1, v128 v2);
F_INLINE v128 v128_Rcp				(v128 v);
F_INLINE v128 v128_RcpEst			(v128 v);
F_INLINE v128 v128_Sqrt				(v128 v);
F_INLINE v128 v128_RSqrt			(v128 v);
F_INLINE v128 v128_RSqrtEst			(v128 v);
F_INLINE v128 v128_Abs				(v128 v);
F_INLINE v128 v128_Min				(v128 v1, v128 v2);
F_INLINE v128 v128_Max				(v128 v1, v128 v2);

/*-----------------------------------------------------------------*\
 | COMPARSION OPERATIONS
\*-----------------------------------------------------------------*/

F_INLINE v128 v128_CmpGE			(v128 v1, v128 v2);
F_INLINE v128 v128_CmpGE_i32		(v128 v1, v128 v2); // NOT YET IMPLEMENTED
F_INLINE v128 v128_CmpG				(v128 v1, v128 v2);
F_INLINE v128 v128_CmpG_i32			(v128 v1, v128 v2); // NOT YET IMPLEMENTED
F_INLINE v128 v128_CmpLE			(v128 v1, v128 v2);
F_INLINE v128 v128_CmpLE_i32		(v128 v1, v128 v2); // NOT YET IMPLEMENTED
F_INLINE v128 v128_CmpL				(v128 v1, v128 v2);
F_INLINE v128 v128_CmpL_i32			(v128 v1, v128 v2); // NOT YET IMPLEMENTED
F_INLINE v128 v128_CmpEQ			(v128 v1, v128 v2);
F_INLINE v128 v128_CmpEQ_i32		(v128 v1, v128 v2); // NOT YET IMPLEMENTED

/*-----------------------------------------------------------------*\
 | BIT AND BYTE TWIDDLING
\*-----------------------------------------------------------------*/

// Agnostic to the type stored in v128
F_INLINE v128 v128_RotR				(v128 v);
F_INLINE v128 v128_RotR2			(v128 v);
F_INLINE v128 v128_RotL				(v128 v);
F_INLINE v128 v128_RotL2			(v128 v);
F_INLINE v128 v128_Splat			(v128 v, uint8 i);
F_INLINE v128 v128_MuxLow			(v128 l, v128 h);
F_INLINE v128 v128_MuxHigh			(v128 l, v128 h);
F_INLINE v128 v128_MergeLow			(v128 l, v128 h);
F_INLINE v128 v128_MergeHigh		(v128 l, v128 h);
F_INLINE v128 v128_Or				(v128 v1, v128 v2);
F_INLINE v128 v128_And				(v128 v1, v128 v2);
F_INLINE v128 v128_Not				(v128 v);
F_INLINE v128 v128_ShiftLeftByte	(v128 v, uint32 nBytes);

F_INLINE v128 v128_SelMsk			(v128 m, v128 v1, v128 v2);
F_INLINE v128 v128_MskW				(v128 _v, v128 _w);

F_INLINE uint32 v128_Pack_int8		(v128 v);
F_INLINE uint32 v128_Pack_uint8		(v128 v);

/*-----------------------------------------------------------------*\
 | CONVERT, EXTRACT, LOAD AND STORE
\*-----------------------------------------------------------------*/

F_INLINE fp32 v128_Extract			(v128 v, uint8 i);
F_INLINE int32 v128_Extract_i32		(v128 v, uint8 i);

F_INLINE v128 v128_Conv_i32tof32	(v128 v);
F_INLINE v128 v128_Conv_f32toi32	(v128 v);

F_INLINE v128 v128_Inf				();
F_INLINE v128 v128_NegInf			();
F_INLINE v128 v128_Zero				();
F_INLINE v128 v128_Scalar			(fp32 f);
F_INLINE v128 v128_Scalar_i32		(int32 i);
F_INLINE v128 v128_Load				(fp32 x, fp32 y, fp32 z, fp32 w);
F_INLINE v128 v128_Load_i32			(int32 x, int32 y, int32 z, int32 w);
F_INLINE v128 v128_Load				(const fp32* p);
F_INLINE v128 v128_Load_i32			(const int32* p);
F_INLINE void v128_Store			(v128 v, fp32* p);
F_INLINE void v128_Store_i32		(v128 v, int32* p);




/*-----------------------------------------------------------------*\
 | IMPLEMENTATION
\*-----------------------------------------------------------------*/

// v128_Shuffle1
#define v128_Shuffle1(v, _i0, _i1, _i2, _i3) \
		v128_Shuffle2(v, v, _i0, _i1, _i2, _i3)

// v128_Shuffle2
#if defined F_CPU_SIMD_SSE
	#define v128_Shuffle2(v1, v2, _i0, _i1, _i2, _i3) \
		_mm_shuffle_ps(v1, v2, _MM_SHUFFLE(_i3, _i2, _i1, _i0))
#else
	inline v128 v128_Shuffle2(v128 v1, v128 v2, uint8 _i0, uint8 _i1, uint8 _i2, uint8 _i3)
	{
		return v128_Construct(*(&v1.i32[0]+_i0), *(&v1.i32[0]+_i1), *(&v2.i32[0]+_i2), *(&v2.i32[0]+_i3));
	}
#endif

// vMask
#define vMask(x, y, z, w) v128_Load_i32(x * 0xFFFFFFFF, y * 0xFFFFFFFF, z * 0xFFFFFFFF, w * 0xFFFFFFFF)


/*
	Function: v128_Add
		Element wise addition of two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		The two vectors added together.
*/
F_INLINE v128 v128_Add(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_add_ps(v1, v2);
#else
	return v128_Construct(v1.f32[0]+v2.f32[0], v1.f32[1]+v2.f32[1], v1.f32[2]+v2.f32[2], v1.f32[3]+v2.f32[3]);
#endif
}

F_INLINE v128 v128_Add_i32(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return v128_Construct(v1.i32[0]+v2.i32[0], v1.i32[1]+v2.i32[1], v1.i32[2]+v2.i32[2], v1.i32[3]+v2.i32[3]);
#endif
}

/*
	Function: v128_Sub
		Element wise subtraction of two vectors.
*/
F_INLINE v128 v128_Sub(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_sub_ps(v1, v2);
#else
	return v128_Construct(v1.f32[0]-v2.f32[0], v1.f32[1]-v2.f32[1], v1.f32[2]-v2.f32[2], v1.f32[3]-v2.f32[3]);
#endif
}

F_INLINE v128 v128_Sub_i32(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_sub_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return v128_Construct(v1.i32[0]-v2.i32[0], v1.i32[1]-v2.i32[1], v1.i32[2]-v2.i32[2], v1.i32[3]-v2.i32[3]);
#endif
}

/*
	Function: v128_Mul
		Element wise multiplication of two vectors.
*/
F_INLINE v128 v128_Mul(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_mul_ps(v1, v2);
#else
	return v128_Construct(v1.f32[0]*v2.f32[0], v1.f32[1]*v2.f32[1], v1.f32[2]*v2.f32[2], v1.f32[3]*v2.f32[3]);
#endif
}

F_INLINE v128 v128_Mul_i32(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
#	if F_CPU_SIMD_SSE >= 4
	return _mm_castsi128_ps(_mm_mullo_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#	else
	F_BREAKPOINT; return v1; // Integer vector multiplication requires SSE4
#	endif
#else
	return v128_Construct(v1.i32[0]*v2.i32[0], v1.i32[1]*v2.i32[1], v1.i32[2]*v2.i32[2], v1.i32[3]*v2.i32[3]);
#endif
}

/*
	Function: v128_Div
		Element wise division of two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		The first vector divided by the second.
*/
F_INLINE v128 v128_Div(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_div_ps(v1, v2);
#else
	return v128_Construct(v1.f32[0]/v2.f32[0], v1.f32[1]/v2.f32[1], v1.f32[2]/v2.f32[2], v1.f32[3]/v2.f32[3]);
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
F_INLINE v128 v128_MAdd(v128 v1, v128 v2, v128 v3)
{
#if defined F_CPU_SIMD_SSE
	return _mm_add_ps(_mm_mul_ps(v1, v2), v3);
#else
	return v128_Construct(v1.f32[0]*v2.f32[0]+v3.f32[0], v1.f32[1]*v2.f32[1]+v3.f32[1], v1.f32[2]*v2.f32[2]+v3.f32[2], v1.f32[3]*v2.f32[3]+v3.f32[3]);
#endif
}

/*
	Function: v128_Dot3
		3 element dot product (scalar product) between two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		Vector containing the dot product in all fields.
*/
F_INLINE v128 v128_Dot3(v128 v1, v128 v2)
{
//	TODO: Clean this function up
#if defined F_CPU_SIMD_SSE
#	if F_CPU_SIMD_SSE >= 4
	return _mm_dp_ps(v1, v2, 0x7F);
#	else
	const v128 d = v128_Mul(v1, v2);
	v128 res = v128_Splat(d, 0);
	res = v128_Add(res, v128_Splat(d, 1));
	res = v128_Add(res, v128_Splat(d, 2));
	return res;
#	endif
#else
	return v128_Construct(v1.f32[0]*v2.f32[0] + v1.f32[1]*v2.f32[1] + v1.f32[2]*v2.f32[2]);
#endif
}

/*
	Function: v128_Dot4
		4 element dot product (scalar product) between two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		Vector containing the dot product in all fields.
*/
F_INLINE v128 v128_Dot4(v128 v1, v128 v2)
{
//	TODO: Clean this function up
#if defined F_CPU_SIMD_SSE
#	if F_CPU_SIMD_SSE >= 4
	return _mm_dp_ps(v1, v2, 0xFF);
#	else
	const v128 d = v128_Mul(v1, v2);
	v128 res = v128_Splat(d, 0);
	res = v128_Add(res, v128_Splat(d, 1));
	res = v128_Add(res, v128_Splat(d, 2));
	res = v128_Add(res, v128_Splat(d, 3));
	return res;
#	endif
#else
	return v128_Construct(v1.f32[0]*v2.f32[0] + v1.f32[1]*v2.f32[1] + v1.f32[2]*v2.f32[2] + v1.f32[3]*v2.f32[3]);
#endif
}

/*
	Function: v128_Rcp
		Element wise reciprocal (1/x).
		Calulated using the reciprocal estimate and performing a one step Newton-Raphson refinement.
*/
F_INLINE v128 v128_Rcp(v128 v)
{
#if defined F_CPU_SIMD_SSE
	//	TODO: Is this fast or slow?
	return v128_Div(v128_Scalar(1.0f), v);
#else
	return v128_Construct(1.0f / v.f32[0], 1.0f / v.f32[1], 1.0f / v.f32[2], 1.0f / v.f32[3]);
#endif
}

/*
	Function: v128_RcpEst
		Element wise reciprocal (1/x) estimate.
*/
F_INLINE v128 v128_RcpEst(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_rcp_ps(v);
#else
	return v128_Construct(1.0f / v.f32[0], 1.0f / v.f32[1], 1.0f / v.f32[2], 1.0f / v.f32[3]);
#endif
}

/*
	Function: v128_Sqrt
		Element wise square root of vector.
*/
F_INLINE v128 v128_Sqrt(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_sqrt_ps(v);
#else
	return v128_Construct(FMath::Sqrt(v.f32[0]), FMath::Sqrt(v.f32[1]), FMath::Sqrt(v.f32[2]), FMath::Sqrt(v.f32[3]));
#endif
}

/*
	Function: v128_RSqrt
		Element wise reciprocal square root (1/FSquareRoot(x)).
		Calulated using the reciprocal square root estimate and performing a one step Newton-Raphson refinement.
*/
F_INLINE v128 v128_RSqrt(v128 v)
{
#if defined F_CPU_SIMD_SSE
//	TODO: Truly horrible
	return v128_Div(v128_Scalar(1.0f), _mm_sqrt_ps(v));
#else
	return v128_Construct(FMath::SqrtRcp(v.f32[0]), FMath::SqrtRcp(v.f32[1]), FMath::SqrtRcp(v.f32[2]), FMath::SqrtRcp(v.f32[3]));
#endif
}

/*
	Function: v128_RSqrtEst
		Element wise reciprocal square root (1/FSquareRoot(x)) estimate.
*/
F_INLINE v128 v128_RSqrtEst(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_rsqrt_ps(v);
#else
	return v128_Construct(FMath::SqrtRcp(v.f32[0]), FMath::SqrtRcp(v.f32[1]), FMath::SqrtRcp(v.f32[2]), FMath::SqrtRcp(v.f32[3]));
#endif
}

/*
	Function: v128_Abs
		Element wise absolute value
*/
F_INLINE v128 v128_Abs(v128 v)
{
#if defined F_CPU_SIMD_SSE
	const __m128 Mask = _mm_set1_ps(-0.0f);
	return _mm_andnot_ps(Mask, v);
#else
	return v128_Construct(FMath::Abs(v.f32[0]), FMath::Abs(v.f32[1]), FMath::Abs(v.f32[2]), FMath::Abs(v.f32[3]));
#endif
}

/*
	Function: v128_Min
		Element wise min of two vectors
*/
F_INLINE v128 v128_Min(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_min_ps(v1, v2);
#else
	return v128_Construct(
		FMin(v1.f32[0], v2.f32[0]),
		FMin(v1.f32[1], v2.f32[1]),
		FMin(v1.f32[2], v2.f32[2]),
		FMin(v1.f32[3], v2.f32[3])
	);
#endif
}

/*
	Function: v128_Max
		Element wise max of two vectors
*/
F_INLINE v128 v128_Max(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_max_ps(v1, v2);
#else
	return v128_Construct(
		FMax(v1.f32[0], v2.f32[0]),
		FMax(v1.f32[1], v2.f32[1]),
		FMax(v1.f32[2], v2.f32[2]),
		FMax(v1.f32[3], v2.f32[3])
	);
#endif
}

F_INLINE v128 v128_CmpGE(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_cmpge_ps(v1, v2);
#else
	return v128_Construct(
		v1.f32[0] >= v2.f32[0] ? ~0 : 0,
		v1.f32[1] >= v2.f32[1] ? ~0 : 0,
		v1.f32[2] >= v2.f32[2] ? ~0 : 0,
		v1.f32[3] >= v2.f32[3] ? ~0 : 0
	);
#endif
}

F_INLINE v128 v128_CmpG(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_cmpgt_ps(v1, v2);
#else
	return v128_Construct(
		v1.f32[0] > v2.f32[0] ? ~0 : 0,
		v1.f32[1] > v2.f32[1] ? ~0 : 0,
		v1.f32[2] > v2.f32[2] ? ~0 : 0,
		v1.f32[3] > v2.f32[3] ? ~0 : 0
	);
#endif
}

F_INLINE v128 v128_CmpLE(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_cmple_ps(v1, v2);
#else
	return v128_Construct(
		v1.f32[0] <= v2.f32[0] ? ~0 : 0,
		v1.f32[1] <= v2.f32[1] ? ~0 : 0,
		v1.f32[2] <= v2.f32[2] ? ~0 : 0,
		v1.f32[3] <= v2.f32[3] ? ~0 : 0
	);
#endif
}

F_INLINE v128 v128_CmpL(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_cmplt_ps(v1, v2);
#else
	return v128_Construct(
		v1.f32[0] < v2.f32[0] ? ~0 : 0,
		v1.f32[1] < v2.f32[1] ? ~0 : 0,
		v1.f32[2] < v2.f32[2] ? ~0 : 0,
		v1.f32[3] < v2.f32[3] ? ~0 : 0
	);
#endif
}

F_INLINE v128 v128_CmpEQ(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_cmpeq_ps(v1, v2);
#else
	return v128_Construct(
		v1.f32[0] == v2.f32[0] ? ~0 : 0,
		v1.f32[1] == v2.f32[1] ? ~0 : 0,
		v1.f32[2] == v2.f32[2] ? ~0 : 0,
		v1.f32[3] == v2.f32[3] ? ~0 : 0
	);
#endif
}

F_INLINE v128 v128_RotR(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 1, 0, 3));
#else
	return v128_Construct(v.f32[3], v.f32[0], v.f32[1], v.f32[2]);
#endif
}

F_INLINE v128 v128_RotR2(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 0, 3, 2));
#else
	return v128_Construct(v.f32[2], v.f32[3], v.f32[0], v.f32[1]);
#endif
}

F_INLINE v128 v128_RotL(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(0, 3, 2, 1));
#else
	return v128_Construct(v.f32[1], v.f32[2], v.f32[3], v.f32[0]);
#endif
}

F_INLINE v128 v128_RotL2(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 0, 3, 2));
#else
	return v128_Construct(v.f32[2], v.f32[3], v.f32[0], v.f32[1]);
#endif
}

F_INLINE v128 v128_Splat(v128 v, uint8 i)
{
#if defined F_CPU_SIMD_SSE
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
			return v128_Construct(v.f32[0]);
		case 1:
			return v128_Construct(v.f32[1]);
		case 2:
			return v128_Construct(v.f32[2]);
	}

	return v128_Construct(v.f32[3]);
#endif
}

// v128_MergeLow(v128_Load(0,1,2,3), v128_Load(4,5,6,7)) = (0.000000 4.000000 1.000000 5.000000)
F_INLINE v128 v128_MergeLow(v128 l, v128 h)
{
#if defined F_CPU_SIMD_SSE
	return _mm_unpacklo_ps(l, h);
#else
	return v128_Construct(l.f32[0], h.f32[0], l.f32[1], h.f32[1]);
#endif
}

// v128_MergeHigh(v128_Load(0,1,2,3), v128_Load(4,5,6,7)) = (2.000000 6.000000 3.000000 7.000000)
F_INLINE v128 v128_MergeHigh(v128 l, v128 h)
{
#if defined F_CPU_SIMD_SSE
	return _mm_unpackhi_ps(l, h);
#else
	return v128_Construct(l.f32[2], h.f32[2], l.f32[3], h.f32[3]);
#endif
}

F_INLINE v128 v128_MuxLow(v128 l, v128 h)
{
#if defined F_CPU_SIMD_SSE
	return _mm_movelh_ps(l, h);
#else
	return v128_Construct(l.f32[0], l.f32[1], h.f32[0], h.f32[1]);
#endif
}

F_INLINE v128 v128_MuxHigh(v128 l, v128 h)
{
#if defined F_CPU_SIMD_SSE
	return _mm_movehl_ps(h, l);
#else
	return v128_Construct(l.f32[2], l.f32[3], h.f32[2], h.f32[3]);
#endif
}

F_INLINE v128 v128_SelMsk(v128 m, v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return v128_Or(v128_And(m, v1), _mm_andnot_ps(m, v2));
#else
	return v128_Construct((m.i32[0] & v1.i32[0]) | (~m.i32[0] & v2.i32[0]),
	            (m.i32[1] & v1.i32[1]) | (~m.i32[1] & v2.i32[1]),
	            (m.i32[2] & v1.i32[2]) | (~m.i32[2] & v2.i32[2]),
	            (m.i32[3] & v1.i32[3]) | (~m.i32[3] & v2.i32[3]));
#endif
}

F_INLINE v128 v128_MskW(v128 _v, v128 _w)
{
	return v128_SelMsk(vMask(1,1,1,0), _v, _w);
}

// ----------------------------------------------------------------
// Function:	v128_Pack_int8
// Description: Pack 4 floats to a single uint32 (4 uint8) using truncation and signed saturation
// ----------------------------------------------------------------
F_INLINE uint32 v128_Pack_int8(v128 v) {
#if defined F_CPU_SIMD_SSE
	__m128i iv;
	iv = _mm_cvttps_epi32(v);
	iv = _mm_packs_epi32(iv, iv);
	iv = _mm_packs_epi16(iv, iv);
	return _mm_cvtsi128_si32(iv);
#else
	fp32 F_ALIGN(16) p[4];
	v128_Store(v, p);

	uint32 Packed = 0;
	Packed |= uint8(FClamp(p[0], -128.0f, 127.0f));
	Packed |= uint8(FClamp(p[1], -128.0f, 127.0f)) << 8;
	Packed |= uint8(FClamp(p[2], -128.0f, 127.0f)) << 16;
	Packed |= uint8(FClamp(p[3], -128.0f, 127.0f)) << 24;

	return Packed;
#endif
}

// ----------------------------------------------------------------
// Function:	v128_Pack_uint8
// Description: Pack 4 floats to a single uint32 (4 uint8) using truncation and unsigned saturation
// ----------------------------------------------------------------
F_INLINE uint32 v128_Pack_uint8(v128 v) {
#if defined F_CPU_SIMD_SSE
	__m128i iv;
	iv = _mm_cvttps_epi32(v);
	iv = _mm_packus_epi32(iv, iv);
	iv = _mm_packus_epi16(iv, iv);
	return _mm_cvtsi128_si32(iv);
#else
	fp32 F_ALIGN(16) p[4];
	v128_Store(v, p);

	uint32 Packed = 0;
	Packed |= uint8(FClamp(p[0], 0.0f, 255.0f));
	Packed |= uint8(FClamp(p[1], 0.0f, 255.0f)) << 8;
	Packed |= uint8(FClamp(p[2], 0.0f, 255.0f)) << 16;
	Packed |= uint8(FClamp(p[3], 0.0f, 255.0f)) << 24;

	return Packed;
#endif
}

F_INLINE v128 v128_Or(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_or_si128(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return v128_Construct(v1.i32[0] | v2.i32[0], v1.i32[1] | v2.i32[1], v1.i32[2] | v2.i32[2], v1.i32[3] | v2.i32[3]);
#endif
}

F_INLINE v128 v128_And(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_and_si128(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#else
	return v128_Construct(v1.i32[0] & v2.i32[0], v1.i32[1] & v2.i32[1], v1.i32[2] & v2.i32[2], v1.i32[3] & v2.i32[3]);
#endif
}

F_INLINE v128 v128_Not(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_xor_ps(v, v128_Scalar_i32(0xFFFFFFFF));
#else
	return v128_Construct(~v.i32[0], ~v.i32[1], ~v.i32[2], ~v.i32[3]);
#endif
}

F_INLINE v128 v128_ShiftLeftByte(v128 v, uint32 nBytes)
{
#if defined F_CPU_SIMD_SSE
	switch(nBytes)
	{
		case 0: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 0));
		case 1: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 1));
		case 2: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 2));
		default: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v), 3));
	}
#else
	uint32 nBits = nBytes*8;
	return v128_Construct(v.i32[0] << nBits, v.i32[1] << nBits, v.i32[2] << nBits, v.i32[3] << nBits);
#endif
}

F_INLINE int32 v128_Extract_i32(v128 v, uint8 i)
{
#if defined F_CPU_SIMD_SSE
	switch(i)
	{
		case 0: return _mm_cvtsi128_si32((__m128i&)v);
		case 1: return _mm_cvtsi128_si32(_mm_shuffle_epi32((__m128i&)v, _MM_SHUFFLE(0,0,0,1)));
		case 2: return _mm_cvtsi128_si32(_mm_shuffle_epi32((__m128i&)v, _MM_SHUFFLE(0,0,0,2)));
		default: return _mm_cvtsi128_si32(_mm_shuffle_epi32((__m128i&)v, _MM_SHUFFLE(0,0,0,3)));
	}
#else
	int32 lU[4];
	v128_Store_i32(v, &lU[0]);
	return lU[i];
#endif
}


F_INLINE fp32 v128_Extract(v128 v, uint8 i)
{
#if defined F_CPU_SIMD_SSE
	switch(i)
	{
		case 0:	return _mm_cvtss_f32(v);
		case 1:	return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(0,0,0,1)));
		case 2:	return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(0,0,0,2)));
		default: return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(0,0,0,3)));
	}
#else
	fp32 lF[4];
	v128_Store(v, &lF[0]);
	return lF[i];
#endif
}

// ----------------------------------------------------------------
// Function:	v128_Conv_f32toi32
// Description: Convert 4 float32 to 4 int32 using truncation
// ----------------------------------------------------------------
F_INLINE v128 v128_Conv_f32toi32(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_cvttps_epi32(v));
#else
	for (int i = 0; i < 4; i++)
		v.i32[i] = int32(v.f32[i]);
	return v;
#endif
}

// ----------------------------------------------------------------
// Function:	v128_Conv_f32toi32
// Description: Convert 4 int32 to 4 float32
// ----------------------------------------------------------------
F_INLINE v128 v128_Conv_i32tof32(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_cvtepi32_ps(_mm_castps_si128(v));
#else
	for (int i = 0; i < 4; i++)
		v.f32[i] = fp32(v.i32[i]);
	return v;
#endif
}

F_INLINE v128 v128_Inf()
{
	return v128_Scalar(F_FP32_INF);
}

F_INLINE v128 v128_NegInf()
{
	return v128_Scalar(F_FP32_NINF);
}

F_INLINE v128 v128_Zero()
{
#if defined F_CPU_SIMD_SSE
	return  _mm_setzero_ps();
#else
	return v128_Construct(0.0f);
#endif
}

F_INLINE v128 v128_Scalar(fp32 f)
{
#if defined F_CPU_SIMD_SSE
	return _mm_set1_ps(f);
#else
	return v128_Construct(f);
#endif
}

F_INLINE v128 v128_Scalar_i32(int32 i)
{
#if defined F_CPU_SIMD_SSE
	const int32 F_ALIGN(16) p[4] = {i, i, i, i};
	return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#else
	return v128_Construct(i);
#endif
}

F_INLINE v128 v128_Load(fp32 x, fp32 y, fp32 z, fp32 w)
{
#if defined F_CPU_SIMD_SSE
	return _mm_setr_ps(x, y, z, w);
#else
	return v128_Construct(x, y, z, w);
#endif
}

F_INLINE v128 v128_Load_i32(int32 x, int32 y, int32 z, int32 w)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_setr_epi32(x, y, z, w));
#else
	return v128_Construct(x, y, z, w);
#endif
}

F_INLINE v128 v128_Load(const fp32* p)
{
#if defined F_CPU_SIMD_SSE
	return _mm_load_ps(p);
#else
	return v128_Construct(p[0], p[1], p[2], p[3]);
#endif
}

F_INLINE v128 v128_Load_i32(const int32* p)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#else
	return v128_Construct(p[0], p[1], p[2], p[3]);
#endif
}

F_INLINE void v128_Store(v128 v, fp32* p)
{
#if defined F_CPU_SIMD_SSE
	_mm_store_ps(p, v);
#else
	p[0] = v.f32[0]; p[1] = v.f32[1]; p[2] = v.f32[2]; p[3] = v.f32[3];
#endif
}

F_INLINE void v128_Store_i32(v128 v, int32* p)
{
#if defined F_CPU_SIMD_SSE
	_mm_store_si128((__m128i*)p, (__m128i&)v);
#else
	p[0] = v.i32[0]; p[1] = v.i32[1]; p[2] = v.i32[2]; p[3] = v.i32[3];
#endif
}