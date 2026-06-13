// ----------------------------------------------------------------
// File: unittest_math_transformtr.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/transformtr.h>
#include <framework/base/math/math.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFTransformTR
// Description:	Test all FTransformTR functionality
// ----------------------------------------------------------------
template <typename T>
static int TestFTransformTR()
{
	const T Epsilon = T(0.0001);
	const T EpsilonLarge = T(0.001);
	const T Angle = FMath::Numbers<T>::PI_HALF;
	const FQuaternion<T> qX = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(1), T(0), T(0)), Angle);
	const FQuaternion<T> qY = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(1), T(0)), Angle);
	const FQuaternion<T> qZ = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), Angle);

	// ===== Default constructor =====

	FTransformTR<T> tDefault;
	if (tDefault.GetPosition().x != T(0) || tDefault.GetPosition().y != T(0) || tDefault.GetPosition().z != T(0) || tDefault.GetPosition().w != T(1))
		return __LINE__;
	if (tDefault.GetOrientation().x != T(0) || tDefault.GetOrientation().y != T(0) || tDefault.GetOrientation().z != T(0) || tDefault.GetOrientation().w != T(1))
		return __LINE__;

	// ===== Constructor from position =====

	FTransformTR<T> tFromPos(FVector4<T>(T(1), T(2), T(3), T(1)));
	if (tFromPos.GetPosition().x != T(1) || tFromPos.GetPosition().y != T(2) || tFromPos.GetPosition().z != T(3) || tFromPos.GetPosition().w != T(1))
		return __LINE__;
	if (tFromPos.GetOrientation().x != T(0) || tFromPos.GetOrientation().y != T(0) || tFromPos.GetOrientation().z != T(0) || tFromPos.GetOrientation().w != T(1))
		return __LINE__;

	// w should always be forced to 1, even if input has different w
	FTransformTR<T> tFromPosWeird(FVector4<T>(T(5), T(6), T(7), T(99)));
	if (tFromPosWeird.GetPosition().w != T(1))
		return __LINE__;

	// ===== Constructor from orientation =====

	FTransformTR<T> tFromOrient(qZ);
	if (tFromOrient.GetPosition().x != T(0) || tFromOrient.GetPosition().y != T(0) || tFromOrient.GetPosition().z != T(0))
		return __LINE__;
	if (FMath::Abs(tFromOrient.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tFromOrient.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tFromOrient.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tFromOrient.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// ===== Constructor from position and orientation =====

	FTransformTR<T> tFull(FVector4<T>(T(3), T(4), T(5), T(1)), qZ);
	if (tFull.GetPosition().x != T(3) || tFull.GetPosition().y != T(4) || tFull.GetPosition().z != T(5) || tFull.GetPosition().w != T(1))
		return __LINE__;
	if (FMath::Abs(tFull.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tFull.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tFull.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tFull.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// ===== Constructor from FMatrix4x4 =====

	// Build a transform, convert to matrix, then back
	FTransformTR<T> tOrig(FVector4<T>(T(7), T(-3), T(2), T(1)), qX);
	FMatrix4x4<T> MatFromOrig = tOrig.ToMatrix();
	FTransformTR<T> tFromMat(MatFromOrig);

	if (FMath::Abs(tFromMat.GetPosition().x - T(7)) > EpsilonLarge ||
		FMath::Abs(tFromMat.GetPosition().y - T(-3)) > EpsilonLarge ||
		FMath::Abs(tFromMat.GetPosition().z - T(2)) > EpsilonLarge ||
		tFromMat.GetPosition().w != T(1))
		return __LINE__;

	// Extracted quaternion may be negated (both represent the same rotation)
	const T DotBack =
		tFromMat.GetOrientation().x * qX.x +
		tFromMat.GetOrientation().y * qX.y +
		tFromMat.GetOrientation().z * qX.z +
		tFromMat.GetOrientation().w * qX.w;
	if (FMath::Abs(FMath::Abs(DotBack) - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== Copy constructor =====

	FTransformTR<T> tCopy(tFull);
	if (tCopy.GetPosition().x != T(3) || tCopy.GetPosition().y != T(4) || tCopy.GetPosition().z != T(5) || tCopy.GetPosition().w != T(1))
		return __LINE__;
	if (FMath::Abs(tCopy.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tCopy.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tCopy.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tCopy.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// ===== operator = =====

	FTransformTR<T> tAssign;
	tAssign = tFull;
	if (tAssign.GetPosition().x != T(3) || tAssign.GetPosition().y != T(4) || tAssign.GetPosition().z != T(5))
		return __LINE__;
	if (FMath::Abs(tAssign.GetOrientation().w - tFull.GetOrientation().w) > Epsilon)
		return __LINE__;

	// ===== operator * (composition) =====

	// Identity * t = t
	FTransformTR<T> tCompA(FVector4<T>(T(1), T(0), T(0), T(1)), FQuaternion<T>::ConstructIdentity());
	FTransformTR<T> tIdentComp = FTransformTR<T>::ConstructIdentity();
	FTransformTR<T> tCompResult = tIdentComp * tCompA;
	if (FMath::Abs(tCompResult.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tCompResult.GetPosition().y - T(0)) > Epsilon ||
		FMath::Abs(tCompResult.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;

	// t * Identity = t
	FTransformTR<T> tCompResult2 = tCompA * tIdentComp;
	if (FMath::Abs(tCompResult2.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tCompResult2.GetPosition().y - T(0)) > Epsilon ||
		FMath::Abs(tCompResult2.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;

	// Composition of two pure translations: (1,0,0) * (0,2,0) = (1,2,0)
	FTransformTR<T> tT1(FVector4<T>(T(1), T(0), T(0), T(1)));
	FTransformTR<T> tT2(FVector4<T>(T(0), T(2), T(0), T(1)));
	FTransformTR<T> tT1T2 = tT1 * tT2;
	if (FMath::Abs(tT1T2.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tT1T2.GetPosition().y - T(2)) > Epsilon ||
		FMath::Abs(tT1T2.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;

	// Composition of two rotations: same as multiplying quaternions
	FTransformTR<T> tRZ(qZ);
	FTransformTR<T> tRY(qY);
	FTransformTR<T> tRZY = tRZ * tRY;
	FQuaternion<T> qZY = qZ * qY;
	if (FMath::Abs(tRZY.GetOrientation().x - qZY.x) > Epsilon ||
		FMath::Abs(tRZY.GetOrientation().y - qZY.y) > Epsilon ||
		FMath::Abs(tRZY.GetOrientation().z - qZY.z) > Epsilon ||
		FMath::Abs(tRZY.GetOrientation().w - qZY.w) > Epsilon)
		return __LINE__;

	// Composition should match chained matrix multiplication
	FTransformTR<T> tChainA(FVector4<T>(T(2), T(0), T(0), T(1)), qZ);
	FTransformTR<T> tChainB(FVector4<T>(T(0), T(3), T(0), T(1)), qY);
	FTransformTR<T> tChainAB = tChainA * tChainB;
	FMatrix4x4<T> mChainAB = tChainA.ToMatrix() * tChainB.ToMatrix();
	FVector4<T> vChain(T(1), T(1), T(1), T(1));
	FVector4<T> ByComposedTransform = tChainAB.TransformPoint(vChain);
	FVector4<T> ByChainedMatrix = mChainAB * vChain;
	if (FMath::Abs(ByComposedTransform.x - ByChainedMatrix.x) > EpsilonLarge ||
		FMath::Abs(ByComposedTransform.y - ByChainedMatrix.y) > EpsilonLarge ||
		FMath::Abs(ByComposedTransform.z - ByChainedMatrix.z) > EpsilonLarge)
		return __LINE__;

	// ===== operator *= =====

	FTransformTR<T> tMulAssign(FVector4<T>(T(1), T(0), T(0), T(1)));
	FTransformTR<T> tMulAssignB(FVector4<T>(T(0), T(1), T(0), T(1)));
	tMulAssign *= tMulAssignB;
	if (FMath::Abs(tMulAssign.GetPosition().x - T(1)) > Epsilon ||
		FMath::Abs(tMulAssign.GetPosition().y - T(1)) > Epsilon ||
		FMath::Abs(tMulAssign.GetPosition().z - T(0)) > Epsilon)
		return __LINE__;

	// ===== operator == and != =====

	FTransformTR<T> tA(FVector4<T>(T(1), T(2), T(3), T(1)), FQuaternion<T>::ConstructIdentity());
	FTransformTR<T> tB(FVector4<T>(T(1), T(2), T(3), T(1)), FQuaternion<T>::ConstructIdentity());
	FTransformTR<T> tC(FVector4<T>(T(9), T(2), T(3), T(1)), FQuaternion<T>::ConstructIdentity());
	if (!(tA == tB))
		return __LINE__;
	if (tA == tC)
		return __LINE__;
	if (tA != tB)
		return __LINE__;
	if (!(tA != tC))
		return __LINE__;

	// ===== TransformPoint =====

	// Identity transform should not change the point
	FTransformTR<T> tIdentPoint = FTransformTR<T>::ConstructIdentity();
	FVector4<T> Point(T(1), T(2), T(3), T(1));
	FVector4<T> ResultPoint = tIdentPoint.TransformPoint(Point);
	if (FMath::Abs(ResultPoint.x - T(1)) > Epsilon ||
		FMath::Abs(ResultPoint.y - T(2)) > Epsilon ||
		FMath::Abs(ResultPoint.z - T(3)) > Epsilon ||
		ResultPoint.w != T(1))
		return __LINE__;

	// Translation only
	FTransformTR<T> tTrans(FVector4<T>(T(5), T(0), T(0), T(1)));
	FVector4<T> ResultTrans = tTrans.TransformPoint(FVector4<T>(T(1), T(0), T(0), T(1)));
	if (FMath::Abs(ResultTrans.x - T(6)) > Epsilon ||
		FMath::Abs(ResultTrans.y - T(0)) > Epsilon ||
		FMath::Abs(ResultTrans.z - T(0)) > Epsilon ||
		ResultTrans.w != T(1))
		return __LINE__;

	// Rotation only (90 degrees around Z: X axis -> Y axis)
	FTransformTR<T> tRot(qZ);
	FVector4<T> ResultRot = tRot.TransformPoint(FVector4<T>(T(1), T(0), T(0), T(1)));
	if (FMath::Abs(ResultRot.x - T(0)) > Epsilon ||
		FMath::Abs(ResultRot.y - T(1)) > Epsilon ||
		FMath::Abs(ResultRot.z - T(0)) > Epsilon ||
		ResultRot.w != T(1))
		return __LINE__;

	// Rotation + translation: rotate (1,0,0) by 90 around Z -> (0,1,0), then translate by (5,0,0) -> (5,1,0)
	FTransformTR<T> tRotTrans(FVector4<T>(T(5), T(0), T(0), T(1)), qZ);
	FVector4<T> ResultRotTrans = tRotTrans.TransformPoint(FVector4<T>(T(1), T(0), T(0), T(1)));
	if (FMath::Abs(ResultRotTrans.x - T(5)) > Epsilon ||
		FMath::Abs(ResultRotTrans.y - T(1)) > Epsilon ||
		FMath::Abs(ResultRotTrans.z - T(0)) > Epsilon ||
		ResultRotTrans.w != T(1))
		return __LINE__;

	// ===== TransformDirection =====

	// Identity transform should not change the direction
	FVector4<T> ResultDir = tIdentPoint.TransformDirection(FVector4<T>(T(1), T(0), T(0), T(0)));
	if (FMath::Abs(ResultDir.x - T(1)) > Epsilon ||
		FMath::Abs(ResultDir.y - T(0)) > Epsilon ||
		FMath::Abs(ResultDir.z - T(0)) > Epsilon ||
		FMath::Abs(ResultDir.w - T(0)) > Epsilon)
		return __LINE__;

	// 90 degree rotation around Z: (1,0,0) -> (0,1,0)
	FVector4<T> ResultDirRot = tRot.TransformDirection(FVector4<T>(T(1), T(0), T(0), T(0)));
	if (FMath::Abs(ResultDirRot.x - T(0)) > Epsilon ||
		FMath::Abs(ResultDirRot.y - T(1)) > Epsilon ||
		FMath::Abs(ResultDirRot.z - T(0)) > Epsilon ||
		FMath::Abs(ResultDirRot.w - T(0)) > Epsilon)
		return __LINE__;

	// TransformDirection should ignore translation
	FTransformTR<T> tDirWithTrans(FVector4<T>(T(100), T(200), T(300), T(1)), qZ);
	FVector4<T> ResultDirNoTrans = tDirWithTrans.TransformDirection(FVector4<T>(T(1), T(0), T(0), T(0)));
	if (FMath::Abs(ResultDirNoTrans.x - T(0)) > Epsilon ||
		FMath::Abs(ResultDirNoTrans.y - T(1)) > Epsilon ||
		FMath::Abs(ResultDirNoTrans.z - T(0)) > Epsilon)
		return __LINE__;

	// ===== SetPosition / SetOrientation =====

	FTransformTR<T> tSet;
	tSet.SetPosition(FVector4<T>(T(10), T(20), T(30), T(99))); // w should be forced to 1
	if (tSet.GetPosition().x != T(10) || tSet.GetPosition().y != T(20) || tSet.GetPosition().z != T(30) || tSet.GetPosition().w != T(1))
		return __LINE__;

	tSet.SetOrientation(qZ);
	if (FMath::Abs(tSet.GetOrientation().x - qZ.x) > Epsilon ||
		FMath::Abs(tSet.GetOrientation().y - qZ.y) > Epsilon ||
		FMath::Abs(tSet.GetOrientation().z - qZ.z) > Epsilon ||
		FMath::Abs(tSet.GetOrientation().w - qZ.w) > Epsilon)
		return __LINE__;

	// ===== GetRightAxis / GetUpAxis / GetForwardAxis =====

	// Identity: axes should be (1,0,0), (0,1,0), (0,0,1)
	FTransformTR<T> tAxes = FTransformTR<T>::ConstructIdentity();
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
	FTransformTR<T> tAxesZ(qZ);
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
	FMatrix4x4<T> IdentMat = FTransformTR<T>::ConstructIdentity().ToMatrix();
	if (FMath::Abs(IdentMat[0][0] - T(1)) > Epsilon || FMath::Abs(IdentMat[0][1]) > Epsilon || FMath::Abs(IdentMat[0][2]) > Epsilon)
		return __LINE__;
	if (FMath::Abs(IdentMat[1][0]) > Epsilon || FMath::Abs(IdentMat[1][1] - T(1)) > Epsilon || FMath::Abs(IdentMat[1][2]) > Epsilon)
		return __LINE__;
	if (FMath::Abs(IdentMat[2][0]) > Epsilon || FMath::Abs(IdentMat[2][1]) > Epsilon || FMath::Abs(IdentMat[2][2] - T(1)) > Epsilon)
		return __LINE__;
	// Translation column (column 3)
	if (FMath::Abs(IdentMat[3][0]) > Epsilon || FMath::Abs(IdentMat[3][1]) > Epsilon || FMath::Abs(IdentMat[3][2]) > Epsilon || FMath::Abs(IdentMat[3][3] - T(1)) > Epsilon)
		return __LINE__;

	// Translation should appear in column 3
	FMatrix4x4<T> TransMat = FTransformTR<T>(FVector4<T>(T(7), T(8), T(9), T(1))).ToMatrix();
	if (FMath::Abs(TransMat[3][0] - T(7)) > Epsilon ||
		FMath::Abs(TransMat[3][1] - T(8)) > Epsilon ||
		FMath::Abs(TransMat[3][2] - T(9)) > Epsilon)
		return __LINE__;

	// ToMatrix and TransformPoint should agree
	FTransformTR<T> tMatPoint(FVector4<T>(T(1), T(2), T(3), T(1)), qZ);
	FMatrix4x4<T> MatPoint = tMatPoint.ToMatrix();
	FVector4<T> TestPoint(T(4), T(5), T(6), T(1));
	FVector4<T> ByTransform = tMatPoint.TransformPoint(TestPoint);
	FVector4<T> ByMatrix = MatPoint * TestPoint;
	if (FMath::Abs(ByTransform.x - ByMatrix.x) > EpsilonLarge ||
		FMath::Abs(ByTransform.y - ByMatrix.y) > EpsilonLarge ||
		FMath::Abs(ByTransform.z - ByMatrix.z) > EpsilonLarge)
		return __LINE__;

	// ===== ConstructIdentity =====

	FTransformTR<T> tIdent = FTransformTR<T>::ConstructIdentity();
	if (tIdent.GetPosition().x != T(0) || tIdent.GetPosition().y != T(0) || tIdent.GetPosition().z != T(0) || tIdent.GetPosition().w != T(1))
		return __LINE__;
	if (tIdent.GetOrientation().x != T(0) || tIdent.GetOrientation().y != T(0) || tIdent.GetOrientation().z != T(0) || tIdent.GetOrientation().w != T(1))
		return __LINE__;

	// ===== ConstructFromMatrix =====

	FTransformTR<T> tFromMatDirect = FTransformTR<T>::ConstructFromMatrix(MatFromOrig);
	if (FMath::Abs(tFromMatDirect.GetPosition().x - T(7)) > EpsilonLarge ||
		FMath::Abs(tFromMatDirect.GetPosition().y - T(-3)) > EpsilonLarge ||
		FMath::Abs(tFromMatDirect.GetPosition().z - T(2)) > EpsilonLarge ||
		tFromMatDirect.GetPosition().w != T(1))
		return __LINE__;

	const T DotDirect =
		tFromMatDirect.GetOrientation().x * qX.x +
		tFromMatDirect.GetOrientation().y * qX.y +
		tFromMatDirect.GetOrientation().z * qX.z +
		tFromMatDirect.GetOrientation().w * qX.w;
	if (FMath::Abs(FMath::Abs(DotDirect) - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== Inverse =====

	// Inverse of identity is identity
	FTransformTR<T> tInvIdent = FTransformTR<T>::Inverse(FTransformTR<T>::ConstructIdentity());
	if (FMath::Abs(tInvIdent.GetPosition().x) > Epsilon ||
		FMath::Abs(tInvIdent.GetPosition().y) > Epsilon ||
		FMath::Abs(tInvIdent.GetPosition().z) > Epsilon)
		return __LINE__;
	if (FMath::Abs(tInvIdent.GetOrientation().w - T(1)) > Epsilon)
		return __LINE__;

	// t * Inverse(t) = Identity
	FTransformTR<T> tInvTest(FVector4<T>(T(3), T(-1), T(2), T(1)), qZ);
	FTransformTR<T> tInvTestInv = FTransformTR<T>::Inverse(tInvTest);
	FTransformTR<T> tShouldBeIdent = tInvTest * tInvTestInv;

	if (FMath::Abs(tShouldBeIdent.GetPosition().x) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetPosition().y) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetPosition().z) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(FMath::Abs(tShouldBeIdent.GetOrientation().w) - T(1)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(tShouldBeIdent.GetOrientation().x) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetOrientation().y) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent.GetOrientation().z) > EpsilonLarge)
		return __LINE__;

	// Inverse(t) * t = Identity
	FTransformTR<T> tShouldBeIdent2 = tInvTestInv * tInvTest;
	if (FMath::Abs(tShouldBeIdent2.GetPosition().x) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent2.GetPosition().y) > EpsilonLarge ||
		FMath::Abs(tShouldBeIdent2.GetPosition().z) > EpsilonLarge)
		return __LINE__;

	// TransformPoint with inverse should undo the original transform
	FTransformTR<T> tInvFull(FVector4<T>(T(1), T(2), T(3), T(1)), qZ);
	FTransformTR<T> tInvFullInv = FTransformTR<T>::Inverse(tInvFull);
	FVector4<T> OrigPoint(T(4), T(5), T(6), T(1));
	FVector4<T> Transformed = tInvFull.TransformPoint(OrigPoint);
	FVector4<T> Restored = tInvFullInv.TransformPoint(Transformed);

	if (FMath::Abs(Restored.x - OrigPoint.x) > EpsilonLarge ||
		FMath::Abs(Restored.y - OrigPoint.y) > EpsilonLarge ||
		FMath::Abs(Restored.z - OrigPoint.z) > EpsilonLarge)
		return __LINE__;

	// ===== Lerp =====

	FTransformTR<T> tLerpA(FVector4<T>(T(0), T(0), T(0), T(1)), FQuaternion<T>::ConstructIdentity());
	FTransformTR<T> tLerpB(FVector4<T>(T(10), T(0), T(0), T(1)), qZ);

	// At t=0 should equal A
	FTransformTR<T> tLerp0 = FTransformTR<T>::Lerp(tLerpA, tLerpB, T(0));
	if (FMath::Abs(tLerp0.GetPosition().x - T(0)) > EpsilonLarge ||
		FMath::Abs(tLerp0.GetOrientation().w - T(1)) > EpsilonLarge)
		return __LINE__;

	// At t=1 should equal B
	FTransformTR<T> tLerp1 = FTransformTR<T>::Lerp(tLerpA, tLerpB, T(1));
	if (FMath::Abs(tLerp1.GetPosition().x - T(10)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(FMath::Abs(
			tLerp1.GetOrientation().x * qZ.x +
			tLerp1.GetOrientation().y * qZ.y +
			tLerp1.GetOrientation().z * qZ.z +
			tLerp1.GetOrientation().w * qZ.w
		) - T(1)) > EpsilonLarge)
		return __LINE__;

	// At t=0.5 position should be midpoint
	FTransformTR<T> tLerpHalf = FTransformTR<T>::Lerp(tLerpA, tLerpB, T(0.5));
	if (FMath::Abs(tLerpHalf.GetPosition().x - T(5)) > EpsilonLarge ||
		FMath::Abs(tLerpHalf.GetPosition().y - T(0)) > EpsilonLarge ||
		FMath::Abs(tLerpHalf.GetPosition().z - T(0)) > EpsilonLarge)
		return __LINE__;

	// Orientation should be normalized
	if (FMath::Abs(FQuaternion<T>::Magnitude(tLerpHalf.GetOrientation()) - T(1)) > EpsilonLarge)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Test registration functions
// ----------------------------------------------------------------

static int FUnitTest_FTransformTR_float32()
{
	return TestFTransformTR<float32>();
}
F_UNITTEST_REGISTER("FTransformTR", "float32", FUnitTest_FTransformTR_float32);

static int FUnitTest_FTransformTR_float64()
{
	return TestFTransformTR<float64>();
}
F_UNITTEST_REGISTER("FTransformTR", "float64", FUnitTest_FTransformTR_float64);
