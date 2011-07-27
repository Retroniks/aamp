/*
 *	Copyright (c) 2009 Joel de Vahl
 *	              2009 Markus Ålind
 *	see LICENSE file for more info
 */

#pragma once

#include "v128.h"

/*-----------------------------------------------------------------*\
 | Complex bit and byte twiddling
\*-----------------------------------------------------------------*/

F_FORCEINLINE v128 v128_Cross3(v128 v1, v128 v2);

F_FORCEINLINE void v128_Transpose(const v128& _rvS0,const v128& _rvS1, const v128& _rvS2, const v128& _rvS3, v128& _rvD0, v128& _rvD1, v128& _rvD2, v128& _rvD3);
F_FORCEINLINE void v128_Transpose(v128& _rv0, v128& _rv1, v128& _rv2, v128& _rv3);
F_FORCEINLINE void v128_Transpose(const v128* _rvSrc, v128& _rv0, v128& _rv1, v128& _rv2, v128& _rv3);
//F_FORCEINLINE void v128_Transpose(v128 *_rvSrc, v128 *_rvDst);

F_FORCEINLINE v128 v128_MulV(const v128& _rvMS0, const v128& _rvMS1, const v128& _rvMS2, const v128& _rvMS3, const v128& _rvVS);
F_FORCEINLINE v128 v128_MulVT(const v128& _rvMS0, const v128& _rvMS1, const v128& _rvMS2, const v128& _rvMS3, const v128& _rvVS);
F_FORCEINLINE void v128_MulM(const v128& _rvM1S0, const v128& _rvM1S1, const v128& _rvM1S2, const v128& _rvM1S3,
                         const v128& _rvM2S0, const v128& _rvM2S1, const v128& _rvM2S2, const v128& _rvM2S3,
                         v128& _rvMD0, v128& _rvMD1, v128& _rvMD2, v128& _rvMD3);

void F_FORCEINLINE v128_FromPosFwdUp_Slow(const v128& _rvPos, const v128& _rvFwd, const v128& _rvUp,
                                      v128& _rM0Dst, v128& _rM1Dst, v128& _rM2Dst, v128& _rM3Dst);
void F_FORCEINLINE v128_FromVectors_Slow(const v128& _rvTrans, const v128& _rvX, const v128& _rvY, const v128& _rvZ,
                                     v128& _rM0Dst, v128& _rM1Dst, v128& _rM2Dst, v128& _rM3Dst);

/*-----------------------------------------------------------------*\
 | Math utility functions
\*-----------------------------------------------------------------*/

F_FORCEINLINE v128 v128_AddH(v128 _v);
F_FORCEINLINE v128 v128_AddH3(v128 _v);
F_FORCEINLINE v128 v128_AddH4x4(const v128& _v0, const v128& _v1, v128& _v2, v128& _v3);
F_FORCEINLINE v128 v128_AddH4x3(const v128& _v0, const v128& _v1, v128& _v2, v128& _v3);

F_FORCEINLINE v128 v128_Normalize(v128 _v);
F_FORCEINLINE v128 v128_Normalize3(v128 _v);
F_FORCEINLINE v128 v128_NormalizeW(v128 _v);

/*-----------------------------------------------------------------*\
 | THE IMPLEMENTATION
\*-----------------------------------------------------------------*/


/*
	Function: v128_Cross3
		Cross product (vector product) of the first 3 elements of two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		Cross product vector, w is carried from v1.
*/
F_FORCEINLINE v128 v128_Cross3(v128 v1, v128 v2)
{
	v128 v1yzxw = v128_Shuffle1(v1, 1, 2, 0, 3);
	v128 v2zxyw = v128_Shuffle1(v2, 2, 0, 1, 3);
	v128 vRes0 = v128_Mul(v1yzxw, v2zxyw);
	v128 v1zxyw = v128_Shuffle1(v1, 2, 0, 1, 3);
	v128 v2yzxw = v128_Shuffle1(v2, 1, 2, 0, 3);
	v128 vRes1 = v128_Mul(v1zxyw, v2yzxw);
	v128 vFin = v128_Sub(vRes0, vRes1);
	return v128_MskW(vFin, v1);
}


F_FORCEINLINE void v128_Transpose(const v128& _rvS0,const v128& _rvS1, const v128& _rvS2, const v128& _rvS3, v128& _rvD0, v128& _rvD1, v128& _rvD2, v128& _rvD3)
{
	const v128 v0 = _rvS0;
	const v128 v1 = _rvS1;
	const v128 v2 = _rvS2;
	const v128 v3 = _rvS3;

	const v128 vTmp0 = v128_MergeHigh(v0, v2);
	const v128 vTmp2 = v128_MergeHigh(v1, v3);
	const v128 vTmp1 = v128_MergeLow(v0, v2);
	const v128 vTmp3 = v128_MergeLow(v1, v3);

	const v128 vTrans0 = v128_MergeHigh(vTmp0, vTmp2);
	const v128 vTrans1 = v128_MergeLow(vTmp0, vTmp2);
	const v128 vTrans2 = v128_MergeHigh(vTmp1, vTmp3);
	const v128 vTrans3 = v128_MergeLow(vTmp1, vTmp3);

	_rvD0 = vTrans0;
	_rvD1 = vTrans1;
	_rvD2 = vTrans2;
	_rvD3 = vTrans3;
}

F_FORCEINLINE void v128_Transpose(v128& _rv0, v128& _rv1, v128& _rv2, v128& _rv3)
{
	v128_Transpose(_rv0, _rv1, _rv2, _rv3, _rv0, _rv1, _rv2, _rv3);
}

F_FORCEINLINE void v128_Transpose(const v128* _rvSrc, v128& _rv0, v128& _rv1, v128& _rv2, v128& _rv3)
{
	const v128 vS0 = _rvSrc[0];
	const v128 vS1 = _rvSrc[1];
	const v128 vS2 = _rvSrc[2];
	const v128 vS3 = _rvSrc[3];
	v128_Transpose(vS0, vS1, vS2, vS3, _rv0, _rv1, _rv2, _rv3);
}

/*
F_FORCEINLINE void v128_Transpose	(v128 *_rvSrc, v128 *_rvDst)
{
#if defined(SIMD_ALTIVEC)
#elif defined(SIMD_SPU)
#elif defined(SIMD_SSE)
	const __m64* __restrict__ src = reinterpret_cast<const __m64* __restrict__>(_rvSrc);
	__m128 tmp1 = _mm_loadh_pi(_mm_loadl_pi(tmp1, src), &src[2]);
	__m128 row1 = _mm_loadh_pi(_mm_loadl_pi(row1, &src[4]), &src[6]);
	__m128 row0 = _mm_shuffle_ps(tmp1, row1, 0x88);
	row1 = _mm_shuffle_ps(row1, tmp1, 0xDD);
	tmp1 = _mm_loadh_pi(_mm_loadl_pi(tmp1, &src[1]), &src[3]);
	__m128 row3 = _mm_loadh_pi(_mm_loadl_pi(row3, &src[5]), &src[7]);
	__m128 row2 = _mm_shuffle_ps(tmp1, row3, 0x88);
	row3 = _mm_shuffle_ps(row3, tmp1, 0xDD);

#else
#endif

} */

F_FORCEINLINE v128 v128_MulV(const v128& _rvMS0, const v128& _rvMS1, const v128& _rvMS2, const v128& _rvMS3, const v128& _rvVS)
{
	v128 t0, t1, t2, t3;
	v128_Transpose(_rvMS0, _rvMS1, _rvMS2, _rvMS3, t0, t1, t2, t3);
	return v128_MulVT(t0, t1, t2, t3, _rvVS);
}

F_FORCEINLINE v128 v128_MulVT(const v128& _rvMS0, const v128& _rvMS1, const v128& _rvMS2, const v128& _rvMS3, const v128& _rvVS)
{

	v128 vVD = v128_Mul(v128_Splat(_rvVS, 0), _rvMS0);
	vVD = v128_MAdd(v128_Splat(_rvVS, 1), _rvMS1, vVD);
	vVD = v128_MAdd(v128_Splat(_rvVS, 2), _rvMS2, vVD);
	vVD = v128_MAdd(v128_Splat(_rvVS, 3), _rvMS3, vVD);
	return vVD;
}

F_FORCEINLINE void v128_MulM(const v128& _rvM1S0, const v128& _rvM1S1, const v128& _rvM1S2, const v128& _rvM1S3,
                         const v128& _rvM2S0, const v128& _rvM2S1, const v128& _rvM2S2, const v128& _rvM2S3,
                         v128& _rvMD0, v128& _rvMD1, v128& _rvMD2, v128& _rvMD3)
{
	_rvMD0 = v128_MAdd(v128_Splat(_rvM1S0, 0), _rvM2S0, v128_Zero());
	_rvMD1 = v128_MAdd(v128_Splat(_rvM1S1, 0), _rvM2S0, v128_Zero());
	_rvMD2 = v128_MAdd(v128_Splat(_rvM1S2, 0), _rvM2S0, v128_Zero());
	_rvMD3 = v128_MAdd(v128_Splat(_rvM1S3, 0), _rvM2S0, v128_Zero());

	_rvMD0 = v128_MAdd(v128_Splat(_rvM1S0, 1), _rvM2S1, _rvMD0);
	_rvMD1 = v128_MAdd(v128_Splat(_rvM1S1, 1), _rvM2S1, _rvMD1);
	_rvMD2 = v128_MAdd(v128_Splat(_rvM1S2, 1), _rvM2S1, _rvMD2);
	_rvMD3 = v128_MAdd(v128_Splat(_rvM1S3, 1), _rvM2S1, _rvMD3);

	_rvMD0 = v128_MAdd(v128_Splat(_rvM1S0, 2), _rvM2S2, _rvMD0);
	_rvMD1 = v128_MAdd(v128_Splat(_rvM1S1, 2), _rvM2S2, _rvMD1);
	_rvMD2 = v128_MAdd(v128_Splat(_rvM1S2, 2), _rvM2S2, _rvMD2);
	_rvMD3 = v128_MAdd(v128_Splat(_rvM1S3, 2), _rvM2S2, _rvMD3);

	_rvMD0 = v128_MAdd(v128_Splat(_rvM1S0, 3), _rvM2S3, _rvMD0);
	_rvMD1 = v128_MAdd(v128_Splat(_rvM1S1, 3), _rvM2S3, _rvMD1);
	_rvMD2 = v128_MAdd(v128_Splat(_rvM1S2, 3), _rvM2S3, _rvMD2);
	_rvMD3 = v128_MAdd(v128_Splat(_rvM1S3, 3), _rvM2S3, _rvMD3);
}


void F_FORCEINLINE v128_FromVectors_Slow(const v128& _rvTrans, const v128& _rvX, const v128& _rvY, const v128& _rvZ,
                                     v128& _rM0Dst, v128& _rM1Dst, v128& _rM2Dst, v128& _rM3Dst)
{
	fp32* rfTrans = (fp32*)&_rvTrans;
	fp32* rfX = (fp32*)&_rvX;
	fp32* rfY = (fp32*)&_rvY;
	fp32* rfZ = (fp32*)&_rvZ;

	_rM0Dst = v128_Load(rfX[0], rfY[0], rfZ[0], rfTrans[0]);
	_rM1Dst = v128_Load(rfX[1], rfY[1], rfZ[1], rfTrans[1]);
	_rM2Dst = v128_Load(rfX[2], rfY[2], rfZ[2], rfTrans[2]);
	_rM3Dst = v128_Load(0.0f, 0.0f, 0.0f, 1.0f);
}

void F_FORCEINLINE v128_FromPosFwdUp_Slow(const v128& _rvPos, const v128& _rvFwd, const v128& _rvUp,
                                      v128& _rM0Dst, v128& _rM1Dst, v128& _rM2Dst, v128& _rM3Dst)
{
	v128 vX = v128_Cross3(_rvUp, _rvFwd);
	v128_FromVectors_Slow(_rvPos, vX, _rvUp, _rvFwd, _rM0Dst, _rM1Dst, _rM2Dst, _rM3Dst);
}



/*-----------------------------------------------------------------*\
 | Math utility functions
\*-----------------------------------------------------------------*/

F_FORCEINLINE v128 v128_AddH(v128 _v)
{
	v128 v0 = v128_Splat(_v, 0);
	v128 v1 = v128_Splat(_v, 1);
	v128 v2 = v128_Splat(_v, 2);
	v128 v3 = v128_Splat(_v, 3);
	return v128_Add(v128_Add(v0, v1), v128_Add(v2, v3));
}

F_FORCEINLINE v128 v128_AddH3(v128 _v)
{
	v128 v0 = v128_Splat(_v, 0);
	v128 v1 = v128_Splat(_v, 1);
	v128 v2 = v128_Splat(_v, 2);
	return v128_Add(v128_Add(v0, v1), v2);
}

F_FORCEINLINE v128 v128_Normalize(v128 _v)
{
	v128 vLen2 = v128_AddH(v128_Mul(_v, _v));
	v128 vLenRcp = v128_RSqrt(vLen2);
	return v128_Mul(vLenRcp, _v);
}

F_FORCEINLINE v128 v128_Normalize3(v128 _v)
{
	v128 vLen2 = v128_AddH3(v128_Mul(_v, _v));
	v128 vLenRcp = v128_RSqrt(vLen2);
	return v128_MskW(v128_Mul(vLenRcp, _v), _v);
}

F_FORCEINLINE v128 v128_NormalizeW(v128 _v)
{
	v128 WRcp = v128_Rcp(v128_Splat(_v, 3));
	return v128_Mul(WRcp, _v);
}
