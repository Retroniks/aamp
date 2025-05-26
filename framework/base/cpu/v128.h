/*
 *	Copyright (c) 2009 Joel de Vahl
 *	              2009 Marcus Ålind
 *	see LICENSE file for more info
 */

#pragma once

#include <framework/base/base.h>

#if defined F_CPU_SIMD_EMULATED
#	undef F_CPU_SIMD_SSE
#	undef F_CPU_SIMD_NEON
#endif

#if defined F_CPU_SIMD_SSE
	// Intel SSE4.1
#	include <smmintrin.h>
	typedef __m128 v128;

#elif defined F_CPU_SIMD_NEON
	// ARM NEON
#	define F_USE_SSE2NEON_WRAPPER
#	if defined F_USE_SSE2NEON_WRAPPER
#		define SSE2NEON_SUPPRESS_WARNINGS
#		include <framework/sdk/sse2neon/sse2neon.h>
#		define F_CPU_SIMD_SSE
		typedef __m128 v128;
#	else
#		include <arm_neon.h>
		typedef float32x4_t v128;
#	endif

#else
	// C emulation for non-supported architectures
#	include <framework/base/math/math.h>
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
F_INLINE v128 v128_Mul_i32			(v128 v1, v128 v2);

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
#elif defined F_CPU_SIMD_NEON
	inline v128 v128_Shuffle2(v128 v1, v128 v2, uint8 _i0, uint8 _i1, uint8 _i2, uint8 _i3)
	{
		float32_t vals[4] = {
			vgetq_lane_f32(v1, _i0),
			vgetq_lane_f32(v1, _i1),
			vgetq_lane_f32(v2, _i2),
			vgetq_lane_f32(v2, _i3)
		};
		return vld1q_f32(vals);
	}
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
#elif defined F_CPU_SIMD_NEON
	return vaddq_f32(v1, v2);
#else
	return v128_Construct(v1.f32[0]+v2.f32[0], v1.f32[1]+v2.f32[1], v1.f32[2]+v2.f32[2], v1.f32[3]+v2.f32[3]);
#endif
}

F_INLINE v128 v128_Add_i32(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_s32(vaddq_s32(vreinterpretq_s32_f32(v1), vreinterpretq_s32_f32(v2)));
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
#elif defined F_CPU_SIMD_NEON
	return vsubq_f32(v1, v2);
#else
	return v128_Construct(v1.f32[0]-v2.f32[0], v1.f32[1]-v2.f32[1], v1.f32[2]-v2.f32[2], v1.f32[3]-v2.f32[3]);
#endif
}

F_INLINE v128 v128_Sub_i32(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_sub_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_s32(vsubq_s32(vreinterpretq_s32_f32(v1), vreinterpretq_s32_f32(v2)));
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
#elif defined F_CPU_SIMD_NEON
	return vmulq_f32(v1, v2);
#else
	return v128_Construct(v1.f32[0]*v2.f32[0], v1.f32[1]*v2.f32[1], v1.f32[2]*v2.f32[2], v1.f32[3]*v2.f32[3]);
#endif
}

F_INLINE v128 v128_Mul_i32(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_mullo_epi32(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_s32(vmulq_s32(vreinterpretq_s32_f32(v1), vreinterpretq_s32_f32(v2)));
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
#elif defined F_CPU_SIMD_NEON
	return vdivq_f32(v1, v2);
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
#elif defined F_CPU_SIMD_NEON
	return vmlaq_f32(v3, v1, v2);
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
#if defined F_CPU_SIMD_SSE
	return _mm_dp_ps(v1, v2, 0x7F);
#elif defined F_CPU_SIMD_NEON
	float32x4_t mul = vmulq_f32(v1, v2);
	float32x2_t sum = vadd_f32(vget_low_f32(mul), vget_high_f32(mul));
	float32_t dot = vget_lane_f32(sum, 0) + vget_lane_f32(sum, 1) - vgetq_lane_f32(mul, 3);
	return vdupq_n_f32(dot);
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
#if defined F_CPU_SIMD_SSE
	return _mm_dp_ps(v1, v2, 0xFF);
#elif defined F_CPU_SIMD_NEON
	float32x4_t mul = vmulq_f32(v1, v2);
	float32x2_t sum = vadd_f32(vget_low_f32(mul), vget_high_f32(mul));
	float32_t dot = vget_lane_f32(sum, 0) + vget_lane_f32(sum, 1);
	return vdupq_n_f32(dot);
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
#elif defined F_CPU_SIMD_NEON
	return vrecpeq_f32(v);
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
#elif defined F_CPU_SIMD_NEON
	return vrecpeq_f32(v);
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
#elif defined F_CPU_SIMD_NEON
	return vsqrtq_f32(v);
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
#elif defined F_CPU_SIMD_NEON
	return vrsqrteq_f32(v);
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
#elif defined F_CPU_SIMD_NEON
	return vrsqrteq_f32(v);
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
#elif defined F_CPU_SIMD_NEON
	return vabsq_f32(v);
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
#elif defined F_CPU_SIMD_NEON
	return vminq_f32(v1, v2);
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
#elif defined F_CPU_SIMD_NEON
	return vmaxq_f32(v1, v2);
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
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vcgeq_f32(v1, v2));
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
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vcgtq_f32(v1, v2));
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
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vcleq_f32(v1, v2));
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
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vcltq_f32(v1, v2));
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
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vceqq_f32(v1, v2));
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
#elif defined F_CPU_SIMD_NEON
	float32x4_t tmp = vextq_f32(v, v, 3);
	return tmp;
#else
	return v128_Construct(v.f32[3], v.f32[0], v.f32[1], v.f32[2]);
#endif
}

F_INLINE v128 v128_RotR2(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 0, 3, 2));
#elif defined F_CPU_SIMD_NEON
	return vextq_f32(v, v, 2);
#else
	return v128_Construct(v.f32[2], v.f32[3], v.f32[0], v.f32[1]);
#endif
}

F_INLINE v128 v128_RotL(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(0, 3, 2, 1));
#elif defined F_CPU_SIMD_NEON
	return vextq_f32(v, v, 1);
#else
	return v128_Construct(v.f32[1], v.f32[2], v.f32[3], v.f32[0]);
#endif
}

F_INLINE v128 v128_RotL2(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 0, 3, 2));
#elif defined F_CPU_SIMD_NEON
	return vextq_f32(v, v, 2);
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
#elif defined F_CPU_SIMD_NEON
	switch(i)
	{
		case 0: return vdupq_laneq_f32(v, 0);
		case 1: return vdupq_laneq_f32(v, 1);
		case 2: return vdupq_laneq_f32(v, 2);
	}
	return vdupq_laneq_f32(v, 3);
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
#elif defined F_CPU_SIMD_NEON
	float32x2_t l2 = vget_low_f32(l);
	float32x2_t h2 = vget_low_f32(h);
	return vcombine_f32(l2, h2);
#else
	return v128_Construct(l.f32[0], h.f32[0], l.f32[1], h.f32[1]);
#endif
}

// v128_MergeHigh(v128_Load(0,1,2,3), v128_Load(4,5,6,7)) = (2.000000 6.000000 3.000000 7.000000)
F_INLINE v128 v128_MergeHigh(v128 l, v128 h)
{
#if defined F_CPU_SIMD_SSE
	return _mm_unpackhi_ps(l, h);
#elif defined F_CPU_SIMD_NEON
	float32x2_t l2 = vget_high_f32(l);
	float32x2_t h2 = vget_high_f32(h);
	return vcombine_f32(l2, h2);
#else
	return v128_Construct(l.f32[2], h.f32[2], l.f32[3], h.f32[3]);
#endif
}

F_INLINE v128 v128_MuxLow(v128 l, v128 h)
{
#if defined F_CPU_SIMD_SSE
	return _mm_movelh_ps(l, h);
#elif defined F_CPU_SIMD_NEON
	float32x2_t l2 = vget_low_f32(l);
	float32x2_t h2 = vget_low_f32(h);
	return vcombine_f32(l2, h2);
#else
	return v128_Construct(l.f32[0], l.f32[1], h.f32[0], h.f32[1]);
#endif
}

F_INLINE v128 v128_MuxHigh(v128 l, v128 h)
{
#if defined F_CPU_SIMD_SSE
	return _mm_movehl_ps(h, l);
#elif defined F_CPU_SIMD_NEON
	float32x2_t l2 = vget_high_f32(l);
	float32x2_t h2 = vget_high_f32(h);
	return vcombine_f32(l2, h2);
#else
	return v128_Construct(l.f32[2], l.f32[3], h.f32[2], h.f32[3]);
#endif
}

F_INLINE v128 v128_SelMsk(v128 m, v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return v128_Or(v128_And(m, v1), _mm_andnot_ps(m, v2));
#elif defined F_CPU_SIMD_NEON
	return vbslq_f32(vreinterpretq_u32_f32(m), v1, v2);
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
#elif defined F_CPU_SIMD_NEON
	int32x4_t iv = vcvtq_s32_f32(v);
	int16x4_t iv16 = vqmovn_s32(iv);
	int8x8_t iv8 = vqmovn_s16(vcombine_s16(iv16, iv16));
	uint32_t packed;
	vst1_lane_u32(&packed, vreinterpret_u32_s8(iv8), 0);
	return packed;
#else
	fp32 F_ALIGN(16) p[4];
	v128_Store(v, p);

	uint32 Packed = 0;
	Packed |= uint8(int(FClamp(p[0], -128.0f, 127.0f)));
	Packed |= uint8(int(FClamp(p[1], -128.0f, 127.0f))) << 8;
	Packed |= uint8(int(FClamp(p[2], -128.0f, 127.0f))) << 16;
	Packed |= uint8(int(FClamp(p[3], -128.0f, 127.0f))) << 24;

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
#elif defined F_CPU_SIMD_NEON
	int32x4_t iv = vcvtq_s32_f32(v);
	uint16x4_t iv16 = vqmovun_s32(iv);
	uint8x8_t iv8 = vqmovn_u16(vcombine_u16(iv16, iv16));
	uint32_t packed;
	vst1_lane_u32(&packed, vreinterpret_u32_u8(iv8), 0);
	return packed;
#else
	fp32 F_ALIGN(16) p[4];
	v128_Store(v, p);

	uint32 Packed = 0;
	Packed |= uint32(FClamp(p[0], 0.0f, 255.0f));
	Packed |= uint32(FClamp(p[1], 0.0f, 255.0f)) << 8;
	Packed |= uint32(FClamp(p[2], 0.0f, 255.0f)) << 16;
	Packed |= uint32(FClamp(p[3], 0.0f, 255.0f)) << 24;

	return Packed;
#endif
}

F_INLINE v128 v128_Or(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_or_si128(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vorrq_u32(vreinterpretq_u32_f32(v1), vreinterpretq_u32_f32(v2)));
#else
	return v128_Construct(v1.i32[0] | v2.i32[0], v1.i32[1] | v2.i32[1], v1.i32[2] | v2.i32[2], v1.i32[3] | v2.i32[3]);
#endif
}

F_INLINE v128 v128_And(v128 v1, v128 v2)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_and_si128(_mm_castps_si128(v1), _mm_castps_si128(v2)));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vandq_u32(vreinterpretq_u32_f32(v1), vreinterpretq_u32_f32(v2)));
#else
	return v128_Construct(v1.i32[0] & v2.i32[0], v1.i32[1] & v2.i32[1], v1.i32[2] & v2.i32[2], v1.i32[3] & v2.i32[3]);
#endif
}

F_INLINE v128 v128_Not(v128 v)
{
#if defined F_CPU_SIMD_SSE
	return _mm_xor_ps(v, v128_Scalar_i32(0xFFFFFFFF));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u32(vmvnq_u32(vreinterpretq_u32_f32(v)));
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
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_u8(vshlq_n_u8(vreinterpretq_u8_f32(v), nBytes * 8));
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
#elif defined F_CPU_SIMD_NEON
	return vgetq_lane_s32(vreinterpretq_s32_f32(v), i);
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
#elif defined F_CPU_SIMD_NEON
	return vgetq_lane_f32(v, i);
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
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_s32(vcvtq_s32_f32(v));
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
#elif defined F_CPU_SIMD_NEON
	return vcvtq_f32_s32(vreinterpretq_s32_f32(v));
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
#elif defined F_CPU_SIMD_NEON
	return vdupq_n_f32(0.0f);
#else
	return v128_Construct(0.0f);
#endif
}

F_INLINE v128 v128_Scalar(fp32 f)
{
#if defined F_CPU_SIMD_SSE
	return _mm_set1_ps(f);
#elif defined F_CPU_SIMD_NEON
	return vdupq_n_f32(f);
#else
	return v128_Construct(f);
#endif
}

F_INLINE v128 v128_Scalar_i32(int32 i)
{
#if defined F_CPU_SIMD_SSE
	const int32 F_ALIGN(16) p[4] = {i, i, i, i};
	return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_s32(vdupq_n_s32(i));
#else
	return v128_Construct(i);
#endif
}

F_INLINE v128 v128_Load(fp32 x, fp32 y, fp32 z, fp32 w)
{
#if defined F_CPU_SIMD_SSE
	return _mm_setr_ps(x, y, z, w);
#elif defined F_CPU_SIMD_NEON
	float32_t data[4] = {x, y, z, w};
	return vld1q_f32(data);
#else
	return v128_Construct(x, y, z, w);
#endif
}

F_INLINE v128 v128_Load_i32(int32 x, int32 y, int32 z, int32 w)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_setr_epi32(x, y, z, w));
#elif defined F_CPU_SIMD_NEON
	int32_t data[4] = {x, y, z, w};
	return vreinterpretq_f32_s32(vld1q_s32(data));
#else
	return v128_Construct(x, y, z, w);
#endif
}

F_INLINE v128 v128_Load(const fp32* p)
{
#if defined F_CPU_SIMD_SSE
	return _mm_load_ps(p);
#elif defined F_CPU_SIMD_NEON
	return vld1q_f32(p);
#else
	return v128_Construct(p[0], p[1], p[2], p[3]);
#endif
}

F_INLINE v128 v128_Load_i32(const int32* p)
{
#if defined F_CPU_SIMD_SSE
	return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#elif defined F_CPU_SIMD_NEON
	return vreinterpretq_f32_s32(vld1q_s32(p));
#else
	return v128_Construct(p[0], p[1], p[2], p[3]);
#endif
}

F_INLINE void v128_Store(v128 v, fp32* p)
{
#if defined F_CPU_SIMD_SSE
	_mm_store_ps(p, v);
#elif defined F_CPU_SIMD_NEON
	vst1q_f32(p, v);
#else
	p[0] = v.f32[0]; p[1] = v.f32[1]; p[2] = v.f32[2]; p[3] = v.f32[3];
#endif
}

F_INLINE void v128_Store_i32(v128 v, int32* p)
{
#if defined F_CPU_SIMD_SSE
	_mm_store_si128((__m128i*)p, (__m128i&)v);
#elif defined F_CPU_SIMD_NEON
	vst1q_s32(p, vreinterpretq_s32_f32(v));
#else
	p[0] = v.i32[0]; p[1] = v.i32[1]; p[2] = v.i32[2]; p[3] = v.i32[3];
#endif
}
