// ----------------------------------------------------------------
// File: unittest_math_transformtrs.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/transformtrs.h>
#include <framework/base/math/math.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFTransformTRS
// Description:	Test all FTransformTRS functionality
// ----------------------------------------------------------------
template <typename T>
static int TestFTransformTRS()
{
	const T Epsilon = T(0.0001);
	const T EpsilonLarge = T(0.001);
	const T Angle = FMath::Numbers<T>::PI_HALF;
	const FQuaternion<T> qX = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(1), T(0), T(0)), Angle);
	const FQuaternion<T> qY = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(1), T(0)), Angle);
	const FQuaternion<T> qZ = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), Angle);

	// ===== Default constructor =====

	FTransformTRS<T> tDefault;
	if (tDefault.GetPosition().x != T(0) || tDefault.GetPosition().y != T(0) || tDefault.GetPosition().z != T(0) || tDefault.GetPosition().w != T(1))
		return __LINE__;
	if (tDefault.GetScale() != T(1))
		return __LINE__;
	if (tDefault.GetOrientation().x != T(0) || tDefault.GetOrientation().y != T(0) || tDefault.GetOrientation().z != T(0) || tDefault.GetOrientation().w != T(1))
		return __LINE__;

	// ===== Constructor from position =====

	FTransformTRS<T> tFromPos(FVector4<T>(T(1), T(2), T(3), T(1)));
	if (tFromPos.GetPosition().x != T(1) || tFromPos.GetPosition().y != T(2) || tFromPos.GetPosition().z != T(3) || tFromPos.GetPosition().w != T(1))
		return __LINE__;
	if (tFromPos.GetScale() != T(1))
		return __LINE__;
	if (tFromPos.GetOrientation().x != T(0) || tFromPos.GetOrientation().y != T(0) || tFromPos.GetOrientation().z != T(0) || tFromPos.GetOrientation().w != T(1))
		return __LINE__;

	// ===== Constructor from orientation =====

	FTransformTRS<T> tFromOrient(qZ);
	if (tFromOrient.GetPosition().x != T(0) || tFromOrient.GetPosition().y != T(0) || tFromOrient.GetPosition().z != T(0))
		return __LINE__;
	if (tFromOrient.GetScale() != T(1))
		return __LINE__;
	if (FMath::Abs(tFromOrient.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tFromOrient.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tFromOrient.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tFromOrient.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// ===== Constructor from scale =====

	FTransformTRS<T> tFromScale(T(3));
	if (tFromScale.GetPosition().x != T(0) || tFromScale.GetPosition().y != T(0) || tFromScale.GetPosition().z != T(0))
		return __LINE__;
	if (tFromScale.GetScale() != T(3))
		return __LINE__;
	if (tFromScale.GetOrientation().x != T(0) || tFromScale.GetOrientation().y != T(0) || tFromScale.GetOrientation().z != T(0) || tFromScale.GetOrientation().w != T(1))
		return __LINE__;

	// ===== Constructor from position, orientation and scale =====

	FTransformTRS<T> tFull(FVector4<T>(T(3), T(4), T(5), T(1)), qZ, T(2));
	if (tFull.GetPosition().x != T(3) || tFull.GetPosition().y != T(4) || tFull.GetPosition().z != T(5) || tFull.GetPosition().w != T(1))
		return __LINE__;
	if (tFull.GetScale() != T(2))
		return __LINE__;
	if (FMath::Abs(tFull.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tFull.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tFull.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tFull.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// Default scale parameter should be 1
	FTransformTRS<T> tFullDefaultScale(FVector4<T>(T(1), T(0), T(0), T(1)), qY);
	if (tFullDefaultScale.GetScale() != T(1))
		return __LINE__;

	// ===== Constructor from FMatrix4x4 =====

	FTransformTRS<T> tOrig(FVector4<T>(T(7), T(-3), T(2), T(1)), qX, T(3));
	FMatrix4x4<T> MatFromOrig = tOrig.ToMatrix();
	FTransformTRS<T> tFromMat(MatFromOrig);

	if (FMath::Abs(tFromMat.GetPosition().x - T(7)) > EpsilonLarge ||
		FMath::Abs(tFromMat.GetPosition().y - T(-3)) > EpsilonLarge ||
		FMath::Abs(tFromMat.GetPosition().z - T(2)) > EpsilonLarge ||
		tFromMat.GetPosition().w != T(1))
		return __LINE__;
	if (FMath::Abs(tFromMat.GetScale() - T(3)) > EpsilonLarge)
		return __LINE__;

	const T DotBack =
		tFromMat.GetOrientation().x * qX.x +
		tFromMat.GetOrientation().y * qX.y +
		tFromMat.GetOrientation().z * qX.z +
		tFromMat.GetOrientation().w * qX.w;
	if (FMath::Abs(FMath::Abs(DotBack) - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== Constructor from FTransformTR =====

	FTransformTR<T> tBase(FVector4<T>(T(1), T(2), T(3), T(1)), qZ);
	FTransformTRS<T> tFromTransform(tBase);
	if (FMath::Abs(tFromTransform.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tFromTransform.GetPosition().y - T(2)) > Epsilon ||
		FMath::Abs(tFromTransform.GetPosition().z - T(3)) > Epsilon)
		return __LINE__;
	if (tFromTransform.GetScale() != T(1))
		return __LINE__;
	if (FMath::Abs(tFromTransform.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tFromTransform.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tFromTransform.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tFromTransform.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// ===== Copy constructor =====

	FTransformTRS<T> tCopy(tFull);
	if (tCopy.GetPosition().x != T(3) || tCopy.GetPosition().y != T(4) || tCopy.GetPosition().z != T(5) || tCopy.GetPosition().w != T(1))
		return __LINE__;
	if (tCopy.GetScale() != T(2))
		return __LINE__;
	if (FMath::Abs(tCopy.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tCopy.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tCopy.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tCopy.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// ===== operator = =====

	FTransformTRS<T> tAssign;
	tAssign = tFull;
	if (tAssign.GetPosition().x != T(3) || tAssign.GetPosition().y != T(4) || tAssign.GetPosition().z != T(5))
		return __LINE__;
	if (tAssign.GetScale() != T(2))
		return __LINE__;
	if (FMath::Abs(tAssign.GetOrientation().w - tFull.GetOrientation().w) > Epsilon)
		return __LINE__;

	// ===== operator * (composition) =====

	// Identity * t = t
	FTransformTRS<T> tCompA(FVector4<T>(T(1), T(0), T(0), T(1)), FQuaternion<T>::ConstructIdentity(), T(2));
	FTransformTRS<T> tIdentComp = FTransformTRS<T>::ConstructIdentity();
	FTransformTRS<T> tCompResult = tIdentComp * tCompA;
	if (FMath::Abs(tCompResult.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tCompResult.GetPosition().y - T(0)) > Epsilon ||
		FMath::Abs(tCompResult.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(tCompResult.GetScale() - T(2)) > Epsilon)
		return __LINE__;

	// t * Identity = t
	FTransformTRS<T> tCompResult2 = tCompA * tIdentComp;
	if (FMath::Abs(tCompResult2.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tCompResult2.GetPosition().y - T(0)) > Epsilon ||
		FMath::Abs(tCompResult2.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(tCompResult2.GetScale() - T(2)) > Epsilon)
		return __LINE__;

	// Composition of two pure translations: (1,0,0) * (0,2,0) = (1,2,0)
	FTransformTRS<T> tT1(FVector4<T>(T(1), T(0), T(0), T(1)));
	FTransformTRS<T> tT2(FVector4<T>(T(0), T(2), T(0), T(1)));
	FTransformTRS<T> tT1T2 = tT1 * tT2;
	if (FMath::Abs(tT1T2.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tT1T2.GetPosition().y - T(2)) > Epsilon ||
		FMath::Abs(tT1T2.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;

	// Scales multiply: (s=2) * (s=3) = (s=6)
	FTransformTRS<T> tS2(T(2));
	FTransformTRS<T> tS3(T(3));
	FTransformTRS<T> tS6 = tS2 * tS3;
	if (FMath::Abs(tS6.GetScale() - T(6)) > Epsilon)
		return __LINE__;

	// Scale also applies to the Other position during composition:
	// (pos=0, rot=id, s=2) * (pos=(1,0,0), rot=id, s=1)
	// Result pos = 0 + id*(2*(1,0,0)) = (2,0,0), scale = 2
	FTransformTRS<T> tScalePos(FVector4<T>(T(0), T(0), T(0)), FQuaternion<T>::ConstructIdentity(), T(2));
	FTransformTRS<T> tPosOnly(FVector4<T>(T(1), T(0), T(0)));
	FTransformTRS<T> tScalePosResult = tScalePos * tPosOnly;
	if (FMath::Abs(tScalePosResult.GetPosition().x - T(2)) > Epsilon ||
		FMath::Abs(tScalePosResult.GetPosition().y - T(0)) > Epsilon ||
		FMath::Abs(tScalePosResult.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;

	// Composition should match chained matrix multiplication
	FTransformTRS<T> tChainA(FVector4<T>(T(2), T(0), T(0), T(1)), qZ, T(2));
	FTransformTRS<T> tChainB(FVector4<T>(T(0), T(3), T(0), T(1)), qY, T(3));
	FTransformTRS<T> tChainAB = tChainA * tChainB;
	FMatrix4x4<T> mChainAB = tChainA.ToMatrix() * tChainB.ToMatrix();
	FVector4<T> vChain(T(1), T(1), T(1), T(1));
	FVector4<T> ByComposedTransform = tChainAB.TransformPoint(vChain);
	FVector4<T> ByChainedMatrix = mChainAB * vChain;
	if (FMath::Abs(ByComposedTransform.x - ByChainedMatrix.x) > EpsilonLarge ||
		FMath::Abs(ByComposedTransform.y - ByChainedMatrix.y) > EpsilonLarge ||
		FMath::Abs(ByComposedTransform.z - ByChainedMatrix.z) > EpsilonLarge)
		return __LINE__;

	// ===== operator *= =====

	FTransformTRS<T> tMulAssign(FVector4<T>(T(1), T(0), T(0), T(1)), FQuaternion<T>::ConstructIdentity(), T(2));
	FTransformTRS<T> tMulAssignB(FVector4<T>(T(0), T(1), T(0), T(1)), FQuaternion<T>::ConstructIdentity(), T(3));
	tMulAssign *= tMulAssignB;
	// pos = (1,0,0) + id*(2*(0,1,0)) = (1,2,0), scale = 6
	if (FMath::Abs(tMulAssign.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tMulAssign.GetPosition().y - T(2)) > Epsilon ||
		FMath::Abs(tMulAssign.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(tMulAssign.GetScale() - T(6)) > Epsilon)
		return __LINE__;

	// ===== operator == and != =====

	FTransformTRS<T> tA(FVector4<T>(T(1), T(2), T(3), T(1)), FQuaternion<T>::ConstructIdentity(), T(4));
	FTransformTRS<T> tB(FVector4<T>(T(1), T(2), T(3), T(1)), FQuaternion<T>::ConstructIdentity(), T(4));
	FTransformTRS<T> tC(FVector4<T>(T(9), T(2), T(3), T(1)), FQuaternion<T>::ConstructIdentity(), T(4));
	FTransformTRS<T> tD(FVector4<T>(T(1), T(2), T(3), T(1)), FQuaternion<T>::ConstructIdentity(), T(5)); // different scale
	if (!(tA == tB))
		return __LINE__;
	if (tA == tC)
		return __LINE__;
	if (tA == tD)
		return __LINE__;
	if (tA != tB)
		return __LINE__;
	if (!(tA != tC))
		return __LINE__;
	if (!(tA != tD))
		return __LINE__;

	// ===== TransformPoint =====

	// Identity transform should not change the point
	FTransformTRS<T> tIdentPoint = FTransformTRS<T>::ConstructIdentity();
	FVector4<T> Point(T(1), T(2), T(3), T(1));
	FVector4<T> ResultPoint = tIdentPoint.TransformPoint(Point);
	if (FMath::Abs(ResultPoint.x - T(1)) > Epsilon ||
		FMath::Abs(ResultPoint.y - T(2)) > Epsilon ||
		FMath::Abs(ResultPoint.z - T(3)) > Epsilon ||
		ResultPoint.w != T(1))
		return __LINE__;

	// Scale only: scale=2 should double the point coordinates
	FTransformTRS<T> tScale2(T(2));
	FVector4<T> ResultScale = tScale2.TransformPoint(FVector4<T>(T(1), T(2), T(3), T(1)));
	if (FMath::Abs(ResultScale.x - T(2)) > Epsilon ||
		FMath::Abs(ResultScale.y - T(4)) > Epsilon ||
		FMath::Abs(ResultScale.z - T(6)) > Epsilon ||
		ResultScale.w != T(1))
		return __LINE__;

	// Translation only
	FTransformTRS<T> tTrans(FVector4<T>(T(5), T(0), T(0), T(1)));
	FVector4<T> ResultTrans = tTrans.TransformPoint(FVector4<T>(T(1), T(0), T(0), T(1)));
	if (FMath::Abs(ResultTrans.x - T(6)) > Epsilon ||
		FMath::Abs(ResultTrans.y - T(0)) > Epsilon ||
		FMath::Abs(ResultTrans.z - T(0)) > Epsilon ||
		ResultTrans.w != T(1))
		return __LINE__;

	// Rotation only (90 degrees around Z: X axis -> Y axis)
	FTransformTRS<T> tRot(qZ);
	FVector4<T> ResultRot = tRot.TransformPoint(FVector4<T>(T(1), T(0), T(0), T(1)));
	if (FMath::Abs(ResultRot.x - T(0)) > Epsilon ||
		FMath::Abs(ResultRot.y - T(1)) > Epsilon ||
		FMath::Abs(ResultRot.z - T(0)) > Epsilon ||
		ResultRot.w != T(1))
		return __LINE__;

	// Scale + rotation: scale=2, rot=90Z, point=(1,0,0)
	// result = rot * (2*(1,0,0)) = rot*(2,0,0) = (0,2,0)
	FTransformTRS<T> tScaleRot(FVector4<T>(T(0), T(0), T(0)), qZ, T(2));
	FVector4<T> ResultScaleRot = tScaleRot.TransformPoint(FVector4<T>(T(1), T(0), T(0), T(1)));
	if (FMath::Abs(ResultScaleRot.x - T(0)) > Epsilon ||
		FMath::Abs(ResultScaleRot.y - T(2)) > Epsilon ||
		FMath::Abs(ResultScaleRot.z - T(0)) > Epsilon ||
		ResultScaleRot.w != T(1))
		return __LINE__;

	// Scale + rotation + translation: scale=2, rot=90Z, pos=(5,0,0), point=(1,0,0)
	// result = rot*(2*(1,0,0)) + (5,0,0) = (0,2,0) + (5,0,0) = (5,2,0)
	FTransformTRS<T> tFull3(FVector4<T>(T(5), T(0), T(0), T(1)), qZ, T(2));
	FVector4<T> ResultFull3 = tFull3.TransformPoint(FVector4<T>(T(1), T(0), T(0), T(1)));
	if (FMath::Abs(ResultFull3.x - T(5)) > Epsilon ||
		FMath::Abs(ResultFull3.y - T(2)) > Epsilon ||
		FMath::Abs(ResultFull3.z - T(0)) > Epsilon ||
		ResultFull3.w != T(1))
		return __LINE__;

	// TransformPoint should agree with ToMatrix
	FTransformTRS<T> tMatCheck(FVector4<T>(T(1), T(2), T(3), T(1)), qZ, T(2));
	FMatrix4x4<T> mMatCheck = tMatCheck.ToMatrix();
	FVector4<T> TestPoint(T(4), T(5), T(6), T(1));
	FVector4<T> ByTransform = tMatCheck.TransformPoint(TestPoint);
	FVector4<T> ByMatrix = mMatCheck * TestPoint;
	if (FMath::Abs(ByTransform.x - ByMatrix.x) > EpsilonLarge ||
		FMath::Abs(ByTransform.y - ByMatrix.y) > EpsilonLarge ||
		FMath::Abs(ByTransform.z - ByMatrix.z) > EpsilonLarge)
		return __LINE__;

	// ===== TransformDirection =====

	// Identity transform should not change the direction
	FVector4<T> ResultDir = tIdentPoint.TransformDirection(FVector4<T>(T(1), T(0), T(0), T(0)));
	if (FMath::Abs(ResultDir.x - T(1)) > Epsilon ||
		FMath::Abs(ResultDir.y - T(0)) > Epsilon ||
		FMath::Abs(ResultDir.z - T(0)) > Epsilon)
		return __LINE__;

	// Scale: scale=3, direction=(1,0,0) -> (3,0,0)
	FTransformTRS<T> tScale3(T(3));
	FVector4<T> ResultDirScale = tScale3.TransformDirection(FVector4<T>(T(1), T(0), T(0), T(0)));
	if (FMath::Abs(ResultDirScale.x - T(3)) > Epsilon ||
		FMath::Abs(ResultDirScale.y - T(0)) > Epsilon ||
		FMath::Abs(ResultDirScale.z - T(0)) > Epsilon)
		return __LINE__;

	// Scale + rotation (90 around Z): scale=3, direction=(1,0,0) -> rot*(3,0,0) = (0,3,0)
	FTransformTRS<T> tScaleRot2(FVector4<T>(T(0), T(0), T(0)), qZ, T(3));
	FVector4<T> ResultDirScaleRot = tScaleRot2.TransformDirection(FVector4<T>(T(1), T(0), T(0), T(0)));
	if (FMath::Abs(ResultDirScaleRot.x - T(0)) > Epsilon ||
		FMath::Abs(ResultDirScaleRot.y - T(3)) > Epsilon ||
		FMath::Abs(ResultDirScaleRot.z - T(0)) > Epsilon)
		return __LINE__;

	// TransformDirection should ignore translation
	FTransformTRS<T> tDirWithTrans(FVector4<T>(T(100), T(200), T(300), T(1)), qZ, T(1));
	FVector4<T> ResultDirNoTrans = tDirWithTrans.TransformDirection(FVector4<T>(T(1), T(0), T(0), T(0)));
	if (FMath::Abs(ResultDirNoTrans.x - T(0)) > Epsilon ||
		FMath::Abs(ResultDirNoTrans.y - T(1)) > Epsilon ||
		FMath::Abs(ResultDirNoTrans.z - T(0)) > Epsilon)
		return __LINE__;

	// ===== SetPosition / SetOrientation / SetScale =====

	// SetPosition should preserve existing scale
	FTransformTRS<T> tSet(FVector4<T>(T(0), T(0), T(0)), FQuaternion<T>::ConstructIdentity(), T(5));
	tSet.SetPosition(FVector4<T>(T(10), T(20), T(30), T(99)));
	if (tSet.GetPosition().x != T(10) || tSet.GetPosition().y != T(20) || tSet.GetPosition().z != T(30) || tSet.GetPosition().w != T(1))
		return __LINE__;
	if (tSet.GetScale() != T(5)) // scale must be preserved
		return __LINE__;

	tSet.SetOrientation(qZ);
	if (FMath::Abs(tSet.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tSet.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tSet.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tSet.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	tSet.SetScale(T(7));
	if (tSet.GetScale() != T(7))
		return __LINE__;
	// SetScale should not change position
	if (tSet.GetPosition().x != T(10) || tSet.GetPosition().y != T(20) || tSet.GetPosition().z != T(30))
		return __LINE__;

	// ===== GetPositionScale =====

	FTransformTRS<T> tPosScale(FVector4<T>(T(1), T(2), T(3), T(1)), qZ, T(4));
	const FVector4<T>& raw = tPosScale.GetPositionScale();
	if (raw.x != T(1) || raw.y != T(2) || raw.z != T(3) || raw.w != T(4))
		return __LINE__;

	// ===== GetRightAxis / GetUpAxis / GetForwardAxis =====

	// Identity: axes should be (1,0,0), (0,1,0), (0,0,1) regardless of scale
	FTransformTRS<T> tAxes = FTransformTRS<T>::ConstructIdentity();
	FVector4<T> Right = tAxes.GetRightAxis();
	FVector4<T> Up = tAxes.GetUpAxis();
	FVector4<T> Forward = tAxes.GetForwardAxis();

	if (FMath::Abs(Right.x - T(1)) > Epsilon || FMath::Abs(Right.y) > Epsilon || FMath::Abs(Right.z) > Epsilon)
		return __LINE__;
	if (FMath::Abs(Up.x) > Epsilon || FMath::Abs(Up.y - T(1)) > Epsilon || FMath::Abs(Up.z) > Epsilon)
		return __LINE__;
	if (FMath::Abs(Forward.x) > Epsilon || FMath::Abs(Forward.y) > Epsilon || FMath::Abs(Forward.z - T(1)) > Epsilon)
		return __LINE__;

	// After 90 degree rotation around Z: right=(0,1,0), up=(-1,0,0), forward=(0,0,1)
	// Scale should not affect the returned axes
	FTransformTRS<T> tAxesZ(FVector4<T>(T(0), T(0), T(0)), qZ, T(5));
	FVector4<T> RightZ = tAxesZ.GetRightAxis();
	FVector4<T> UpZ = tAxesZ.GetUpAxis();
	FVector4<T> ForwardZ = tAxesZ.GetForwardAxis();

	if (FMath::Abs(RightZ.x - T(0)) > Epsilon || FMath::Abs(RightZ.y - T(1)) > Epsilon || FMath::Abs(RightZ.z - T(0)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(UpZ.x - T(-1)) > Epsilon || FMath::Abs(UpZ.y - T(0)) > Epsilon || FMath::Abs(UpZ.z - T(0)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(ForwardZ.x - T(0)) > Epsilon || FMath::Abs(ForwardZ.y - T(0)) > Epsilon || FMath::Abs(ForwardZ.z - T(1)) > Epsilon)
		return __LINE__;

	// ===== ToMatrix =====

	// Identity transform should produce identity matrix
	FMatrix4x4<T> IdentMat = FTransformTRS<T>::ConstructIdentity().ToMatrix();
	if (FMath::Abs(IdentMat[0][0] - T(1)) > Epsilon || FMath::Abs(IdentMat[0][1]) > Epsilon || FMath::Abs(IdentMat[0][2]) > Epsilon)
		return __LINE__;
	if (FMath::Abs(IdentMat[1][0]) > Epsilon || FMath::Abs(IdentMat[1][1] - T(1)) > Epsilon || FMath::Abs(IdentMat[1][2]) > Epsilon)
		return __LINE__;
	if (FMath::Abs(IdentMat[2][0]) > Epsilon || FMath::Abs(IdentMat[2][1]) > Epsilon || FMath::Abs(IdentMat[2][2] - T(1)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(IdentMat[3][0]) > Epsilon || FMath::Abs(IdentMat[3][1]) > Epsilon || FMath::Abs(IdentMat[3][2]) > Epsilon || FMath::Abs(IdentMat[3][3] - T(1)) > Epsilon)
		return __LINE__;

	// Scale=2 identity should produce a uniform scale matrix: diag(2,2,2,1)
	FMatrix4x4<T> ScaleMat = FTransformTRS<T>(T(2)).ToMatrix();
	if (FMath::Abs(ScaleMat[0][0] - T(2)) > Epsilon || FMath::Abs(ScaleMat[0][1]) > Epsilon || FMath::Abs(ScaleMat[0][2]) > Epsilon)
		return __LINE__;
	if (FMath::Abs(ScaleMat[1][0]) > Epsilon || FMath::Abs(ScaleMat[1][1] - T(2)) > Epsilon || FMath::Abs(ScaleMat[1][2]) > Epsilon)
		return __LINE__;
	if (FMath::Abs(ScaleMat[2][0]) > Epsilon || FMath::Abs(ScaleMat[2][1]) > Epsilon || FMath::Abs(ScaleMat[2][2] - T(2)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(ScaleMat[3][3] - T(1)) > Epsilon)
		return __LINE__;

	// Translation should appear in column 3
	FMatrix4x4<T> TransMat = FTransformTRS<T>(FVector4<T>(T(7), T(8), T(9), T(1))).ToMatrix();
	if (FMath::Abs(TransMat[3][0] - T(7)) > Epsilon ||
		FMath::Abs(TransMat[3][1] - T(8)) > Epsilon ||
		FMath::Abs(TransMat[3][2] - T(9)) > Epsilon)
		return __LINE__;

	// ===== ConstructIdentity =====

	FTransformTRS<T> tIdent = FTransformTRS<T>::ConstructIdentity();
	if (tIdent.GetPosition().x != T(0) || tIdent.GetPosition().y != T(0) || tIdent.GetPosition().z != T(0) || tIdent.GetPosition().w != T(1))
		return __LINE__;
	if (tIdent.GetScale() != T(1))
		return __LINE__;
	if (tIdent.GetOrientation().x != T(0) || tIdent.GetOrientation().y != T(0) || tIdent.GetOrientation().z != T(0) || tIdent.GetOrientation().w != T(1))
		return __LINE__;

	// ===== ConstructFromMatrix =====

	FTransformTRS<T> tFromMatDirect = FTransformTRS<T>::ConstructFromMatrix(MatFromOrig);
	if (FMath::Abs(tFromMatDirect.GetPosition().x - T(7)) > EpsilonLarge ||
		FMath::Abs(tFromMatDirect.GetPosition().y - T(-3)) > EpsilonLarge ||
		FMath::Abs(tFromMatDirect.GetPosition().z - T(2)) > EpsilonLarge ||
		tFromMatDirect.GetPosition().w != T(1))
		return __LINE__;
	if (FMath::Abs(tFromMatDirect.GetScale() - T(3)) > EpsilonLarge)
		return __LINE__;

	const T DotDirect =
		tFromMatDirect.GetOrientation().x * qX.x +
		tFromMatDirect.GetOrientation().y * qX.y +
		tFromMatDirect.GetOrientation().z * qX.z +
		tFromMatDirect.GetOrientation().w * qX.w;
	if (FMath::Abs(FMath::Abs(DotDirect) - T(1)) > EpsilonLarge)
		return __LINE__;

	// Scale=1 ConstructFromMatrix should match FTransformTR::ConstructFromMatrix
	FTransformTR<T> tBaseOrig(FVector4<T>(T(1), T(2), T(3), T(1)), qY);
	FMatrix4x4<T> mBaseOrig = tBaseOrig.ToMatrix();
	FTransformTRS<T> tSFromBase = FTransformTRS<T>::ConstructFromMatrix(mBaseOrig);
	if (FMath::Abs(tSFromBase.GetScale() - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== Inverse =====

	// Inverse of identity is identity
	FTransformTRS<T> tInvIdent = FTransformTRS<T>::Inverse(FTransformTRS<T>::ConstructIdentity());
	if (FMath::Abs(tInvIdent.GetPosition().x) > Epsilon ||
		FMath::Abs(tInvIdent.GetPosition().y) > Epsilon ||
		FMath::Abs(tInvIdent.GetPosition().z) > Epsilon)
		return __LINE__;
	if (FMath::Abs(tInvIdent.GetScale() - T(1)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(tInvIdent.GetOrientation().w - T(1)) > Epsilon)
		return __LINE__;

	// Inverse of scale=2 should give scale=0.5
	FTransformTRS<T> tInvScale = FTransformTRS<T>::Inverse(FTransformTRS<T>(T(2)));
	if (FMath::Abs(tInvScale.GetScale() - T(0.5)) > Epsilon)
		return __LINE__;

	// t * Inverse(t) = Identity
	FTransformTRS<T> tInvTest(FVector4<T>(T(3), T(-1), T(2), T(1)), qZ, T(2));
	FTransformTRS<T> tInvTestInv = FTransformTRS<T>::Inverse(tInvTest);
	FTransformTRS<T> tShouldBeIdent = tInvTest * tInvTestInv;

	if (FMath::Abs(tShouldBeIdent.GetPosition().x) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetPosition().y) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetPosition().z) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(tShouldBeIdent.GetScale() - T(1)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(FMath::Abs(tShouldBeIdent.GetOrientation().w) - T(1)) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetOrientation().x) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetOrientation().y) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetOrientation().z) > EpsilonLarge)
		return __LINE__;

	// Inverse(t) * t = Identity
	FTransformTRS<T> tShouldBeIdent2 = tInvTestInv * tInvTest;
	if (FMath::Abs(tShouldBeIdent2.GetPosition().x) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent2.GetPosition().y) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent2.GetPosition().z) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(tShouldBeIdent2.GetScale() - T(1)) > EpsilonLarge)
		return __LINE__;

	// TransformPoint with inverse should undo the original transform
	FTransformTRS<T> tInvFull(FVector4<T>(T(1), T(2), T(3), T(1)), qZ, T(2));
	FTransformTRS<T> tInvFullInv = FTransformTRS<T>::Inverse(tInvFull);
	FVector4<T> OrigPoint(T(4), T(5), T(6), T(1));
	FVector4<T> Transformed = tInvFull.TransformPoint(OrigPoint);
	FVector4<T> Restored = tInvFullInv.TransformPoint(Transformed);

	if (FMath::Abs(Restored.x - OrigPoint.x) > EpsilonLarge ||
		FMath::Abs(Restored.y - OrigPoint.y) > EpsilonLarge ||
		FMath::Abs(Restored.z - OrigPoint.z) > EpsilonLarge)
		return __LINE__;

	// ===== Lerp =====

	FTransformTRS<T> tLerpA(FVector4<T>(T(0), T(0), T(0), T(1)), FQuaternion<T>::ConstructIdentity(), T(1));
	FTransformTRS<T> tLerpB(FVector4<T>(T(10), T(0), T(0), T(1)), qZ, T(3));

	// At t=0 should equal A
	FTransformTRS<T> tLerp0 = FTransformTRS<T>::Lerp(tLerpA, tLerpB, T(0));
	if (FMath::Abs(tLerp0.GetPosition().x - T(0)) > EpsilonLarge ||
		FMath::Abs(tLerp0.GetScale() - T(1)) > EpsilonLarge ||
		FMath::Abs(tLerp0.GetOrientation().w - T(1)) > EpsilonLarge)
		return __LINE__;

	// At t=1 should equal B
	FTransformTRS<T> tLerp1 = FTransformTRS<T>::Lerp(tLerpA, tLerpB, T(1));
	if (FMath::Abs(tLerp1.GetPosition().x - T(10)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(tLerp1.GetScale() - T(3)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(FMath::Abs(
			tLerp1.GetOrientation().x * qZ.x +
			tLerp1.GetOrientation().y * qZ.y +
			tLerp1.GetOrientation().z * qZ.z +
			tLerp1.GetOrientation().w * qZ.w
		) - T(1)) > EpsilonLarge)
		return __LINE__;

	// At t=0.5: position and scale should be midpoint
	FTransformTRS<T> tLerpHalf = FTransformTRS<T>::Lerp(tLerpA, tLerpB, T(0.5));
	if (FMath::Abs(tLerpHalf.GetPosition().x - T(5)) > EpsilonLarge ||
		FMath::Abs(tLerpHalf.GetPosition().y - T(0)) > EpsilonLarge ||
		FMath::Abs(tLerpHalf.GetPosition().z - T(0)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(tLerpHalf.GetScale() - T(2)) > EpsilonLarge)
		return __LINE__;

	// Orientation should be normalized
	if (FMath::Abs(FQuaternion<T>::Magnitude(tLerpHalf.GetOrientation()) - T(1)) > EpsilonLarge)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Test registration functions
// ----------------------------------------------------------------

static int FUnitTest_FTransformTRS_float32()
{
	return TestFTransformTRS<float32>();
}
F_UNITTEST_REGISTER("FTransformTRS", "float32", FUnitTest_FTransformTRS_float32);

static int FUnitTest_FTransformTRS_float64()
{
	return TestFTransformTRS<float64>();
}
F_UNITTEST_REGISTER("FTransformTRS", "float64", FUnitTest_FTransformTRS_float64);
