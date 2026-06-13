// ----------------------------------------------------------------
// File: unittest_math_quaternion.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/quaternion.h>
#include <framework/base/math/math.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFQuaternion
// Description:	Test all FQuaternion functionality
// ----------------------------------------------------------------
template <typename T>
static int TestFQuaternion()
{
	const T Epsilon = T(0.0001);
	const T EpsilonLarge = T(0.001);

	// ===== Construction =====

	// Default constructor - identity quaternion
	FQuaternion<T> q0;
	if (q0.x != T(0) || q0.y != T(0) || q0.z != T(0) || q0.w != T(1))
		return __LINE__;

	// Copy constructor
	FQuaternion<T> qCopy(q0);
	if (qCopy.x != T(0) || qCopy.y != T(0) || qCopy.z != T(0) || qCopy.w != T(1))
		return __LINE__;

	// Component constructor
	FQuaternion<T> q1(T(1), T(2), T(3), T(4));
	if (q1.x != T(1) || q1.y != T(2) || q1.z != T(3) || q1.w != T(4))
		return __LINE__;

	// ===== Operator - (unary negation) =====

	FQuaternion<T> q1neg(T(1), T(2), T(3), T(4));
	FQuaternion<T> q1negResult = -q1neg;

	if (q1negResult.x != T(-1) || q1negResult.y != T(-2) || q1negResult.z != T(-3) || q1negResult.w != T(-4))
		return __LINE__;

	// ===== Operator + =====

	FQuaternion<T> q1op(T(1), T(2), T(3), T(4));
	FQuaternion<T> q2op(T(5), T(6), T(7), T(8));
	FQuaternion<T> Sum = q1op + q2op;

	if (Sum.x != T(6) || Sum.y != T(8) || Sum.z != T(10) || Sum.w != T(12))
		return __LINE__;

	// ===== Operator - (binary subtraction) =====

	FQuaternion<T> Diff = q2op - q1op;
	if (Diff.x != T(4) || Diff.y != T(4) || Diff.z != T(4) || Diff.w != T(4))
		return __LINE__;

	// ===== Operator * (quaternion multiplication) =====

	// Test identity multiplication
	FQuaternion<T> qIdentMul = FQuaternion<T>::ConstructIdentity();
	FQuaternion<T> q1m(T(1), T(2), T(3), T(4));

	FQuaternion<T> Product1 = qIdentMul * q1m;
	if (FMath::Abs(Product1.x - q1m.x) > Epsilon ||
		FMath::Abs(Product1.y - q1m.y) > Epsilon ||
		FMath::Abs(Product1.z - q1m.z) > Epsilon ||
		FMath::Abs(Product1.w - q1m.w) > Epsilon)
		return __LINE__;

	// Test composition of rotations
	const T Angle = FMath::Numbers<T>::PI_HALF;
	FQuaternion<T> qX = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(1), T(0), T(0)), Angle);
	FQuaternion<T> qY = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(1), T(0)), Angle);

	FQuaternion<T> qComposite = qX * qY;

	// Apply to a test vector
	FVector3<T> v(T(0), T(0), T(1));
	FVector3<T> Result = qComposite * v;

	if (FMath::Abs(Result.x - T(1)) > Epsilon ||
		FMath::Abs(Result.y - T(0)) > Epsilon ||
		FMath::Abs(Result.z - T(0)) > Epsilon)
		return __LINE__;

	// ===== Operator * (FVector3 transformation) =====

	// Test rotation around Z axis
	FQuaternion<T> qZ = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), Angle);
	FVector3<T> v1(T(1), T(0), T(0));
	FVector3<T> Result1 = qZ * v1;

	if (FMath::Abs(Result1.x - T(0)) > Epsilon ||
		FMath::Abs(Result1.y - T(1)) > Epsilon ||
		FMath::Abs(Result1.z - T(0)) > Epsilon)
		return __LINE__;

	// Test rotation around X axis
	FQuaternion<T> qXrot = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(1), T(0), T(0)), Angle);
	FVector3<T> v2(T(0), T(1), T(0));
	FVector3<T> Result2 = qXrot * v2;

	if (FMath::Abs(Result2.x - T(0)) > Epsilon ||
		FMath::Abs(Result2.y - T(0)) > Epsilon ||
		FMath::Abs(Result2.z - T(1)) > Epsilon)
		return __LINE__;

	// Test rotation around Y axis
	FQuaternion<T> qYrot = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(1), T(0)), Angle);
	FVector3<T> v3(T(0), T(0), T(1));
	FVector3<T> Result3 = qYrot * v3;

	if (FMath::Abs(Result3.x - T(1)) > Epsilon ||
		FMath::Abs(Result3.y - T(0)) > Epsilon ||
		FMath::Abs(Result3.z - T(0)) > Epsilon)
		return __LINE__;

	// ===== Operator * (FVector4 transformation) =====

	// Test rotation around Z axis with FVector4
	FQuaternion<T> qZv4 = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), Angle);
	FVector4<T> v1v4(T(1), T(0), T(0), T(5));
	FVector4<T> Result1v4 = qZv4 * v1v4;

	if (FMath::Abs(Result1v4.x - T(0)) > Epsilon ||
		FMath::Abs(Result1v4.y - T(1)) > Epsilon ||
		FMath::Abs(Result1v4.z - T(0)) > Epsilon ||
		FMath::Abs(Result1v4.w - T(5)) > Epsilon)
		return __LINE__;

	// Test rotation around X axis with FVector4
	FQuaternion<T> qXv4 = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(1), T(0), T(0)), Angle);
	FVector4<T> v2v4(T(0), T(1), T(0), T(2));
	FVector4<T> Result2v4 = qXv4 * v2v4;

	if (FMath::Abs(Result2v4.x - T(0)) > Epsilon ||
		FMath::Abs(Result2v4.y - T(0)) > Epsilon ||
		FMath::Abs(Result2v4.z - T(1)) > Epsilon ||
		FMath::Abs(Result2v4.w - T(2)) > Epsilon)
		return __LINE__;

	// Test rotation around Y axis with FVector4
	FQuaternion<T> qYv4 = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(1), T(0)), Angle);
	FVector4<T> v3v4(T(0), T(0), T(1), T(7));
	FVector4<T> Result3v4 = qYv4 * v3v4;

	if (FMath::Abs(Result3v4.x - T(1)) > Epsilon ||
		FMath::Abs(Result3v4.y - T(0)) > Epsilon ||
		FMath::Abs(Result3v4.z - T(0)) > Epsilon ||
		FMath::Abs(Result3v4.w - T(7)) > Epsilon)
		return __LINE__;

	// Test identity quaternion with FVector4
	FQuaternion<T> qIdentV4 = FQuaternion<T>::ConstructIdentity();
	FVector4<T> v4v4(T(3), T(4), T(5), T(1));
	FVector4<T> Result4v4 = qIdentV4 * v4v4;

	if (FMath::Abs(Result4v4.x - T(3)) > Epsilon ||
		FMath::Abs(Result4v4.y - T(4)) > Epsilon ||
		FMath::Abs(Result4v4.z - T(5)) > Epsilon ||
		FMath::Abs(Result4v4.w - T(1)) > Epsilon)
		return __LINE__;

	// Test that w component is preserved in all cases
	FQuaternion<T> qArbitrary(T(0.5), T(0.5), T(0.5), T(0.5));
	qArbitrary = FQuaternion<T>::Normalize(qArbitrary);
	FVector4<T> v5v4(T(1), T(2), T(3), T(9));
	FVector4<T> Result5v4 = qArbitrary * v5v4;

	if (FMath::Abs(Result5v4.w - T(9)) > Epsilon)
		return __LINE__;

	// ===== Operator += =====

	FQuaternion<T> qAddAssign1(T(1), T(2), T(3), T(4));
	FQuaternion<T> qAddAssign2(T(5), T(6), T(7), T(8));
	qAddAssign1 += qAddAssign2;

	if (qAddAssign1.x != T(6) || qAddAssign1.y != T(8) || qAddAssign1.z != T(10) || qAddAssign1.w != T(12))
		return __LINE__;

	// ===== Operator -= =====

	FQuaternion<T> qSubAssign1(T(10), T(10), T(10), T(10));
	FQuaternion<T> qSubAssign2(T(1), T(2), T(3), T(4));
	qSubAssign1 -= qSubAssign2;

	if (qSubAssign1.x != T(9) || qSubAssign1.y != T(8) || qSubAssign1.z != T(7) || qSubAssign1.w != T(6))
		return __LINE__;

	// ===== Operator *= (quaternion multiplication) =====

	FQuaternion<T> qMulAssign = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), Angle);
	FQuaternion<T> qMulAssignCopy = qMulAssign;
	qMulAssign *= qMulAssignCopy;

	// Double rotation should be PI radians around Z
	FVector3<T> vMulAssign(T(1), T(0), T(0));
	FVector3<T> ResultMulAssign = qMulAssign * vMulAssign;

	if (FMath::Abs(ResultMulAssign.x - T(-1)) > Epsilon ||
		FMath::Abs(ResultMulAssign.y - T(0)) > Epsilon ||
		FMath::Abs(ResultMulAssign.z - T(0)) > Epsilon)
		return __LINE__;

	// ===== Operator *= (scalar multiplication) =====

	FQuaternion<T> qScaleMulAssign(T(1), T(2), T(3), T(4));
	qScaleMulAssign *= T(2);

	if (qScaleMulAssign.x != T(2) || qScaleMulAssign.y != T(4) || qScaleMulAssign.z != T(6) || qScaleMulAssign.w != T(8))
		return __LINE__;

	// ===== Operator == =====

	FQuaternion<T> qEqual1(T(1), T(2), T(3), T(4));
	FQuaternion<T> qEqual2(T(1), T(2), T(3), T(4));
	FQuaternion<T> qEqual3(T(1), T(2), T(3), T(5));

	if (!(qEqual1 == qEqual2))
		return __LINE__;
	if (qEqual1 == qEqual3)
		return __LINE__;

	// ===== Operator != =====

	if (qEqual1 != qEqual2)
		return __LINE__;
	if (!(qEqual1 != qEqual3))
		return __LINE__;

	// ===== Operator = =====

	FQuaternion<T> qAssign1(T(1), T(2), T(3), T(4));
	FQuaternion<T> qAssign2;
	qAssign2 = qAssign1;

	if (qAssign2.x != T(1) || qAssign2.y != T(2) || qAssign2.z != T(3) || qAssign2.w != T(4))
		return __LINE__;

	// ===== Operator [] =====

	FQuaternion<T> qIndex(T(10), T(20), T(30), T(40));
	if (qIndex[0] != T(10) || qIndex[1] != T(20) || qIndex[2] != T(30) || qIndex[3] != T(40))
		return __LINE__;

	// Test write access
	qIndex[0] = T(11);
	qIndex[1] = T(21);
	qIndex[2] = T(31);
	qIndex[3] = T(41);
	if (qIndex.x != T(11) || qIndex.y != T(21) || qIndex.z != T(31) || qIndex.w != T(41))
		return __LINE__;

	// Test const access
	const FQuaternion<T> qIndexConst(T(5), T(6), T(7), T(8));
	if (qIndexConst[0] != T(5) || qIndexConst[1] != T(6) || qIndexConst[2] != T(7) || qIndexConst[3] != T(8))
		return __LINE__;

	// ===== ConstructIdentity =====

	FQuaternion<T> qIdent = FQuaternion<T>::ConstructIdentity();
	if (qIdent.x != T(0) || qIdent.y != T(0) || qIdent.z != T(0) || qIdent.w != T(1))
		return __LINE__;

	// ===== ConstructAxisAngle =====

	FQuaternion<T> qAxis = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), Angle);
	const T SinHalf = FMath::Sin(Angle * T(0.5));
	const T CosHalf = FMath::Cos(Angle * T(0.5));
	if (FMath::Abs(qAxis.x - T(0)) > Epsilon ||
		FMath::Abs(qAxis.y - T(0)) > Epsilon ||
		FMath::Abs(qAxis.z - SinHalf) > Epsilon ||
		FMath::Abs(qAxis.w - CosHalf) > Epsilon)
		return __LINE__;

	FQuaternion<T> qAxis2 = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(1), T(0), T(0)), Angle);
	if (FMath::Abs(qAxis2.x - SinHalf) > Epsilon ||
		FMath::Abs(qAxis2.y - T(0)) > Epsilon ||
		FMath::Abs(qAxis2.z - T(0)) > Epsilon ||
		FMath::Abs(qAxis2.w - CosHalf) > Epsilon)
		return __LINE__;

	// ===== ConstructEulerAngles =====

	FQuaternion<T> qEuler = FQuaternion<T>::ConstructEulerAngles(Angle, T(0), T(0));
	if (FMath::Abs(qEuler.x - FMath::Sin(Angle * T(0.5))) > Epsilon)
		return __LINE__;
	if (FMath::Abs(qEuler.w - FMath::Cos(Angle * T(0.5))) > Epsilon)
		return __LINE__;

	// Test single axis rotations
	FQuaternion<T> qXeuler = FQuaternion<T>::ConstructEulerAngles(FMath::Numbers<T>::PI_HALF, T(0), T(0));

	FVector3<T> vYeuler(T(0), T(1), T(0));
	FVector3<T> ResultXeuler = qXeuler * vYeuler;

	if (FMath::Abs(ResultXeuler.x - T(0)) > EpsilonLarge ||
		FMath::Abs(ResultXeuler.y - T(0)) > EpsilonLarge ||
		FMath::Abs(ResultXeuler.z - T(1)) > EpsilonLarge)
		return __LINE__;

	// Test combined Euler rotations
	FQuaternion<T> qXYZ = FQuaternion<T>::ConstructEulerAngles(FMath::DegToRad(T(45)), FMath::DegToRad(T(30)), FMath::DegToRad(T(60)));

	// Result should be normalized
	if (FMath::Abs(FQuaternion<T>::Magnitude(qXYZ) - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== ConstructFromRotationMatrix =====

	// Identity rotation matrix (column vectors)
	FQuaternion<T> qFromIdentityMatrix = FQuaternion<T>::ConstructFromRotationMatrix(
		FVector3<T>(T(1), T(0), T(0)),
		FVector3<T>(T(0), T(1), T(0)),
		FVector3<T>(T(0), T(0), T(1)));
	if (FMath::Abs(qFromIdentityMatrix.x) > EpsilonLarge ||
		FMath::Abs(qFromIdentityMatrix.y) > EpsilonLarge ||
		FMath::Abs(qFromIdentityMatrix.z) > EpsilonLarge ||
		FMath::Abs(qFromIdentityMatrix.w - T(1)) > EpsilonLarge)
		return __LINE__;

	// 90 degrees around Z: columns are (0,1,0), (-1,0,0), (0,0,1)
	FQuaternion<T> qFromZ90Matrix = FQuaternion<T>::ConstructFromRotationMatrix(
		FVector3<T>(T(0), T(1), T(0)),
		FVector3<T>(T(-1), T(0), T(0)),
		FVector3<T>(T(0), T(0), T(1)));
	FQuaternion<T> qZ90 = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), FMath::Numbers<T>::PI_HALF);
	const T DotZ90 = FQuaternion<T>::Dot(qFromZ90Matrix, qZ90);
	if (FMath::Abs(FMath::Abs(DotZ90) - T(1)) > EpsilonLarge)
		return __LINE__;

	// Generic orthonormal basis built from a quaternion should round-trip
	FQuaternion<T> qSource = FQuaternion<T>::ConstructEulerAngles(FMath::DegToRad(T(20)), FMath::DegToRad(T(-35)), FMath::DegToRad(T(15)));
	const FVector3<T> c0 = qSource * FVector3<T>(T(1), T(0), T(0));
	const FVector3<T> c1 = qSource * FVector3<T>(T(0), T(1), T(0));
	const FVector3<T> c2 = qSource * FVector3<T>(T(0), T(0), T(1));
	FQuaternion<T> qRoundTrip = FQuaternion<T>::ConstructFromRotationMatrix(c0, c1, c2);
	const T DotRoundTrip = FQuaternion<T>::Dot(qRoundTrip, qSource);
	if (FMath::Abs(FMath::Abs(DotRoundTrip) - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== Dot =====

	// Test basic dot product
	FQuaternion<T> q1dot(T(1), T(2), T(3), T(4));
	FQuaternion<T> q2dot(T(5), T(6), T(7), T(8));

	T DotResult = FQuaternion<T>::Dot(q1dot, q2dot);
	T Expected = T(1)*T(5) + T(2)*T(6) + T(3)*T(7) + T(4)*T(8);

	if (FMath::Abs(DotResult - Expected) > Epsilon)
		return __LINE__;

	// Test dot product of normalized quaternions
	FQuaternion<T> q3dot(T(1), T(0), T(0), T(0));
	q3dot = FQuaternion<T>::Normalize(q3dot);
	T DotSelf = FQuaternion<T>::Dot(q3dot, q3dot);

	if (FMath::Abs(DotSelf - T(1)) > Epsilon)
		return __LINE__;

	// Test dot product with identity
	FQuaternion<T> qIdentDot = FQuaternion<T>::ConstructIdentity();
	T DotIdent = FQuaternion<T>::Dot(qIdentDot, qIdentDot);

	if (FMath::Abs(DotIdent - T(1)) > Epsilon)
		return __LINE__;

	// ===== Magnitude =====

	// Test magnitude of identity
	FQuaternion<T> qIdentMag = FQuaternion<T>::ConstructIdentity();
	T MagIdent = FQuaternion<T>::Magnitude(qIdentMag);

	if (FMath::Abs(MagIdent - T(1)) > Epsilon)
		return __LINE__;

	// Test magnitude of known quaternion
	FQuaternion<T> q1mag(T(1), T(2), T(2), T(0));
	T Mag1 = FQuaternion<T>::Magnitude(q1mag);
	T Expected1 = T(3);

	if (FMath::Abs(Mag1 - Expected1) > Epsilon)
		return __LINE__;

	// Test magnitude after normalization
	FQuaternion<T> q2mag(T(3), T(4), T(5), T(6));
	q2mag = FQuaternion<T>::Normalize(q2mag);
	T Mag2 = FQuaternion<T>::Magnitude(q2mag);

	if (FMath::Abs(Mag2 - T(1)) > Epsilon)
		return __LINE__;

	// ===== MagnitudeSqr =====

	// Test squared magnitude of identity
	FQuaternion<T> qIdentMagSqr = FQuaternion<T>::ConstructIdentity();
	T MagSqrIdent = FQuaternion<T>::MagnitudeSqr(qIdentMagSqr);

	if (FMath::Abs(MagSqrIdent - T(1)) > Epsilon)
		return __LINE__;

	// Test squared magnitude of known quaternion
	FQuaternion<T> q1magSqr(T(1), T(2), T(2), T(0));
	T MagSqr1 = FQuaternion<T>::MagnitudeSqr(q1magSqr);
	T ExpectedSqr1 = T(9);  // 1^2 + 2^2 + 2^2 + 0^2 = 9

	if (FMath::Abs(MagSqr1 - ExpectedSqr1) > Epsilon)
		return __LINE__;

	// Test that MagnitudeSqr matches Magnitude^2
	FQuaternion<T> q2magSqr(T(3), T(4), T(5), T(6));
	T MagSqr2 = FQuaternion<T>::MagnitudeSqr(q2magSqr);
	T Mag2Sqr = FQuaternion<T>::Magnitude(q2magSqr);
	Mag2Sqr *= Mag2Sqr;

	if (FMath::Abs(MagSqr2 - Mag2Sqr) > Epsilon)
		return __LINE__;

	// ===== Normalize =====

	// Test static method with assignment
	FQuaternion<T> q1n(T(1), T(2), T(3), T(4));
	q1n = FQuaternion<T>::Normalize(q1n);

	const T Length1 = FQuaternion<T>::Magnitude(q1n);
	if (FMath::Abs(Length1 - T(1)) > Epsilon)
		return __LINE__;

	T Dot1 = FQuaternion<T>::Dot(q1n, q1n);
	if (FMath::Abs(Dot1 - T(1)) > Epsilon)
		return __LINE__;

	// Test static method
	FQuaternion<T> q2n(T(3), T(4), T(5), T(6));
	FQuaternion<T> q2Normalized = FQuaternion<T>::Normalize(q2n);

	const T Length2 = FQuaternion<T>::Magnitude(q2Normalized);
	if (FMath::Abs(Length2 - T(1)) > Epsilon)
		return __LINE__;

	// Verify original is unchanged
	if (FMath::Abs(FQuaternion<T>::Magnitude(q2n) - FMath::Sqrt(T(86))) > Epsilon)
		return __LINE__;

	// ===== Conjugate =====

	FQuaternion<T> qc(T(1), T(2), T(3), T(4));
	FQuaternion<T> qConj = FQuaternion<T>::Conjugate(qc);

	if (qConj.x != T(-1) || qConj.y != T(-2) || qConj.z != T(-3) || qConj.w != T(4))
		return __LINE__;

	// Verify original is unchanged
	if (qc.x != T(1) || qc.y != T(2) || qc.z != T(3) || qc.w != T(4))
		return __LINE__;

	// Test that q * conjugate(q) = |q|^2 for the w component
	FQuaternion<T> qNorm(T(1), T(2), T(3), T(4));
	qNorm = FQuaternion<T>::Normalize(qNorm);
	FQuaternion<T> qNormConj = FQuaternion<T>::Conjugate(qNorm);
	FQuaternion<T> ProductConj = qNorm * qNormConj;

	if (FMath::Abs(ProductConj.w - T(1)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(ProductConj.x) > EpsilonLarge || FMath::Abs(ProductConj.y) > EpsilonLarge || FMath::Abs(ProductConj.z) > EpsilonLarge)
		return __LINE__;

	// ===== Inverse =====

	// Test static method
	FQuaternion<T> q3i(T(1), T(1), T(1), T(1));
	FQuaternion<T> q3Inv = FQuaternion<T>::Inverse(q3i);

	FQuaternion<T> Product3 = q3i * q3Inv;
	if (FMath::Abs(Product3.w - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== Lerp =====

	// Test lerp at t=0
	FQuaternion<T> q0lerp = FQuaternion<T>::ConstructIdentity();
	FQuaternion<T> q1lerp = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), FMath::Numbers<T>::PI_HALF);

	FQuaternion<T> Lerp0 = FQuaternion<T>::Lerp(q0lerp, q1lerp, T(0));

	if (FMath::Abs(Lerp0.x - q0lerp.x) > EpsilonLarge ||
		FMath::Abs(Lerp0.y - q0lerp.y) > EpsilonLarge ||
		FMath::Abs(Lerp0.z - q0lerp.z) > EpsilonLarge ||
		FMath::Abs(Lerp0.w - q0lerp.w) > EpsilonLarge)
		return __LINE__;

	// Test lerp at t=1
	FQuaternion<T> Lerp1 = FQuaternion<T>::Lerp(q0lerp, q1lerp, T(1));
	q1lerp = FQuaternion<T>::Normalize(q1lerp);

	if (FMath::Abs(Lerp1.x - q1lerp.x) > EpsilonLarge ||
		FMath::Abs(Lerp1.y - q1lerp.y) > EpsilonLarge ||
		FMath::Abs(Lerp1.z - q1lerp.z) > EpsilonLarge ||
		FMath::Abs(Lerp1.w - q1lerp.w) > EpsilonLarge)
		return __LINE__;

	// Test lerp at t=0.5
	FQuaternion<T> q2lerp = FQuaternion<T>::ConstructIdentity();
	FQuaternion<T> q3lerp = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), FMath::Numbers<T>::PI);

	FQuaternion<T> LerpHalf = FQuaternion<T>::Lerp(q2lerp, q3lerp, T(0.5));

	// Result should be normalized
	if (FMath::Abs(FQuaternion<T>::Magnitude(LerpHalf) - T(1)) > EpsilonLarge)
		return __LINE__;

	// ===== Slerp =====

	// Endpoints should match inputs
	FQuaternion<T> q0slerp = FQuaternion<T>::ConstructIdentity();
	FQuaternion<T> q1slerp = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), FMath::Numbers<T>::PI_HALF);

	FQuaternion<T> Slerp0 = FQuaternion<T>::Slerp(q0slerp, q1slerp, T(0));
	if (FMath::Abs(Slerp0.x - q0slerp.x) > EpsilonLarge ||
		FMath::Abs(Slerp0.y - q0slerp.y) > EpsilonLarge ||
		FMath::Abs(Slerp0.z - q0slerp.z) > EpsilonLarge ||
		FMath::Abs(Slerp0.w - q0slerp.w) > EpsilonLarge)
		return __LINE__;

	FQuaternion<T> Slerp1 = FQuaternion<T>::Slerp(q0slerp, q1slerp, T(1));
	q1slerp = FQuaternion<T>::Normalize(q1slerp);
	if (FMath::Abs(Slerp1.x - q1slerp.x) > EpsilonLarge ||
		FMath::Abs(Slerp1.y - q1slerp.y) > EpsilonLarge ||
		FMath::Abs(Slerp1.z - q1slerp.z) > EpsilonLarge ||
		FMath::Abs(Slerp1.w - q1slerp.w) > EpsilonLarge)
		return __LINE__;

	// Midpoint should rotate halfway (45 degrees around Z)
	FQuaternion<T> SlerpHalf = FQuaternion<T>::Slerp(q0slerp, q1slerp, T(0.5));
	FVector3<T> vSlerp(T(1), T(0), T(0));
	FVector3<T> Rotated = SlerpHalf * vSlerp;
	const T Sqrt2Over2 = FMath::Sqrt(T(0.5));
	if (FMath::Abs(Rotated.x - Sqrt2Over2) > EpsilonLarge ||
		FMath::Abs(Rotated.y - Sqrt2Over2) > EpsilonLarge ||
		FMath::Abs(Rotated.z - T(0)) > EpsilonLarge)
		return __LINE__;
	if (FMath::Abs(FQuaternion<T>::Magnitude(SlerpHalf) - T(1)) > EpsilonLarge)
		return __LINE__;

	// Shortest path: slerping between q and -q should keep orientation
	FQuaternion<T> qA = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(1), T(0)), FMath::Numbers<T>::PI_HALF);
	FQuaternion<T> qB = -qA;
	FQuaternion<T> SlerpSame = FQuaternion<T>::Slerp(qA, qB, T(0.5));
	if (FMath::Abs(SlerpSame.x - qA.x) > EpsilonLarge ||
		FMath::Abs(SlerpSame.y - qA.y) > EpsilonLarge ||
		FMath::Abs(SlerpSame.z - qA.z) > EpsilonLarge ||
		FMath::Abs(SlerpSame.w - qA.w) > EpsilonLarge)
		return __LINE__;

	// ===== IsNormalized =====

	// Identity quaternion is normalized
	if (!FQuaternion<T>::IsNormalized(FQuaternion<T>::ConstructIdentity()))
		return __LINE__;

	// Axis-angle quaternion is normalized
	FQuaternion<T> qNormCheck = FQuaternion<T>::ConstructAxisAngle(FVector3<T>(T(0), T(0), T(1)), FMath::Numbers<T>::PI_HALF);
	if (!FQuaternion<T>::IsNormalized(qNormCheck))
		return __LINE__;

	// Over-length quaternion is not normalized
	FQuaternion<T> qNotNorm1(T(1), T(2), T(3), T(4));
	if (FQuaternion<T>::IsNormalized(qNotNorm1))
		return __LINE__;

	// Under-length quaternion is not normalized
	FQuaternion<T> qNotNorm2(T(0.1), T(0), T(0), T(0));
	if (FQuaternion<T>::IsNormalized(qNotNorm2))
		return __LINE__;

	// ===== Free function operator * (scalar) =====

	// Test scalar multiplication (quaternion * scalar)
	FQuaternion<T> q3op(T(2), T(3), T(4), T(5));
	FQuaternion<T> Scaled1 = q3op * T(2);
	if (Scaled1.x != T(4) || Scaled1.y != T(6) || Scaled1.z != T(8) || Scaled1.w != T(10))
		return __LINE__;

	// Test scalar multiplication (scalar * quaternion)
	FQuaternion<T> Scaled2 = T(3) * q3op;
	if (Scaled2.x != T(6) || Scaled2.y != T(9) || Scaled2.z != T(12) || Scaled2.w != T(15))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Test registration functions
// ----------------------------------------------------------------

static int FUnitTest_FQuaternion_float32()
{
	return TestFQuaternion<float32>();
}
F_UNITTEST_REGISTER("FQuaternion", "float32", FUnitTest_FQuaternion_float32);

static int FUnitTest_FQuaternion_float64()
{
	return TestFQuaternion<float64>();
}
F_UNITTEST_REGISTER("FQuaternion", "float64", FUnitTest_FQuaternion_float64);
