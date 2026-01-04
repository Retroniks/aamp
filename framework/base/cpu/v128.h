// ----------------------------------------------------------------
// File: v128.cpp
//
// Original implementation by Joel de Vahl and Marcus Ålind in 2009
// https://github.com/joeldevahl/simd
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

#if defined F_CPU_SIMD_EMULATED
#	undef F_CPU_SIMD_SSE
#	undef F_CPU_SIMD_NEON
#	include <framework/base/math/math.h>
#elif defined F_CPU_SIMD_SSE // Intel SSE 4.1
#	include <smmintrin.h>
#elif defined F_CPU_SIMD_NEON // ARM NEON
#	define F_USE_SSE2NEON_WRAPPER
#	if defined F_USE_SSE2NEON_WRAPPER
#		define SSE2NEON_SUPPRESS_WARNINGS
#		include <framework/sdk/sse2neon/sse2neon.h>
#		define F_CPU_SIMD_SSE
#	endif
#endif

// Prevent undefined behavior due to ODR violations in unit tests which mix different SIMD modes
#if defined F_CPU_SIMD_EMULATED
	inline namespace v128emu {
#elif defined F_CPU_SIMD_SSE
	inline namespace v128sse {
#elif defined F_CPU_SIMD_NEON
	inline namespace v128neon {
#endif

// ----------------------------------------------------------------
// Class:		v128
// Description: 128-bit SIMD vector abstraction
// ----------------------------------------------------------------
class alignas(16) v128
{
private:
#if defined F_CPU_SIMD_SSE
	__m128 m;

public:
	F_INLINE v128() = default;
	F_INLINE v128(__m128 v) : m(v) {}
#else
	union { float32 f32[4]; int32 i32[4]; } u;

public:
	F_INLINE v128() { u.f32[0] = u.f32[1] = u.f32[2] = u.f32[3] = 0.0f; }
	F_INLINE explicit v128(float32 f) { u.f32[0] = u.f32[1] = u.f32[2] = u.f32[3] = f; }
	F_INLINE explicit v128(int32 i) { u.i32[0] = u.i32[1] = u.i32[2] = u.i32[3] = i; }
	F_INLINE v128(float32 x, float32 y, float32 z, float32 w) { u.f32[0] = x; u.f32[1] = y; u.f32[2] = z; u.f32[3] = w; }
	F_INLINE v128(int32 x, int32 y, int32 z, int32 w) { u.i32[0] = x; u.i32[1] = y; u.i32[2] = z; u.i32[3] = w; }
#endif

	// Create a vector with all elements set to zero
	F_INLINE static v128 Zero()
	{
#if defined F_CPU_SIMD_SSE
		return _mm_setzero_ps();
#else
		return v128(0.0f);
#endif
	}

	// Create a vector with all elements set to the same float value
	F_INLINE static v128 Scalar(float32 f)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_set1_ps(f);
#else
		return v128(f);
#endif
	}

	// Create a vector with all elements set to the same 32-bit integer value (reinterpreted as float)
	F_INLINE static v128 Scalar_i32(int i)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_set1_epi32(i));
#else
		return v128(i);
#endif
	}

	// Create a vector with all elements set to positive infinity
	F_INLINE static v128 Inf() { return Scalar(F_FP32_INF); }

	// Create a vector with all elements set to negative infinity
	F_INLINE static v128 NegInf() { return Scalar(F_FP32_NINF); }

	// Load four float values into a vector
	F_INLINE static v128 Load(float32 x, float32 y, float32 z, float32 w)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_setr_ps(x, y, z, w);
#else
		return v128(x, y, z, w);
#endif
	}

	// Load four 32-bit integer values into a vector (reinterpreted as float)
	F_INLINE static v128 Load_i32(int32 x, int32 y, int32 z, int32 w)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_setr_epi32(x, y, z, w));
#else
		return v128(x, y, z, w);
#endif
	}

	// Load four float values from aligned memory
	F_INLINE static v128 Load(const float32* p)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_load_ps(p);
#else
		return v128(p[0], p[1], p[2], p[3]);
#endif
	}

	// Load four 32-bit integers from aligned memory (reinterpreted as float)
	F_INLINE static v128 Load_i32(const int32* p)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_load_si128((__m128i*)p));
#else
		return v128(p[0], p[1], p[2], p[3]);
#endif
	}

	// Store four float values to aligned memory
	F_INLINE static void Store(const v128 v, float32* p)
	{
#if defined F_CPU_SIMD_SSE
		_mm_store_ps(p, v.m);
#else
		p[0] = v.u.f32[0]; p[1] = v.u.f32[1]; p[2] = v.u.f32[2]; p[3] = v.u.f32[3];
#endif
	}

	// Store four 32-bit integers to aligned memory (reinterpreted from float)
	F_INLINE static void Store_i32(const v128 v, int32* p)
	{
#if defined F_CPU_SIMD_SSE
		_mm_store_si128((__m128i*)p, _mm_castps_si128(v.m));
#else
		p[0] = v.u.i32[0]; p[1] = v.u.i32[1]; p[2] = v.u.i32[2]; p[3] = v.u.i32[3];
#endif
	}

	// Arithmetic

	// Element-wise addition of two vectors
	F_INLINE static v128 Add(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_add_ps(v1.m, v2.m);
#else
		return Load(v1.u.f32[0] + v2.u.f32[0], v1.u.f32[1] + v2.u.f32[1], v1.u.f32[2] + v2.u.f32[2], v1.u.f32[3] + v2.u.f32[3]);
#endif
	}

	// Element-wise addition of two integer vectors
	F_INLINE static v128 Add_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(v1.u.i32[0] + v2.u.i32[0], v1.u.i32[1] + v2.u.i32[1], v1.u.i32[2] + v2.u.i32[2], v1.u.i32[3] + v2.u.i32[3]);
#endif
	}

	// Element-wise subtraction of two vectors
	F_INLINE static v128 Sub(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_sub_ps(v1.m, v2.m);
#else
		return Load(v1.u.f32[0] - v2.u.f32[0], v1.u.f32[1] - v2.u.f32[1], v1.u.f32[2] - v2.u.f32[2], v1.u.f32[3] - v2.u.f32[3]);
#endif
	}

	// Element-wise subtraction of two integer vectors
	F_INLINE static v128 Sub_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_sub_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(v1.u.i32[0] - v2.u.i32[0], v1.u.i32[1] - v2.u.i32[1], v1.u.i32[2] - v2.u.i32[2], v1.u.i32[3] - v2.u.i32[3]);
#endif
	}

	// Element-wise multiplication of two vectors
	F_INLINE static v128 Mul(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_mul_ps(v1.m, v2.m);
#else
		return Load(v1.u.f32[0] * v2.u.f32[0], v1.u.f32[1] * v2.u.f32[1], v1.u.f32[2] * v2.u.f32[2], v1.u.f32[3] * v2.u.f32[3]);
#endif
	}

	// Element-wise multiplication of two integer vectors
	F_INLINE static v128 Mul_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_mullo_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(v1.u.i32[0] * v2.u.i32[0], v1.u.i32[1] * v2.u.i32[1], v1.u.i32[2] * v2.u.i32[2], v1.u.i32[3] * v2.u.i32[3]);
#endif
	}

	// Element-wise division of two vectors
	F_INLINE static v128 Div(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_div_ps(v1.m, v2.m);
#else
		return Load(v1.u.f32[0] / v2.u.f32[0], v1.u.f32[1] / v2.u.f32[1], v1.u.f32[2] / v2.u.f32[2], v1.u.f32[3] / v2.u.f32[3]);
#endif
	}

	// Multiply-add: element-wise (v1 * v2) + v3
	F_INLINE static v128 MulAdd(const v128 v1, const v128 v2, const v128 v3)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_add_ps(_mm_mul_ps(v1.m, v2.m), v3.m);
#else
		return Load(v1.u.f32[0] * v2.u.f32[0] + v3.u.f32[0], v1.u.f32[1] * v2.u.f32[1] + v3.u.f32[1], v1.u.f32[2] * v2.u.f32[2] + v3.u.f32[2], v1.u.f32[3] * v2.u.f32[3] + v3.u.f32[3]);
#endif
	}

	// 3-element dot product (result in x component only)
	F_INLINE static v128 Dot3(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_dp_ps(v1.m, v2.m, 0x7F);
#else
		return Scalar(v1.u.f32[0] * v2.u.f32[0] + v1.u.f32[1] * v2.u.f32[1] + v1.u.f32[2] * v2.u.f32[2]);
#endif
	}

	// 4-element dot product (result in x component only)
	F_INLINE static v128 Dot4(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_dp_ps(v1.m, v2.m, 0xFF);
#else
		return Scalar(v1.u.f32[0] * v2.u.f32[0] + v1.u.f32[1] * v2.u.f32[1] + v1.u.f32[2] * v2.u.f32[2] + v1.u.f32[3] * v2.u.f32[3]);
#endif
	}

	// Element-wise reciprocal (1/x)
	F_INLINE static v128 Rcp(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return Div(Scalar(1.0f), v);
#else
		return Load(1.0f / v.u.f32[0], 1.0f / v.u.f32[1], 1.0f / v.u.f32[2], 1.0f / v.u.f32[3]);
#endif
	}

	// Element-wise reciprocal estimate (1/x, fast but less accurate)
	F_INLINE static v128 RcpEst(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_rcp_ps(v.m);
#else
		return Load(1.0f / v.u.f32[0], 1.0f / v.u.f32[1], 1.0f / v.u.f32[2], 1.0f / v.u.f32[3]);
#endif
	}

	// Element-wise square root
	F_INLINE static v128 Sqrt(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_sqrt_ps(v.m);
#else
		return Load(FMath::Sqrt(v.u.f32[0]), FMath::Sqrt(v.u.f32[1]), FMath::Sqrt(v.u.f32[2]), FMath::Sqrt(v.u.f32[3]));
#endif
	}

	// Element-wise reciprocal square root (1/sqrt(x))
	F_INLINE static v128 RcpSqrt(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return Div(Scalar(1.0f), _mm_sqrt_ps(v.m));
#else
		return Load(FMath::SqrtRcp(v.u.f32[0]), FMath::SqrtRcp(v.u.f32[1]), FMath::SqrtRcp(v.u.f32[2]), FMath::SqrtRcp(v.u.f32[3]));
#endif
	}

	// Element-wise reciprocal square root estimate (1/sqrt(x), fast but less accurate)
	F_INLINE static v128 RcpSqrtEst(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_rsqrt_ps(v.m);
#else
		return Load(FMath::SqrtRcp(v.u.f32[0]), FMath::SqrtRcp(v.u.f32[1]), FMath::SqrtRcp(v.u.f32[2]), FMath::SqrtRcp(v.u.f32[3]));
#endif
	}

	// Element-wise absolute value
	F_INLINE static v128 Abs(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		const __m128 Mask = _mm_set1_ps(-0.0f);
		return _mm_andnot_ps(Mask, v.m);
#else
		return Load(FMath::Abs(v.u.f32[0]), FMath::Abs(v.u.f32[1]), FMath::Abs(v.u.f32[2]), FMath::Abs(v.u.f32[3]));
#endif
	}

	// Element-wise minimum of two vectors
	F_INLINE static v128 Min(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_min_ps(v1.m, v2.m);
#else
		return Load(
			FMin(v1.u.f32[0], v2.u.f32[0]),
			FMin(v1.u.f32[1], v2.u.f32[1]),
			FMin(v1.u.f32[2], v2.u.f32[2]),
			FMin(v1.u.f32[3], v2.u.f32[3])
		);
#endif
	}

	// Element-wise maximum of two vectors
	F_INLINE static v128 Max(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_max_ps(v1.m, v2.m);
#else
		return Load(
			FMax(v1.u.f32[0], v2.u.f32[0]),
			FMax(v1.u.f32[1], v2.u.f32[1]),
			FMax(v1.u.f32[2], v2.u.f32[2]),
			FMax(v1.u.f32[3], v2.u.f32[3])
		);
#endif
	}

	// Element-wise minimum of two integer vectors
	F_INLINE static v128 Min_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_min_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(
			FMin(v1.u.i32[0], v2.u.i32[0]),
			FMin(v1.u.i32[1], v2.u.i32[1]),
			FMin(v1.u.i32[2], v2.u.i32[2]),
			FMin(v1.u.i32[3], v2.u.i32[3])
		);
#endif
	}

	// Element-wise maximum of two integer vectors
	F_INLINE static v128 Max_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_max_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(
			FMax(v1.u.i32[0], v2.u.i32[0]),
			FMax(v1.u.i32[1], v2.u.i32[1]),
			FMax(v1.u.i32[2], v2.u.i32[2]),
			FMax(v1.u.i32[3], v2.u.i32[3])
		);
#endif
	}

	// Element-wise greater-than-or-equal comparison (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareGE(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_cmpge_ps(v1.m, v2.m);
#else
		return Load_i32(
			v1.u.f32[0] >= v2.u.f32[0] ? ~0 : 0,
			v1.u.f32[1] >= v2.u.f32[1] ? ~0 : 0,
			v1.u.f32[2] >= v2.u.f32[2] ? ~0 : 0,
			v1.u.f32[3] >= v2.u.f32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise greater-than-or-equal comparison for integers (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareGE_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return Not(_mm_castsi128_ps(_mm_cmplt_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m))));
#else
		return Load_i32(
			v1.u.i32[0] >= v2.u.i32[0] ? ~0 : 0,
			v1.u.i32[1] >= v2.u.i32[1] ? ~0 : 0,
			v1.u.i32[2] >= v2.u.i32[2] ? ~0 : 0,
			v1.u.i32[3] >= v2.u.i32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise greater-than comparison (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareG(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_cmpgt_ps(v1.m, v2.m);
#else
		return Load_i32(
			v1.u.f32[0] > v2.u.f32[0] ? ~0 : 0,
			v1.u.f32[1] > v2.u.f32[1] ? ~0 : 0,
			v1.u.f32[2] > v2.u.f32[2] ? ~0 : 0,
			v1.u.f32[3] > v2.u.f32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise greater-than comparison for integers (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareG_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_cmpgt_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(
			v1.u.i32[0] > v2.u.i32[0] ? ~0 : 0,
			v1.u.i32[1] > v2.u.i32[1] ? ~0 : 0,
			v1.u.i32[2] > v2.u.i32[2] ? ~0 : 0,
			v1.u.i32[3] > v2.u.i32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise less-than-or-equal comparison (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareLE(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_cmple_ps(v1.m, v2.m);
#else
		return Load_i32(
			v1.u.f32[0] <= v2.u.f32[0] ? ~0 : 0,
			v1.u.f32[1] <= v2.u.f32[1] ? ~0 : 0,
			v1.u.f32[2] <= v2.u.f32[2] ? ~0 : 0,
			v1.u.f32[3] <= v2.u.f32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise less-than-or-equal comparison for integers (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareLE_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return Not(_mm_castsi128_ps(_mm_cmpgt_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m))));
#else
		return Load_i32(
			v1.u.i32[0] <= v2.u.i32[0] ? ~0 : 0,
			v1.u.i32[1] <= v2.u.i32[1] ? ~0 : 0,
			v1.u.i32[2] <= v2.u.i32[2] ? ~0 : 0,
			v1.u.i32[3] <= v2.u.i32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise less-than comparison (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareL(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_cmplt_ps(v1.m, v2.m);
#else
		return Load_i32(
			v1.u.f32[0] < v2.u.f32[0] ? ~0 : 0,
			v1.u.f32[1] < v2.u.f32[1] ? ~0 : 0,
			v1.u.f32[2] < v2.u.f32[2] ? ~0 : 0,
			v1.u.f32[3] < v2.u.f32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise less-than comparison for integers (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareL_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_cmplt_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(
			v1.u.i32[0] < v2.u.i32[0] ? ~0 : 0,
			v1.u.i32[1] < v2.u.i32[1] ? ~0 : 0,
			v1.u.i32[2] < v2.u.i32[2] ? ~0 : 0,
			v1.u.i32[3] < v2.u.i32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise equality comparison (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareEQ(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_cmpeq_ps(v1.m, v2.m);
#else
		return Load_i32(
			v1.u.f32[0] == v2.u.f32[0] ? ~0 : 0,
			v1.u.f32[1] == v2.u.f32[1] ? ~0 : 0,
			v1.u.f32[2] == v2.u.f32[2] ? ~0 : 0,
			v1.u.f32[3] == v2.u.f32[3] ? ~0 : 0
		);
#endif
	}

	// Element-wise equality comparison for integers (returns 0xFFFFFFFF if true, 0 if false)
	F_INLINE static v128 CompareEQ_i32(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_cmpeq_epi32(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(
			v1.u.i32[0] == v2.u.i32[0] ? ~0 : 0,
			v1.u.i32[1] == v2.u.i32[1] ? ~0 : 0,
			v1.u.i32[2] == v2.u.i32[2] ? ~0 : 0,
			v1.u.i32[3] == v2.u.i32[3] ? ~0 : 0
		);
#endif
	}

	// Shuffle two vectors using runtime indices: result = (v1[i0], v1[i1], v2[i2], v2[i3])
	F_INLINE static v128 Shuffle2(const v128 v1, const v128 v2, uint i0, uint i1, uint i2, uint i3)
	{
#if defined F_CPU_SIMD_SSE
		float32 a[4], b[4];
		_mm_storeu_ps(a, v1.m);
		_mm_storeu_ps(b, v2.m);
		return _mm_setr_ps(a[i0], a[i1], b[i2], b[i3]);
#else
		return Load_i32(v1.u.i32[i0], v1.u.i32[i1], v2.u.i32[i2], v2.u.i32[i3]);
#endif
	}

	// Shuffle one vector using runtime indices: result = (v[i0], v[i1], v[i2], v[i3])
	F_INLINE static v128 Shuffle1(const v128 v, uint i0, uint i1, uint i2, uint i3)
	{
		return Shuffle2(v, v, i0, i1, i2, i3);
	}

	// Rotate vector right by 1 element: (x,y,z,w) -> (w,x,y,z)
	F_INLINE static v128 RotateR(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(2, 1, 0, 3));
#else
		return Load(v.u.f32[3], v.u.f32[0], v.u.f32[1], v.u.f32[2]);
#endif
	}

	// Rotate vector right by 2 elements: (x,y,z,w) -> (z,w,x,y)
	F_INLINE static v128 RotateR2(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(1, 0, 3, 2));
#else
		return Load(v.u.f32[2], v.u.f32[3], v.u.f32[0], v.u.f32[1]);
#endif
	}

	// Rotate vector left by 1 element: (x,y,z,w) -> (y,z,w,x)
	F_INLINE static v128 RotateL(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(0, 3, 2, 1));
#else
		return Load(v.u.f32[1], v.u.f32[2], v.u.f32[3], v.u.f32[0]);
#endif
	}

	// Rotate vector left by 2 elements: (x,y,z,w) -> (z,w,x,y)
	F_INLINE static v128 RotateL2(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(1, 0, 3, 2));
#else
		return Load(v.u.f32[2], v.u.f32[3], v.u.f32[0], v.u.f32[1]);
#endif
	}

	// Broadcast element i to all elements of the vector
	F_INLINE static v128 Splat(const v128 v, uint i)
	{
#if defined F_CPU_SIMD_SSE
		switch (i)
		{
		case 0: return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(0, 0, 0, 0));
		case 1: return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(1, 1, 1, 1));
		case 2: return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(2, 2, 2, 2));
		default: return _mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(3, 3, 3, 3));
		}
#else
		switch (i)
		{
		case 0: return v128(v.u.f32[0]);
		case 1: return v128(v.u.f32[1]);
		case 2: return v128(v.u.f32[2]);
		default: return v128(v.u.f32[3]);
		}
#endif
	}

	// Interleave low elements: (l.x, h.x, l.y, h.y)
	F_INLINE static v128 MergeLow(const v128 l, const v128 h)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_unpacklo_ps(l.m, h.m);
#else
		return Load(l.u.f32[0], h.u.f32[0], l.u.f32[1], h.u.f32[1]);
#endif
	}

	// Interleave high elements: (l.z, h.z, l.w, h.w)
	F_INLINE static v128 MergeHigh(const v128 l, const v128 h)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_unpackhi_ps(l.m, h.m);
#else
		return Load(l.u.f32[2], h.u.f32[2], l.u.f32[3], h.u.f32[3]);
#endif
	}

	// Concatenate low halves: (l.x, l.y, h.x, h.y)
	F_INLINE static v128 MuxLow(const v128 l, const v128 h)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_movelh_ps(l.m, h.m);
#else
		return Load(l.u.f32[0], l.u.f32[1], h.u.f32[0], h.u.f32[1]);
#endif
	}

	// Concatenate high halves: (l.z, l.w, h.z, h.w)
	F_INLINE static v128 MuxHigh(const v128 l, const v128 h)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_movehl_ps(h.m, l.m);
#else
		return Load(l.u.f32[2], l.u.f32[3], h.u.f32[2], h.u.f32[3]);
#endif
	}

	// Bitwise OR of two vectors
	F_INLINE static v128 Or(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_or_si128(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(v1.u.i32[0] | v2.u.i32[0], v1.u.i32[1] | v2.u.i32[1], v1.u.i32[2] | v2.u.i32[2], v1.u.i32[3] | v2.u.i32[3]);
#endif
	}

	// Bitwise AND of two vectors
	F_INLINE static v128 And(const v128 v1, const v128 v2)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_and_si128(_mm_castps_si128(v1.m), _mm_castps_si128(v2.m)));
#else
		return Load_i32(v1.u.i32[0] & v2.u.i32[0], v1.u.i32[1] & v2.u.i32[1], v1.u.i32[2] & v2.u.i32[2], v1.u.i32[3] & v2.u.i32[3]);
#endif
	}

	// Bitwise NOT of a vector
	F_INLINE static v128 Not(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_xor_ps(v.m, Scalar_i32(0xFFFFFFFF).m);
#else
		return Load_i32(~v.u.i32[0], ~v.u.i32[1], ~v.u.i32[2], ~v.u.i32[3]);
#endif
	}

	// Shift vector left by n bytes (element-wise bit shift, not byte shuffle)
	F_INLINE static v128 ShiftLeftByte(const v128 v, uint nBytes)
	{
#if defined F_CPU_SIMD_SSE
		switch (nBytes)
		{
		case 0: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v.m), 0));
		case 1: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v.m), 1));
		case 2: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v.m), 2));
		default: return _mm_castsi128_ps(_mm_slli_si128(_mm_castps_si128(v.m), 3));
		}
#else
		const uint nBits = nBytes * 8;
		return Load_i32(v.u.i32[0] << nBits, v.u.i32[1] << nBits, v.u.i32[2] << nBits, v.u.i32[3] << nBits);
#endif
	}

	// Select elements from v1 or v2 based on mask (msk ? v1 : v2, per element)
	F_INLINE static v128 Blend(const v128 v1, const v128 v2, const v128 Mask)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_blendv_ps(v2.m, v1.m, Mask.m);
#else
		return Load_i32(
			(Mask.u.i32[0] & v1.u.i32[0]) | (~Mask.u.i32[0] & v2.u.i32[0]),
			(Mask.u.i32[1] & v1.u.i32[1]) | (~Mask.u.i32[1] & v2.u.i32[1]),
			(Mask.u.i32[2] & v1.u.i32[2]) | (~Mask.u.i32[2] & v2.u.i32[2]),
			(Mask.u.i32[3] & v1.u.i32[3]) | (~Mask.u.i32[3] & v2.u.i32[3])
		);
#endif
	}

	// Create a mask vector from four boolean values
	F_INLINE static v128 Mask(bool x, bool y, bool z, bool w)
	{
		return Load_i32(x ? 0xFFFFFFFF : 0, y ? 0xFFFFFFFF : 0, z ? 0xFFFFFFFF : 0, w ? 0xFFFFFFFF : 0);
	}

	// Replace W component of v with W component of w (keep X,Y,Z from v)
	F_INLINE static v128 ReplaceW(const v128 v, const v128 w)
	{
		return Blend(v, w, Mask(true, true, true, false));
	}

	// Pack four floats to four signed 8-bit integers with saturation, return as uint32
	F_INLINE static uint32 Pack_int8(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		__m128i iv;
		iv = _mm_cvttps_epi32(v.m);
		iv = _mm_packs_epi32(iv, iv);
		iv = _mm_packs_epi16(iv, iv);
		return _mm_cvtsi128_si32(iv);
#else
		float32 p[4];
		Store(v, p);
		uint32 Packed = 0;
		Packed |= uint8(int(FClamp(p[0], -128.0f, 127.0f)));
		Packed |= uint8(int(FClamp(p[1], -128.0f, 127.0f))) << 8;
		Packed |= uint8(int(FClamp(p[2], -128.0f, 127.0f))) << 16;
		Packed |= uint8(int(FClamp(p[3], -128.0f, 127.0f))) << 24;
		return Packed;
#endif
	}

	// Pack four floats to four unsigned 8-bit integers with saturation, return as uint32
	F_INLINE static uint32 Pack_uint8(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		__m128i iv;
		iv = _mm_cvttps_epi32(v.m);
		iv = _mm_packus_epi32(iv, iv);
		iv = _mm_packus_epi16(iv, iv);
		return _mm_cvtsi128_si32(iv);
#else
		float32 p[4];
		Store(v, p);
		uint32 Packed = 0;
		Packed |= uint32(FClamp(p[0], 0.0f, 255.0f));
		Packed |= uint32(FClamp(p[1], 0.0f, 255.0f)) << 8;
		Packed |= uint32(FClamp(p[2], 0.0f, 255.0f)) << 16;
		Packed |= uint32(FClamp(p[3], 0.0f, 255.0f)) << 24;
		return Packed;
#endif
	}

	// Extract integer element i from vector (reinterpreted from float)
	F_INLINE static int32 Extract_i32(const v128 v, uint i)
	{
#if defined F_CPU_SIMD_SSE
		const __m128i vi = _mm_castps_si128(v.m);
		switch (i)
		{
		case 0: return _mm_cvtsi128_si32(vi);
		case 1: return _mm_extract_epi32(vi, 1);
		case 2: return _mm_extract_epi32(vi, 2);
		default: return _mm_extract_epi32(vi, 3);
		}
#else
		int32 lU[4];
		Store_i32(v, &lU[0]);
		return lU[i];
#endif
	}

	// Extract float element i from vector
	F_INLINE static float32 Extract(const v128 v, uint i)
	{
#if defined F_CPU_SIMD_SSE
		switch (i)
		{
		case 0: return _mm_cvtss_f32(v.m);
		case 1: return _mm_cvtss_f32(_mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(0, 0, 0, 1)));
		case 2: return _mm_cvtss_f32(_mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(0, 0, 0, 2)));
		default: return _mm_cvtss_f32(_mm_shuffle_ps(v.m, v.m, _MM_SHUFFLE(0, 0, 0, 3)));
		}
#else
		float32 lF[4];
		Store(v, &lF[0]);
		return lF[i];
#endif
	}

	// Convert four floats to four 32-bit integers using truncation
	F_INLINE static v128 Cast_i32(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_castsi128_ps(_mm_cvttps_epi32(v.m));
#else
		v128 result;
		result.u.i32[0] = int32(v.u.f32[0]);
		result.u.i32[1] = int32(v.u.f32[1]);
		result.u.i32[2] = int32(v.u.f32[2]);
		result.u.i32[3] = int32(v.u.f32[3]);
		return result;
#endif
	}

	// Convert four 32-bit integers to four floats
	F_INLINE static v128 Cast_f32(const v128 v)
	{
#if defined F_CPU_SIMD_SSE
		return _mm_cvtepi32_ps(_mm_castps_si128(v.m));
#else
		v128 result;
		result.u.f32[0] = float32(v.u.i32[0]);
		result.u.f32[1] = float32(v.u.i32[1]);
		result.u.f32[2] = float32(v.u.i32[2]);
		result.u.f32[3] = float32(v.u.i32[3]);
		return result;
#endif
	}
};

} // End of namespace
