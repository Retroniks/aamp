// ----------------------------------------------------------------
// File: unittest_math_matrix.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/mat4.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/math.h>
#include "unittester.h"
#include <type_traits>

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_Construction
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_Construction()
{
	// Default constructor (uninitialized, so we test other constructors)

	// Identity constructor
	FMatrix4x4<T> m0 = FMatrix4x4<T>::GetIdentity();
	if (m0[0][0] != T(1) || m0[1][1] != T(1) || m0[2][2] != T(1) || m0[3][3] != T(1))
		return __LINE__;
	if (m0[0][1] != T(0) || m0[0][2] != T(0) || m0[1][0] != T(0))
		return __LINE__;

	// Zero constructor
	FMatrix4x4<T> m1 = FMatrix4x4<T>::GetZero();
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			if (m1[i][j] != T(0))
				return __LINE__;
		}
	}

	// Constructor from three column vectors (FVector3)
	FVector3<T> X(T(1), T(0), T(0));
	FVector3<T> Y(T(0), T(1), T(0));
	FVector3<T> Z(T(0), T(0), T(1));
	FMatrix4x4<T> m2(X, Y, Z);
	if (m2[0][0] != T(1) || m2[1][1] != T(1) || m2[2][2] != T(1) || m2[3][3] != T(1))
		return __LINE__;

	// Constructor from four column vectors (FVector4)
	FVector4<T> C0(T(1), T(2), T(3), T(4));
	FVector4<T> C1(T(5), T(6), T(7), T(8));
	FVector4<T> C2(T(9), T(10), T(11), T(12));
	FVector4<T> C3(T(13), T(14), T(15), T(16));
	FMatrix4x4<T> m3(C0, C1, C2, C3);
	if (m3[0][0] != T(1) || m3[0][1] != T(2) || m3[1][0] != T(5) || m3[1][1] != T(6))
		return __LINE__;
	if (m3[3][3] != T(16))
		return __LINE__;

	// Constructor from array
	T arr[16] = { T(1), T(2), T(3), T(4), T(5), T(6), T(7), T(8),
	              T(9), T(10), T(11), T(12), T(13), T(14), T(15), T(16) };
	FMatrix4x4<T> m4(arr);
	if (m4[0][0] != T(1) || m4[0][1] != T(2) || m4[1][0] != T(5))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_Accessors
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_Accessors()
{
	FMatrix4x4<T> m;
	m.ConstructIdentity();

	// Test array subscript operator
	if (m[0][0] != T(1) || m[1][1] != T(1) || m[2][2] != T(1) || m[3][3] != T(1))
		return __LINE__;

	// Test SetRowV3 / GetRowV3
	FVector3<T> row3(T(2), T(3), T(4));
	m.SetRowV3(1, row3);
	FVector3<T> retrieved3 = m.GetRowV3(1);
	if (retrieved3.x != T(2) || retrieved3.y != T(3) || retrieved3.z != T(4))
		return __LINE__;

	// Test SetRowV4 / GetRowV4
	FVector4<T> row4(T(5), T(6), T(7), T(8));
	m.SetRowV4(2, row4);
	FVector4<T> retrieved4 = m.GetRowV4(2);
	if (retrieved4.x != T(5) || retrieved4.y != T(6) || retrieved4.z != T(7) || retrieved4.w != T(8))
		return __LINE__;

	// Test SetColumnV3 / GetColumnV3
	FVector3<T> col3(T(9), T(10), T(11));
	m.SetColumnV3(0, col3);
	FVector3<T> retrievedCol3 = m.GetColumnV3(0);
	if (retrievedCol3.x != T(9) || retrievedCol3.y != T(10) || retrievedCol3.z != T(11))
		return __LINE__;

	// Test SetColumnV4 / GetColumnV4
	FVector4<T> col4(T(12), T(13), T(14), T(15));
	m.SetColumnV4(1, col4);
	FVector4<T> retrievedCol4 = m.GetColumnV4(1);
	if (retrievedCol4.x != T(12) || retrievedCol4.y != T(13) || retrievedCol4.z != T(14) || retrievedCol4.w != T(15))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_TransformAccessors
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_TransformAccessors()
{
	FMatrix4x4<T> m;
	m.ConstructIdentity();

	// Test SetXAxis / GetXAxis
	FVector3<T> xAxis(T(1), T(0), T(0));
	m.SetXAxis(xAxis);
	FVector3<T> retrievedX = m.GetXAxis();
	if (retrievedX.x != T(1) || retrievedX.y != T(0) || retrievedX.z != T(0))
		return __LINE__;

	// Test SetYAxis / GetYAxis
	FVector3<T> yAxis(T(0), T(1), T(0));
	m.SetYAxis(yAxis);
	FVector3<T> retrievedY = m.GetYAxis();
	if (retrievedY.x != T(0) || retrievedY.y != T(1) || retrievedY.z != T(0))
		return __LINE__;

	// Test SetZAxis / GetZAxis
	FVector3<T> zAxis(T(0), T(0), T(1));
	m.SetZAxis(zAxis);
	FVector3<T> retrievedZ = m.GetZAxis();
	if (retrievedZ.x != T(0) || retrievedZ.y != T(0) || retrievedZ.z != T(1))
		return __LINE__;

	// Test SetTranslation / GetTranslation
	FVector3<T> translation(T(10), T(20), T(30));
	m.SetTranslation(translation);
	FVector3<T> retrievedT = m.GetTranslation();
	if (retrievedT.x != T(10) || retrievedT.y != T(20) || retrievedT.z != T(30))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_ConstructMethods
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_ConstructMethods()
{
	FMatrix4x4<T> m;

	// ConstructZero
	m.ConstructZero();
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			if (m[i][j] != T(0))
				return __LINE__;
		}
	}

	// ConstructIdentity
	m.ConstructIdentity();
	if (m[0][0] != T(1) || m[1][1] != T(1) || m[2][2] != T(1) || m[3][3] != T(1))
		return __LINE__;
	if (m[0][1] != T(0) || m[1][0] != T(0))
		return __LINE__;

	// ConstructScaling
	m.ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	if (m[0][0] != T(2) || m[1][1] != T(3) || m[2][2] != T(4) || m[3][3] != T(1))
		return __LINE__;

	// ConstructTranslation
	m.ConstructTranslation(FVector3<T>(T(5), T(6), T(7)));
	if (m[3][0] != T(5) || m[3][1] != T(6) || m[3][2] != T(7))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_Operators
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_Operators()
{
	// Matrix multiplication
	FMatrix4x4<T> m1;
	m1.ConstructScaling(FVector3<T>(T(2), T(3), T(4)));

	FMatrix4x4<T> m2;
	m2.ConstructTranslation(FVector3<T>(T(10), T(20), T(30)));

	FMatrix4x4<T> m3 = m1 * m2;

	// Check that scaling is preserved
	if (m3[0][0] != T(2) || m3[1][1] != T(3) || m3[2][2] != T(4))
		return __LINE__;

	// Check that translation is scaled
	if (m3[3][0] != T(20) || m3[3][1] != T(60) || m3[3][2] != T(120))
		return __LINE__;

	// Matrix *= operator
	FMatrix4x4<T> m4;
	m4.ConstructIdentity();
	m4 *= m1;
	if (m4[0][0] != T(2) || m4[1][1] != T(3) || m4[2][2] != T(4))
		return __LINE__;

	// Equality operator
	FMatrix4x4<T> m5 = FMatrix4x4<T>::GetIdentity();
	FMatrix4x4<T> m6 = FMatrix4x4<T>::GetIdentity();
	if (!(m5 == m6))
		return __LINE__;
	if (m5 != m6)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_VectorMultiply
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_VectorMultiply()
{
	FMatrix4x4<T> m;
	m.ConstructTranslation(FVector3<T>(T(10), T(20), T(30)));

	// Matrix * Vector3 (w=1 implicit) - column vector
	FVector3<T> v3(T(1), T(2), T(3));
	FVector3<T> Result3 = m * v3;
	if (Result3.x != T(11) || Result3.y != T(22) || Result3.z != T(33))
		return __LINE__;

	// Matrix * Vector4 - column vector
	FVector4<T> v4(T(1), T(2), T(3), T(1));
	FVector4<T> Result4 = m * v4;
	if (Result4.x != T(11) || Result4.y != T(22) || Result4.z != T(33) || Result4.w != T(1))
		return __LINE__;

	// Vector3 * Matrix (row vector) - GLSL spec: v*M = (M^T * v)^T
	// For translation matrix: row 3 is [0,0,0,1], so no translation applied
	FVector3<T> v3b(T(1), T(2), T(3));
	FVector3<T> Result3b = v3b * m;
	if (Result3b.x != T(1) || Result3b.y != T(2) || Result3b.z != T(3))
		return __LINE__;

	// Vector4 * Matrix (row vector)
	// For translation matrix, the w-component calculation is:
	// w_result = v.x*m[3][0] + v.y*m[3][1] + v.z*m[3][2] + v.w*m[3][3]
	// = 1*10 + 2*20 + 3*30 + 1*1 = 141
	FVector4<T> v4b(T(1), T(2), T(3), T(1));
	FVector4<T> Result4b = v4b * m;
	if (Result4b.x != T(1) || Result4b.y != T(2) || Result4b.z != T(3) || Result4b.w != T(141))
		return __LINE__;

	// VectorMultiply3x3 (no translation)
	FMatrix4x4<T> m2;
	m2.ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	FVector3<T> v3c(T(1), T(2), T(3));
	FVector3<T> Result3c = m2.VectorMultiply3x3(v3c);
	if (Result3c.x != T(2) || Result3c.y != T(6) || Result3c.z != T(12))
		return __LINE__;

	// VectorMultiply3x3Transpose
	FVector3<T> Result3d = m2.VectorMultiply3x3Transpose(v3c);
	if (Result3d.x != T(2) || Result3d.y != T(6) || Result3d.z != T(12))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_FloatMethods
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_FloatMethods()
{
	const T Epsilon = T(0.0001);

	// Test rotation matrices
	FMatrix4x4<T> mX;
	mX.ConstructRotationX(FMath::DegToRad(T(90)));
	FVector3<T> vY(T(0), T(1), T(0));
	FVector3<T> ResultY = mX.VectorMultiply3x3(vY);
	if (FMath::Abs(ResultY.x - T(0)) > Epsilon ||
	    FMath::Abs(ResultY.y - T(0)) > Epsilon ||
	    FMath::Abs(ResultY.z - T(1)) > Epsilon)
		return __LINE__;

	FMatrix4x4<T> mY;
	mY.ConstructRotationY(FMath::DegToRad(T(90)));
	FVector3<T> vZ(T(0), T(0), T(1));
	FVector3<T> ResultZ = mY.VectorMultiply3x3(vZ);
	if (FMath::Abs(ResultZ.x - T(1)) > Epsilon ||
	    FMath::Abs(ResultZ.y - T(0)) > Epsilon ||
	    FMath::Abs(ResultZ.z - T(0)) > Epsilon)
		return __LINE__;

	FMatrix4x4<T> mZ;
	mZ.ConstructRotationZ(FMath::DegToRad(T(90)));
	FVector3<T> vX(T(1), T(0), T(0));
	FVector3<T> ResultX = mZ.VectorMultiply3x3(vX);
	if (FMath::Abs(ResultX.x - T(0)) > Epsilon ||
	    FMath::Abs(ResultX.y - T(1)) > Epsilon ||
	    FMath::Abs(ResultX.z - T(0)) > Epsilon)
		return __LINE__;

	// Test Transpose
	FMatrix4x4<T> m1;
	m1.ConstructIdentity();
	m1[0][1] = T(2);
	m1[1][0] = T(3);
	FMatrix4x4<T> m1T = m1.GetTranspose();
	if (m1T[0][1] != T(3) || m1T[1][0] != T(2))
		return __LINE__;

	m1.Transpose();
	if (m1[0][1] != T(3) || m1[1][0] != T(2))
		return __LINE__;

	// Test Transpose3x3
	FMatrix4x4<T> m2;
	m2.ConstructIdentity();
	m2[0][1] = T(2);
	m2[1][0] = T(3);
	m2[3][3] = T(5);
	m2.Transpose3x3();
	if (m2[0][1] != T(3) || m2[1][0] != T(2) || m2[3][3] != T(5))
		return __LINE__;

	// Test GetDeterminant - Identity matrix
	FMatrix4x4<T> mIdent = FMatrix4x4<T>::GetIdentity();
	T DetIdent = mIdent.GetDeterminant();
	if (FMath::Abs(DetIdent - T(1)) > Epsilon)
		return __LINE__;

	// Test GetDeterminant - Zero matrix
	FMatrix4x4<T> mZero = FMatrix4x4<T>::GetZero();
	T DetZero = mZero.GetDeterminant();
	if (FMath::Abs(DetZero - T(0)) > Epsilon)
		return __LINE__;

	// Test GetDeterminant - Scale matrix (determinant should be product of diagonal)
	FMatrix4x4<T> mScale;
	mScale.ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	T DetScale = mScale.GetDeterminant();
	if (FMath::Abs(DetScale - T(24)) > Epsilon) // 2*3*4*1 = 24
		return __LINE__;

	// Test Determinant - Known matrix
	FMatrix4x4<T> mTest(
		FVector4<T>(T(1), T(0), T(2), T(-1)),
		FVector4<T>(T(3), T(0), T(0), T(5)),
		FVector4<T>(T(2), T(1), T(4), T(-3)),
		FVector4<T>(T(1), T(0), T(5), T(0))
	);
	T DetTest = mTest.GetDeterminant();
	// Expected determinant: 30 (calculated manually or with reference)
	if (FMath::Abs(DetTest - T(30)) > Epsilon)
		return __LINE__;

	// Test Determinant - Rotation matrix (should be 1 or -1)
	FMatrix4x4<T> mRot;
	mRot.ConstructRotationZ(FMath::DegToRad(T(45)));
	T DetRot = mRot.GetDeterminant();
	if (FMath::Abs(FMath::Abs(DetRot) - T(1)) > Epsilon)
		return __LINE__;

	// Test Inverse for identity
	FMatrix4x4<T> m3 = FMatrix4x4<T>::GetIdentity();
	bool bInverted = m3.Inverse();
	if (!bInverted)
		return __LINE__;
	// Identity inverted should still be identity
	if (m3[0][0] != T(1) || m3[1][1] != T(1) || m3[2][2] != T(1) || m3[3][3] != T(1))
		return __LINE__;

	// Test GetInverse
	FMatrix4x4<T> m4 = FMatrix4x4<T>::GetIdentity();
	m4[0][0] = T(2);
	FMatrix4x4<T> m4Inv = m4.GetInverse();
	if (FMath::Abs(m4Inv[0][0] - T(0.5)) > Epsilon)
		return __LINE__;

	// Test that Determinant matches what Inverse uses
	FMatrix4x4<T> mDetTest;
	mDetTest.ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	T DetBeforeInv = mDetTest.GetDeterminant();
	FMatrix4x4<T> mDetTestCopy = mDetTest;
	if (!mDetTestCopy.Inverse())
		return __LINE__;
	T DetAfterInv = mDetTestCopy.GetDeterminant();
	// Determinant of inverse should be 1/determinant of original
	if (FMath::Abs(DetBeforeInv * DetAfterInv - T(1)) > Epsilon)
		return __LINE__;

	// Test InverseOrthogonal and GetInverseOrthogonal
	FMatrix4x4<T> m5;
	m5.ConstructRotationZ(FMath::DegToRad(T(45)));
	m5.SetTranslation(FVector3<T>(T(10), T(20), T(30)));

	FMatrix4x4<T> m5Inv = m5.GetInverseOrthogonal();
	FMatrix4x4<T> ShouldBeIdentity = m5 * m5Inv;

	// Check if result is close to identity
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			T Expected = (i == j) ? T(1) : T(0);
			if (FMath::Abs(ShouldBeIdentity[i][j] - Expected) > Epsilon)
				return __LINE__;
		}
	}

	// Test OrthoNormalize and IsOrthonormal
	FMatrix4x4<T> m6;
	m6.ConstructIdentity();
	m6.SetXAxis(FVector3<T>(T(2), T(0), T(0)));
	m6.SetYAxis(FVector3<T>(T(0), T(3), T(0)));
	m6.SetZAxis(FVector3<T>(T(0), T(0), T(4)));

	if (m6.IsOrthonormal())
		return __LINE__;

	m6.OrthoNormalize();
	if (!m6.IsOrthonormal())
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4_TransformMethods
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4_TransformMethods()
{
	const T Epsilon = T(0.0001);

	// Test Translate
	FMatrix4x4<T> m1;
	m1.ConstructIdentity();
	m1.Translate(FVector3<T>(T(10), T(20), T(30)));
	FVector3<T> Trans = m1.GetTranslation();
	if (Trans.x != T(10) || Trans.y != T(20) || Trans.z != T(30))
		return __LINE__;

	// Test Scale
	FMatrix4x4<T> m2;
	m2.ConstructIdentity();
	m2.Scale(FVector3<T>(T(2), T(3), T(4)));
	if (m2[0][0] != T(2) || m2[1][1] != T(3) || m2[2][2] != T(4))
		return __LINE__;

	// Test RotateX
	FMatrix4x4<T> m3;
	m3.ConstructIdentity();
	m3.RotateX(FMath::DegToRad(T(90)));
	FVector3<T> v1(T(0), T(1), T(0));
	FVector3<T> Result1 = m3.VectorMultiply3x3(v1);
	if (FMath::Abs(Result1.x - T(0)) > Epsilon ||
	    FMath::Abs(Result1.y - T(0)) > Epsilon ||
	    FMath::Abs(Result1.z - T(1)) > Epsilon)
		return __LINE__;

	// Test RotateY
	FMatrix4x4<T> m4;
	m4.ConstructIdentity();
	m4.RotateY(FMath::DegToRad(T(90)));
	FVector3<T> v2(T(0), T(0), T(1));
	FVector3<T> Result2 = m4.VectorMultiply3x3(v2);
	if (FMath::Abs(Result2.x - T(1)) > Epsilon ||
	    FMath::Abs(Result2.y - T(0)) > Epsilon ||
	    FMath::Abs(Result2.z - T(0)) > Epsilon)
		return __LINE__;

	// Test RotateZ
	FMatrix4x4<T> m5;
	m5.ConstructIdentity();
	m5.RotateZ(FMath::DegToRad(T(90)));
	FVector3<T> v3(T(1), T(0), T(0));
	FVector3<T> Result3 = m5.VectorMultiply3x3(v3);
	if (FMath::Abs(Result3.x - T(0)) > Epsilon ||
	    FMath::Abs(Result3.y - T(1)) > Epsilon ||
	    FMath::Abs(Result3.z - T(0)) > Epsilon)
		return __LINE__;

	// Test ConstructRotationXYZ
	FMatrix4x4<T> m6;
	m6.ConstructRotationXYZ(FMath::DegToRad(T(90)), T(0), T(0));
	FVector3<T> v4(T(0), T(1), T(0));
	FVector3<T> Result4 = m6.VectorMultiply3x3(v4);
	if (FMath::Abs(Result4.x - T(0)) > Epsilon ||
	    FMath::Abs(Result4.y - T(0)) > Epsilon ||
	    FMath::Abs(Result4.z - T(1)) > Epsilon)
		return __LINE__;

	// Test ConstructArbitraryRotation and RotateArbitrary
	FMatrix4x4<T> m7;
	FVector3<T> Origin(T(0), T(0), T(0));
	FVector3<T> Axis(T(0), T(0), T(1));
	m7.ConstructArbitraryRotation(Origin, Axis, FMath::DegToRad(T(90)));
	FVector3<T> v5(T(1), T(0), T(0));
	FVector3<T> Result5 = m7.VectorMultiply3x3(v5);
	if (FMath::Abs(Result5.x - T(0)) > Epsilon ||
	    FMath::Abs(Result5.y - T(1)) > Epsilon ||
	    FMath::Abs(Result5.z - T(0)) > Epsilon)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FMatrix4x4_float32
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FMatrix4x4_float32()
{
	int Result = 0;

	Result = TestFMatrix4x4_Construction<float32>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_Accessors<float32>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_TransformAccessors<float32>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_ConstructMethods<float32>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_Operators<float32>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_VectorMultiply<float32>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_FloatMethods<float32>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_TransformMethods<float32>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FMatrix4x4<float32>", FUnitTest_FMatrix4x4_float32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FMatrix4x4_float64
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FMatrix4x4_float64()
{
	int Result = 0;

	Result = TestFMatrix4x4_Construction<float64>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_Accessors<float64>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_TransformAccessors<float64>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_ConstructMethods<float64>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_Operators<float64>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_VectorMultiply<float64>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_FloatMethods<float64>();
	if (Result != 0)
		return Result;

	Result = TestFMatrix4x4_TransformMethods<float64>();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FMatrix4x4<float64>", FUnitTest_FMatrix4x4_float64);
