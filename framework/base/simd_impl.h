/*
 *	Copyright (c) 2009 Joel de Vahl
 *	              2009 Markus Ålind
 *	see LICENSE file for more info
 */

#ifndef FRAMEWORK_SIMD_IMPL
#define FRAMEWORK_SIMD_IMPL

#include "simd.h"

/*-----------------------------------------------------------------*\
 | Complex bit and byte twiddling
\*-----------------------------------------------------------------*/

F_FORCEINLINE vec128 vCross3(vec128 v1, vec128 v2);

F_FORCEINLINE void mTranspose(const vec128& _rvS0,const vec128& _rvS1, const vec128& _rvS2, const vec128& _rvS3, vec128& _rvD0, vec128& _rvD1, vec128& _rvD2, vec128& _rvD3);
F_FORCEINLINE void mTranspose(vec128& _rv0, vec128& _rv1, vec128& _rv2, vec128& _rv3);
F_FORCEINLINE void mTranspose(const vec128* _rvSrc, vec128& _rv0, vec128& _rv1, vec128& _rv2, vec128& _rv3);
//F_FORCEINLINE void mTranspose(vec128 *_rvSrc, vec128 *_rvDst);

F_FORCEINLINE vec128 mMulV(const vec128& _rvMS0, const vec128& _rvMS1, const vec128& _rvMS2, const vec128& _rvMS3, const vec128& _rvVS);
F_FORCEINLINE vec128 mMulVT(const vec128& _rvMS0, const vec128& _rvMS1, const vec128& _rvMS2, const vec128& _rvMS3, const vec128& _rvVS);
F_FORCEINLINE void mMulM(const vec128& _rvM1S0, const vec128& _rvM1S1, const vec128& _rvM1S2, const vec128& _rvM1S3,
                         const vec128& _rvM2S0, const vec128& _rvM2S1, const vec128& _rvM2S2, const vec128& _rvM2S3,
                         vec128& _rvMD0, vec128& _rvMD1, vec128& _rvMD2, vec128& _rvMD3);

void F_FORCEINLINE mFromPosFwdUp_Slow(const vec128& _rvPos, const vec128& _rvFwd, const vec128& _rvUp,
                                      vec128& _rM0Dst, vec128& _rM1Dst, vec128& _rM2Dst, vec128& _rM3Dst);
void F_FORCEINLINE mFromVectors_Slow(const vec128& _rvTrans, const vec128& _rvX, const vec128& _rvY, const vec128& _rvZ,
                                     vec128& _rM0Dst, vec128& _rM1Dst, vec128& _rM2Dst, vec128& _rM3Dst);

/*-----------------------------------------------------------------*\
 | Math utility functions
\*-----------------------------------------------------------------*/

F_FORCEINLINE vec128 vAddH(vec128 _v);
F_FORCEINLINE vec128 vAddH3(vec128 _v);
F_FORCEINLINE vec128 vAddH4x4(const vec128& _v0, const vec128& _v1, vec128& _v2, vec128& _v3);
F_FORCEINLINE vec128 vAddH4x3(const vec128& _v0, const vec128& _v1, vec128& _v2, vec128& _v3);

F_FORCEINLINE vec128 vNormalize(vec128 _v);
F_FORCEINLINE void vNormalize4x3(vec128 _v0, vec128 _v1, vec128 _v2, vec128 _v3);
F_FORCEINLINE void vNormalize4x4(vec128 _v0, vec128 _v1, vec128 _v2, vec128 _v3);
F_FORCEINLINE vec128 vNormalize3(vec128 _v);

/*-----------------------------------------------------------------*\
 | THE IMPLEMENTATION
\*-----------------------------------------------------------------*/


/*
	Function: vCross3
		Cross product (vector product) of the first 3 elements of two vectors.

	Parameters:
		v1 - first vector
		v2 - second vector

	Returns:
		Cross product vector, w is carried from v1.
*/
F_FORCEINLINE vec128 vCross3(vec128 v1, vec128 v2)
{
	vec128 v1yzxw = vShuffle1(v1, 1, 2, 0, 3);
	vec128 v2zxyw = vShuffle1(v2, 2, 0, 1, 3);
	vec128 vRes0 = vMul(v1yzxw, v2zxyw);
	vec128 v1zxyw = vShuffle1(v1, 2, 0, 1, 3);
	vec128 v2yzxw = vShuffle1(v2, 1, 2, 0, 3);
	vec128 vRes1 = vMul(v1zxyw, v2yzxw);
	vec128 vFin = vSub(vRes0, vRes1);
	return vMskW(vFin, v1);
}


F_FORCEINLINE void mTranspose(const vec128& _rvS0,const vec128& _rvS1, const vec128& _rvS2, const vec128& _rvS3, vec128& _rvD0, vec128& _rvD1, vec128& _rvD2, vec128& _rvD3)
{
	const vec128 v0 = _rvS0;
	const vec128 v1 = _rvS1;
	const vec128 v2 = _rvS2;
	const vec128 v3 = _rvS3;

	const vec128 vTmp0 = vMergeHigh(v0, v2);
	const vec128 vTmp1 = vMergeLow(v0, v2);
	const vec128 vTmp2 = vMergeHigh(v1, v3);
	const vec128 vTmp3 = vMergeLow(v1, v3);

	const vec128 vTrans3 = vMergeLow(vTmp1, vTmp3);
	const vec128 vTrans2 = vMergeHigh(vTmp1, vTmp3);
	const vec128 vTrans1 = vMergeLow(vTmp0, vTmp2);
	const vec128 vTrans0 = vMergeHigh(vTmp0, vTmp2);

	_rvD0 = vTrans0;
	_rvD1 = vTrans1;
	_rvD2 = vTrans2;
	_rvD3 = vTrans3;
}

F_FORCEINLINE void mTranspose(vec128& _rv0, vec128& _rv1, vec128& _rv2, vec128& _rv3)
{
	mTranspose(_rv0, _rv1, _rv2, _rv3, _rv0, _rv1, _rv2, _rv3);
}

F_FORCEINLINE void mTranspose(const vec128* _rvSrc, vec128& _rv0, vec128& _rv1, vec128& _rv2, vec128& _rv3)
{
	const vec128 vS0 = _rvSrc[0];
	const vec128 vS1 = _rvSrc[1];
	const vec128 vS2 = _rvSrc[2];
	const vec128 vS3 = _rvSrc[3];
	mTranspose(vS0, vS1, vS2, vS3, _rv0, _rv1, _rv2, _rv3);
}

/*
F_FORCEINLINE void mTranspose	(vec128 *_rvSrc, vec128 *_rvDst)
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

F_FORCEINLINE vec128 mMulV(const vec128& _rvMS0, const vec128& _rvMS1, const vec128& _rvMS2, const vec128& _rvMS3, const vec128& _rvVS)
{
	vec128 t0, t1, t2, t3;
	mTranspose(_rvMS0, _rvMS1, _rvMS2, _rvMS3, t0, t1, t2, t3);
	return mMulVT(t0, t1, t2, t3, _rvVS);
}

F_FORCEINLINE vec128 mMulVT(const vec128& _rvMS0, const vec128& _rvMS1, const vec128& _rvMS2, const vec128& _rvMS3, const vec128& _rvVS)
{

	vec128 vVD = vMul(vSplat(_rvVS, 0), _rvMS0);
	vVD = vMAdd(vSplat(_rvVS, 1), _rvMS1, vVD);
	vVD = vMAdd(vSplat(_rvVS, 2), _rvMS2, vVD);
	vVD = vMAdd(vSplat(_rvVS, 3), _rvMS3, vVD);
	return vVD;
}

F_FORCEINLINE void mMulM(const vec128& _rvM1S0, const vec128& _rvM1S1, const vec128& _rvM1S2, const vec128& _rvM1S3,
                         const vec128& _rvM2S0, const vec128& _rvM2S1, const vec128& _rvM2S2, const vec128& _rvM2S3,
                         vec128& _rvMD0, vec128& _rvMD1, vec128& _rvMD2, vec128& _rvMD3)
{
	_rvMD0 = vMAdd(vSplat(_rvM1S0, 0), _rvM2S0, vZero());
	_rvMD1 = vMAdd(vSplat(_rvM1S1, 0), _rvM2S0, vZero());
	_rvMD2 = vMAdd(vSplat(_rvM1S2, 0), _rvM2S0, vZero());
	_rvMD3 = vMAdd(vSplat(_rvM1S3, 0), _rvM2S0, vZero());

	_rvMD0 = vMAdd(vSplat(_rvM1S0, 1), _rvM2S1, _rvMD0);
	_rvMD1 = vMAdd(vSplat(_rvM1S1, 1), _rvM2S1, _rvMD1);
	_rvMD2 = vMAdd(vSplat(_rvM1S2, 1), _rvM2S1, _rvMD2);
	_rvMD3 = vMAdd(vSplat(_rvM1S3, 1), _rvM2S1, _rvMD3);

	_rvMD0 = vMAdd(vSplat(_rvM1S0, 2), _rvM2S2, _rvMD0);
	_rvMD1 = vMAdd(vSplat(_rvM1S1, 2), _rvM2S2, _rvMD1);
	_rvMD2 = vMAdd(vSplat(_rvM1S2, 2), _rvM2S2, _rvMD2);
	_rvMD3 = vMAdd(vSplat(_rvM1S3, 2), _rvM2S2, _rvMD3);

	_rvMD0 = vMAdd(vSplat(_rvM1S0, 3), _rvM2S3, _rvMD0);
	_rvMD1 = vMAdd(vSplat(_rvM1S1, 3), _rvM2S3, _rvMD1);
	_rvMD2 = vMAdd(vSplat(_rvM1S2, 3), _rvM2S3, _rvMD2);
	_rvMD3 = vMAdd(vSplat(_rvM1S3, 3), _rvM2S3, _rvMD3);
}


void F_FORCEINLINE mFromVectors_Slow(const vec128& _rvTrans, const vec128& _rvX, const vec128& _rvY, const vec128& _rvZ,
                                     vec128& _rM0Dst, vec128& _rM1Dst, vec128& _rM2Dst, vec128& _rM3Dst)
{
	float* rfTrans = (float*)&_rvTrans;
	float* rfX = (float*)&_rvX;
	float* rfY = (float*)&_rvY;
	float* rfZ = (float*)&_rvZ;

	/*matrix.M11 = x_axis.X;
	matrix.M12 = x_axis.Y;
	matrix.M13 = x_axis.Z;

	matrix.M21 = y_axis.X;
	matrix.M22 = y_axis.Y;
	matrix.M23 = y_axis.Z;

	matrix.M31 = z_axis.X;
	matrix.M32 = z_axis.Y;
	matrix.M33 = z_axis.Z;*/

	_rM0Dst = vLoad(rfX[0], rfY[0], rfZ[0], rfTrans[0]);
	_rM1Dst = vLoad(rfX[1], rfY[1], rfZ[1], rfTrans[1]);
	_rM2Dst = vLoad(rfX[2], rfY[2], rfZ[2], rfTrans[2]);
	_rM3Dst = vLoad(0.0f, 0.0f, 0.0f, 1.0f);
}

void F_FORCEINLINE mFromPosFwdUp_Slow(const vec128& _rvPos, const vec128& _rvFwd, const vec128& _rvUp,
                                      vec128& _rM0Dst, vec128& _rM1Dst, vec128& _rM2Dst, vec128& _rM3Dst)
{
//	vDebugPrint(_rvUp);
//	vDebugPrint(_rvFwd);
	vec128 vX = vCross3(_rvUp, _rvFwd);
//	vDebugPrint(vX);
	mFromVectors_Slow(_rvPos, vX, _rvUp, _rvFwd, _rM0Dst, _rM1Dst, _rM2Dst, _rM3Dst);
}



/*-----------------------------------------------------------------*\
 | Math utility functions
\*-----------------------------------------------------------------*/

F_FORCEINLINE vec128 vAddH(vec128 _v)
{
	vec128 v0 = vSplat(_v, 0);
	vec128 v1 = vSplat(_v, 1);
	vec128 v2 = vSplat(_v, 2);
	vec128 v3 = vSplat(_v, 3);
	return vAdd(vAdd(v0, v1), vAdd(v2, v3));
}

F_FORCEINLINE vec128 vAddH3(vec128 _v)
{
	vec128 v0 = vSplat(_v, 0);
	vec128 v1 = vSplat(_v, 1);
	vec128 v2 = vSplat(_v, 2);
	return vAdd(vAdd(v0, v1), v2);
}

F_FORCEINLINE vec128 vAddH4x4(vec128 _v0, vec128 _v1, vec128 _v2, vec128 _v3)
{
	mTranspose(_v0, _v1, _v2, _v3);
	return vAdd(vAdd(_v0, _v1), vAdd(_v2, _v3));
}

F_FORCEINLINE vec128 vAddH4x3(vec128 _v0, vec128 _v1, vec128 _v2, vec128 _v3)
{
	mTranspose(_v0, _v1, _v2, _v3);
	return vAdd(vAdd(_v0, _v1), _v3);
}

F_FORCEINLINE vec128 vNormalize(vec128 _v)
{
	vec128 vLen2 = vAddH(vMul(_v, _v));
	vec128 vRcp = vRc(vLen2);
	return vMul(vRcp, _v);
}

F_FORCEINLINE void vNormalize4x3(vec128 _v0, vec128 _v1, vec128 _v2, vec128 _v3)
{
	mTranspose(_v0, _v1, _v2, _v3);
	vec128 vLen2 = vAdd(vAdd(vMul(_v0, _v0), vMul(_v1, _v1)), vAdd(vMul(_v2, _v2), vMul(_v3, _v3)));
	vec128 vLenRc = vRsq(vLen2);
	_v0 = vMskW(vMul(vLenRc, _v0), _v0);
	_v1 = vMskW(vMul(vLenRc, _v1), _v1);
	_v2 = vMskW(vMul(vLenRc, _v2), _v2);
	_v3 = vMskW(vMul(vLenRc, _v3), _v3);
}

F_FORCEINLINE void vNormalize4x4(vec128 _v0, vec128 _v1, vec128 _v2, vec128 _v3)
{
	mTranspose(_v0, _v1, _v2, _v3);
	vec128 vLen2 = vAdd(vAdd(vMul(_v0, _v0), vMul(_v1, _v1)), vMul(_v2, _v2));
	vec128 vLenRc = vRsq(vLen2);
	_v0 = vMul(vLenRc, _v0);
	_v1 = vMul(vLenRc, _v1);
	_v2 = vMul(vLenRc, _v2);
	_v3 = vMul(vLenRc, _v3);
}

F_FORCEINLINE vec128 vNormalize3(vec128 _v)
{
	vec128 vLen2 = vAddH3(vMul(_v, _v));
	vec128 vLenRc = vRsq(vLen2);
	return vMskW(vMul(vLenRc, _v), _v);
}





#endif //INC_SIMD_IMPL_HPP
