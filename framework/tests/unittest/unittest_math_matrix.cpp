// ----------------------------------------------------------------
// File: unittest_math_matrix.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <type_traits>
#include <framework/base/math/mat4.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/math.h>
#include "unittester.h"

// ----------------------------------------------------------------
// Function:	TestFMatrix4x4
// Description:	Test all FMatrix4x4 functionality
// ----------------------------------------------------------------
template <typename T>
static int TestFMatrix4x4()
{
	const T Epsilon = T(0.0001);

	// ===== Constructors =====

	// Copy constructor
	FMatrix4x4<T> m0 = FMatrix4x4<T>::ConstructIdentity();
	FMatrix4x4<T> m0Copy(m0);
	if (m0Copy[0][0] != T(1) || m0Copy[1][1] != T(1) || m0Copy[2][2] != T(1) || m0Copy[3][3] != T(1))
		return __LINE__;

	// Constructor from three column vectors (FVector3)
	FVector3<T> X(T(1), T(0), T(0));
	FVector3<T> Y(T(0), T(1), T(0));
	FVector3<T> Z(T(0), T(0), T(1));
	FMatrix4x4<T> m1(X, Y, Z);
	if (m1[0][0] != T(1) || m1[1][1] != T(1) || m1[2][2] != T(1) || m1[3][3] != T(1))
		return __LINE__;

	// Constructor from four column vectors (FVector4)
	FVector4<T> C0(T(1), T(2), T(3), T(4));
	FVector4<T> C1(T(5), T(6), T(7), T(8));
	FVector4<T> C2(T(9), T(10), T(11), T(12));
	FVector4<T> C3(T(13), T(14), T(15), T(16));
	FMatrix4x4<T> m2(C0, C1, C2, C3);
	if (m2[0][0] != T(1) || m2[0][1] != T(2) || m2[1][0] != T(5) || m2[1][1] != T(6))
		return __LINE__;
	if (m2[3][3] != T(16))
		return __LINE__;

	// Constructor from array
	T pArr[16] = { T(1), T(2), T(3), T(4), T(5), T(6), T(7), T(8),
		T(9), T(10), T(11), T(12), T(13), T(14), T(15), T(16) };
	FMatrix4x4<T> m3(pArr);
	if (m3[0][0] != T(1) || m3[0][1] != T(2) || m3[1][0] != T(5))
		return __LINE__;

	// Typecast constructor (test only for float32)
	if constexpr (std::is_same_v<T, float32>)
	{
		FMatrix4x4<float64> M4Double = FMatrix4x4<float64>::ConstructIdentity();
		FMatrix4x4<float32> M4Float(M4Double);
		if (M4Float[0][0] != T(1) || M4Float[1][1] != T(1))
			return __LINE__;
	}

	// ===== Member Methods: Translate =====

	// Test Translate(FVector3) on identity matrix
	FMatrix4x4<T> m1t = FMatrix4x4<T>::ConstructIdentity();
	m1t.Translate(FVector3<T>(T(10), T(20), T(30)));
	FVector3<T> Trans1 = m1t.GetTranslation();
	if (Trans1.x != T(10) || Trans1.y != T(20) || Trans1.z != T(30))
		return __LINE__;

	// Test Translate(FVector4) on identity matrix
	FMatrix4x4<T> m2t = FMatrix4x4<T>::ConstructIdentity();
	m2t.Translate(FVector4<T>(T(5), T(10), T(15), T(1)));
	FVector3<T> Trans2 = m2t.GetTranslation();
	if (Trans2.x != T(5) || Trans2.y != T(10) || Trans2.z != T(15))
		return __LINE__;

	// Test Translate with scaled matrix - performs T*M (left-multiply)
	// Translation is transformed through the existing matrix
	FMatrix4x4<T> m3t = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	m3t.Translate(FVector3<T>(T(10), T(20), T(30)));
	if (m3t[0][0] != T(2) || m3t[1][1] != T(3) || m3t[2][2] != T(4))
		return __LINE__;
	FVector3<T> Trans3 = m3t.GetTranslation();
	if (Trans3.x != T(20) || Trans3.y != T(60) || Trans3.z != T(120))
		return __LINE__;

	// ===== Member Methods: Scale =====

	// Test Scale(FVector3) on identity matrix
	FMatrix4x4<T> m7 = FMatrix4x4<T>::ConstructIdentity();
	m7.Scale(FVector3<T>(T(2), T(3), T(4)));
	if (m7[0][0] != T(2) || m7[1][1] != T(3) || m7[2][2] != T(4))
		return __LINE__;

	// Test Scale(FVector4) on identity matrix
	FMatrix4x4<T> m8 = FMatrix4x4<T>::ConstructIdentity();
	m8.Scale(FVector4<T>(T(2), T(3), T(4), T(1)));
	if (m8[0][0] != T(2) || m8[1][1] != T(3) || m8[2][2] != T(4))
		return __LINE__;

	// Test Scale with translated matrix - performs M*S (right-multiply)
	// Scale affects columns 0-2 (basis vectors), translation column is preserved
	FMatrix4x4<T> m9Scale = FMatrix4x4<T>::ConstructTranslation(FVector3<T>(T(10), T(20), T(30)));
	m9Scale.Scale(FVector3<T>(T(2), T(3), T(4)));
	FVector3<T> TransAfterScale = m9Scale.GetTranslation();
	if (TransAfterScale.x != T(10) || TransAfterScale.y != T(20) || TransAfterScale.z != T(30))
		return __LINE__;
	if (m9Scale[0][0] != T(2) || m9Scale[1][1] != T(3) || m9Scale[2][2] != T(4))
		return __LINE__;

	// ===== Member Methods: Inverse =====

	// Test Inverse on identity matrix
	FMatrix4x4<T> m1i = FMatrix4x4<T>::ConstructIdentity();
	bool bInverted = m1i.Inverse();
	if (!bInverted)
		return __LINE__;
	if (m1i[0][0] != T(1) || m1i[1][1] != T(1) || m1i[2][2] != T(1) || m1i[3][3] != T(1))
		return __LINE__;

	// Test Inverse with scaling matrix - verify M * M^-1 = Identity
	FMatrix4x4<T> m2i = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	FMatrix4x4<T> M2Copy = m2i;
	if (!M2Copy.Inverse())
		return __LINE__;
	FMatrix4x4<T> ShouldBeIdentity = m2i * M2Copy;
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			T Expected = (i == j) ? T(1) : T(0);
			if (FMath::Abs(ShouldBeIdentity[i][j] - Expected) > Epsilon)
				return __LINE__;
		}
	}

	// ===== Member Methods: InverseOrthogonal =====

	// Test InverseOrthogonal on rotation matrix with translation
	FMatrix4x4<T> m3i = FMatrix4x4<T>::ConstructRotationZ(FMath::DegToRad(T(45)));
	m3i.SetTranslation(FVector3<T>(T(10), T(20), T(30)));

	FMatrix4x4<T> M3Inv = m3i;
	M3Inv.InverseOrthogonal();
	FMatrix4x4<T> Result = m3i * M3Inv;

	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			T Expected = (i == j) ? T(1) : T(0);
			if (FMath::Abs(Result[i][j] - Expected) > Epsilon)
				return __LINE__;
		}
	}

	// ===== Member Methods: Transpose =====

	// Test Transpose on full matrix
	FMatrix4x4<T> m4i = FMatrix4x4<T>::ConstructIdentity();
	m4i[0][1] = T(2);
	m4i[1][0] = T(3);
	m4i.Transpose();
	if (m4i[0][1] != T(3) || m4i[1][0] != T(2))
		return __LINE__;

	// ===== Member Methods: Transpose3x3 =====

	// Test Transpose3x3 - preserves translation and bottom row
	FMatrix4x4<T> m5i = FMatrix4x4<T>::ConstructIdentity();
	m5i[0][1] = T(2);
	m5i[1][0] = T(3);
	m5i[3][3] = T(5);
	m5i.Transpose3x3();
	if (m5i[0][1] != T(3) || m5i[1][0] != T(2) || m5i[3][3] != T(5))
		return __LINE__;

	// ===== Member Methods: OrthoNormalize =====

	// Test OrthoNormalize basic functionality
	FMatrix4x4<T> m6i = FMatrix4x4<T>::ConstructIdentity();
	m6i.SetXAxis(FVector3<T>(T(2), T(0), T(0)));
	m6i.SetYAxis(FVector3<T>(T(0), T(3), T(0)));
	m6i.SetZAxis(FVector3<T>(T(0), T(0), T(4)));

	if (m6i.IsOrthonormal())
		return __LINE__;

	m6i.OrthoNormalize();
	if (!m6i.IsOrthonormal())
		return __LINE__;

	// Test OrthoNormalize preserves translation and bottom row
	FMatrix4x4<T> m7i = FMatrix4x4<T>::ConstructIdentity();
	m7i.SetColumn(0, FVector4<T>(T(2), T(0), T(0), T(0.1)));
	m7i.SetColumn(1, FVector4<T>(T(0), T(3), T(0), T(0.2)));
	m7i.SetColumn(2, FVector4<T>(T(0), T(0), T(4), T(0.3)));
	m7i.SetColumn(3, FVector4<T>(T(10), T(20), T(30), T(2)));

	FVector3<T> OriginalTranslation = m7i.GetTranslation();
	T Original_03 = m7i[0][3];
	T Original_13 = m7i[1][3];
	T Original_23 = m7i[2][3];
	T Original_33 = m7i[3][3];

	m7i.OrthoNormalize();

	FVector3<T> NewTranslation = m7i.GetTranslation();
	if (FMath::Abs(NewTranslation.x - OriginalTranslation.x) > Epsilon ||
		FMath::Abs(NewTranslation.y - OriginalTranslation.y) > Epsilon ||
		FMath::Abs(NewTranslation.z - OriginalTranslation.z) > Epsilon)
		return __LINE__;

	if (FMath::Abs(m7i[0][3] - Original_03) > Epsilon ||
		FMath::Abs(m7i[1][3] - Original_13) > Epsilon ||
		FMath::Abs(m7i[2][3] - Original_23) > Epsilon ||
		FMath::Abs(m7i[3][3] - Original_33) > Epsilon)
		return __LINE__;

	// ===== Member Methods: IsOrthonormal =====

	// IsOrthonormal tested above with OrthoNormalize

	// ===== Member Methods: Transform3x3 =====

	FMatrix4x4<T> mTransform = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));

	// Transform3x3(FVector3) - transform using 3x3 submatrix
	FVector3<T> v3Transform(T(1), T(2), T(3));
	FVector3<T> Result3Transform = mTransform.Transform3x3(v3Transform);
	if (Result3Transform.x != T(2) || Result3Transform.y != T(6) || Result3Transform.z != T(12))
		return __LINE__;

	// Transform3x3(FVector4) - transform xyz, preserve w
	FVector4<T> v4Transform(T(1), T(2), T(3), T(5));
	FVector4<T> Result4Transform = mTransform.Transform3x3(v4Transform);
	if (Result4Transform.x != T(2) || Result4Transform.y != T(6) || Result4Transform.z != T(12) || Result4Transform.w != T(5))
		return __LINE__;

	// Test that Transform3x3 ignores translation column
	FMatrix4x4<T> mTransformWithTranslation = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	mTransformWithTranslation.SetTranslation(FVector3<T>(T(100), T(200), T(300)));
	FVector3<T> v3NoTrans(T(1), T(2), T(3));
	FVector3<T> Result3NoTrans = mTransformWithTranslation.Transform3x3(v3NoTrans);
	if (Result3NoTrans.x != T(2) || Result3NoTrans.y != T(6) || Result3NoTrans.z != T(12))
		return __LINE__;

	// ===== Member Methods: TransformTransposed3x3 =====

	// TransformTransposed3x3(FVector3) - transform using transposed 3x3
	FVector3<T> Result3T = mTransform.TransformTransposed3x3(v3Transform);
	if (Result3T.x != T(2) || Result3T.y != T(6) || Result3T.z != T(12))
		return __LINE__;

	// TransformTransposed3x3(FVector4) - transform xyz, preserve w
	FVector4<T> Result4T = mTransform.TransformTransposed3x3(v4Transform);
	if (Result4T.x != T(2) || Result4T.y != T(6) || Result4T.z != T(12) || Result4T.w != T(5))
		return __LINE__;

	// ===== Operators =====

	// Test matrix multiplication: Scale * Translation
	FMatrix4x4<T> m1op = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	FMatrix4x4<T> m2op = FMatrix4x4<T>::ConstructTranslation(FVector3<T>(T(10), T(20), T(30)));
	FMatrix4x4<T> m3op = m1op * m2op;

	if (m3op[0][0] != T(2) || m3op[1][1] != T(3) || m3op[2][2] != T(4))
		return __LINE__;

	if (m3op[3][0] != T(20) || m3op[3][1] != T(60) || m3op[3][2] != T(120))
		return __LINE__;

	// Test matrix multiplication associativity: (A * B) * C == A * (B * C)
	FMatrix4x4<T> mA = FMatrix4x4<T>::ConstructRotationZ(FMath::DegToRad(T(30)));
	FMatrix4x4<T> mB = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(2), T(2)));
	FMatrix4x4<T> mC = FMatrix4x4<T>::ConstructTranslation(FVector3<T>(T(5), T(10), T(15)));

	FMatrix4x4<T> mAB_C = (mA * mB) * mC;
	FMatrix4x4<T> mA_BC = mA * (mB * mC);

	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			if (FMath::Abs(mAB_C[i][j] - mA_BC[i][j]) > Epsilon)
				return __LINE__;
		}
	}

	// Matrix * Vector3 (column vector)
	FMatrix4x4<T> m5op = FMatrix4x4<T>::ConstructTranslation(FVector3<T>(T(10), T(20), T(30)));
	FVector3<T> v3op(T(1), T(2), T(3));
	FVector3<T> Result3op = m5op * v3op;
	if (Result3op.x != T(11) || Result3op.y != T(22) || Result3op.z != T(33))
		return __LINE__;

	// Matrix * Vector4 (column vector)
	FVector4<T> v4op(T(1), T(2), T(3), T(1));
	FVector4<T> Result4op = m5op * v4op;
	if (Result4op.x != T(11) || Result4op.y != T(22) || Result4op.z != T(33) || Result4op.w != T(1))
		return __LINE__;

	// Vector3 * Matrix (row vector)
	FVector3<T> V3b(T(1), T(2), T(3));
	FVector3<T> Result3b = V3b * m5op;
	if (Result3b.x != T(1) || Result3b.y != T(2) || Result3b.z != T(3))
		return __LINE__;

	// Vector4 * Matrix (row vector)
	FVector4<T> V4b(T(1), T(2), T(3), T(1));
	FVector4<T> Result4b = V4b * m5op;
	if (Result4b.x != T(1) || Result4b.y != T(2) || Result4b.z != T(3) || Result4b.w != T(141))
		return __LINE__;

	// Matrix *= operator
	FMatrix4x4<T> m4op = FMatrix4x4<T>::ConstructIdentity();
	m4op *= m1op;
	if (m4op[0][0] != T(2) || m4op[1][1] != T(3) || m4op[2][2] != T(4))
		return __LINE__;

	// Test equality operator ==
	FMatrix4x4<T> m6op = FMatrix4x4<T>::ConstructIdentity();
	FMatrix4x4<T> m7op = FMatrix4x4<T>::ConstructIdentity();
	if (!(m6op == m7op))
		return __LINE__;

	// Test inequality operator !=
	if (m6op != m7op)
		return __LINE__;

	// Test assignment operator =
	FMatrix4x4<T> m8op = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	FMatrix4x4<T> m9op;
	m9op = m8op;
	if (m9op[0][0] != T(2) || m9op[1][1] != T(3) || m9op[2][2] != T(4))
		return __LINE__;

	// ===== Accessors =====

	// Test array subscript operator [][]
	FMatrix4x4<T> mAccessor = FMatrix4x4<T>::ConstructIdentity();
	if (mAccessor[0][0] != T(1) || mAccessor[1][1] != T(1) || mAccessor[2][2] != T(1) || mAccessor[3][3] != T(1))
		return __LINE__;

	// Test SetColumn / GetColumn
	FVector4<T> Col4(T(12), T(13), T(14), T(15));
	mAccessor.SetColumn(1, Col4);
	FVector4<T> RetrievedCol4 = mAccessor.GetColumn(1);
	if (RetrievedCol4.x != T(12) || RetrievedCol4.y != T(13) || RetrievedCol4.z != T(14) || RetrievedCol4.w != T(15))
		return __LINE__;

	// Test SetColumn3 / GetColumn3
	FVector3<T> Col3(T(9), T(10), T(11));
	mAccessor.SetColumn3(0, Col3);
	FVector3<T> RetrievedCol3 = mAccessor.GetColumn3(0);
	if (RetrievedCol3.x != T(9) || RetrievedCol3.y != T(10) || RetrievedCol3.z != T(11))
		return __LINE__;

	// Test SetColumn3 preserves w component
	FMatrix4x4<T> mColW = FMatrix4x4<T>::ConstructIdentity();
	mColW.SetColumn(2, FVector4<T>(T(1), T(2), T(3), T(99)));
	mColW.SetColumn3(2, FVector3<T>(T(5), T(6), T(7)));
	FVector4<T> ColWCheck = mColW.GetColumn(2);
	if (ColWCheck.x != T(5) || ColWCheck.y != T(6) || ColWCheck.z != T(7) || ColWCheck.w != T(99))
		return __LINE__;

	// Test SetRow / GetRow
	FVector4<T> Row4(T(5), T(6), T(7), T(8));
	mAccessor.SetRow(2, Row4);
	FVector4<T> Retrieved4 = mAccessor.GetRow(2);
	if (Retrieved4.x != T(5) || Retrieved4.y != T(6) || Retrieved4.z != T(7) || Retrieved4.w != T(8))
		return __LINE__;

	// Test SetRow3 / GetRow3
	FVector3<T> Row3(T(2), T(3), T(4));
	mAccessor.SetRow3(1, Row3);
	FVector3<T> Retrieved3 = mAccessor.GetRow3(1);
	if (Retrieved3.x != T(2) || Retrieved3.y != T(3) || Retrieved3.z != T(4))
		return __LINE__;

	// Test SetRow3 preserves w component
	FMatrix4x4<T> mRowW = FMatrix4x4<T>::ConstructIdentity();
	mRowW.SetRow(1, FVector4<T>(T(1), T(2), T(3), T(88)));
	mRowW.SetRow3(1, FVector3<T>(T(7), T(8), T(9)));
	FVector4<T> RowWCheck = mRowW.GetRow(1);
	if (RowWCheck.x != T(7) || RowWCheck.y != T(8) || RowWCheck.z != T(9) || RowWCheck.w != T(88))
		return __LINE__;

	// Test GetRow3 returns only xyz components
	FMatrix4x4<T> mGetRow3Test = FMatrix4x4<T>::ConstructIdentity();
	mGetRow3Test.SetRow(0, FVector4<T>(T(11), T(22), T(33), T(44)));
	FVector3<T> Row3Test = mGetRow3Test.GetRow3(0);
	if (Row3Test.x != T(11) || Row3Test.y != T(22) || Row3Test.z != T(33))
		return __LINE__;

	// Test GetColumn3 returns only xyz components
	FMatrix4x4<T> mGetCol3Test = FMatrix4x4<T>::ConstructIdentity();
	mGetCol3Test.SetColumn(1, FVector4<T>(T(15), T(25), T(35), T(45)));
	FVector3<T> Col3Test = mGetCol3Test.GetColumn3(1);
	if (Col3Test.x != T(15) || Col3Test.y != T(25) || Col3Test.z != T(35))
		return __LINE__;

	// Test SetXAxis / GetXAxis
	FVector3<T> XAxis(T(1), T(0), T(0));
	mAccessor.SetXAxis(XAxis);
	FVector3<T> RetrievedX = mAccessor.GetXAxis();
	if (RetrievedX.x != T(1) || RetrievedX.y != T(0) || RetrievedX.z != T(0))
		return __LINE__;

	// Test SetXAxis preserves w component
	FMatrix4x4<T> mXAxisW = FMatrix4x4<T>::ConstructIdentity();
	mXAxisW[0][3] = T(77);
	mXAxisW.SetXAxis(FVector3<T>(T(2), T(0), T(0)));
	if (mXAxisW[0][0] != T(2) || mXAxisW[0][1] != T(0) || mXAxisW[0][2] != T(0) || mXAxisW[0][3] != T(77))
		return __LINE__;

	// Test SetYAxis / GetYAxis
	FVector3<T> YAxis(T(0), T(1), T(0));
	mAccessor.SetYAxis(YAxis);
	FVector3<T> RetrievedY = mAccessor.GetYAxis();
	if (RetrievedY.x != T(0) || RetrievedY.y != T(1) || RetrievedY.z != T(0))
		return __LINE__;

	// Test SetYAxis preserves w component
	FMatrix4x4<T> mYAxisW = FMatrix4x4<T>::ConstructIdentity();
	mYAxisW[1][3] = T(66);
	mYAxisW.SetYAxis(FVector3<T>(T(0), T(3), T(0)));
	if (mYAxisW[1][0] != T(0) || mYAxisW[1][1] != T(3) || mYAxisW[1][2] != T(0) || mYAxisW[1][3] != T(66))
		return __LINE__;

	// Test SetZAxis / GetZAxis
	FVector3<T> ZAxis(T(0), T(0), T(1));
	mAccessor.SetZAxis(ZAxis);
	FVector3<T> RetrievedZ = mAccessor.GetZAxis();
	if (RetrievedZ.x != T(0) || RetrievedZ.y != T(0) || RetrievedZ.z != T(1))
		return __LINE__;

	// Test SetZAxis preserves w component
	FMatrix4x4<T> mZAxisW = FMatrix4x4<T>::ConstructIdentity();
	mZAxisW[2][3] = T(55);
	mZAxisW.SetZAxis(FVector3<T>(T(0), T(0), T(4)));
	if (mZAxisW[2][0] != T(0) || mZAxisW[2][1] != T(0) || mZAxisW[2][2] != T(4) || mZAxisW[2][3] != T(55))
		return __LINE__;

	// Test SetTranslation / GetTranslation
	FVector3<T> Translation(T(10), T(20), T(30));
	mAccessor.SetTranslation(Translation);
	FVector3<T> RetrievedT = mAccessor.GetTranslation();
	if (RetrievedT.x != T(10) || RetrievedT.y != T(20) || RetrievedT.z != T(30))
		return __LINE__;

	// Test GetPtr - non-const and const versions
	FMatrix4x4<T> m2Accessor = FMatrix4x4<T>::ConstructIdentity();
	T* Ptr = m2Accessor.GetPtr();
	if (Ptr[0] != T(1) || Ptr[5] != T(1) || Ptr[10] != T(1) || Ptr[15] != T(1))
		return __LINE__;

	const T* ConstPtr = m2Accessor.GetPtr();
	if (ConstPtr[0] != T(1))
		return __LINE__;

	// ===== Static Methods =====

	// Test ConstructZero
	FMatrix4x4<T> m1s = FMatrix4x4<T>::ConstructZero();
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			if (m1s[i][j] != T(0))
				return __LINE__;
		}
	}

	// Test ConstructIdentity
	FMatrix4x4<T> m2s = FMatrix4x4<T>::ConstructIdentity();
	if (m2s[0][0] != T(1) || m2s[1][1] != T(1) || m2s[2][2] != T(1) || m2s[3][3] != T(1))
		return __LINE__;
	if (m2s[0][1] != T(0) || m2s[0][2] != T(0) || m2s[1][0] != T(0))
		return __LINE__;

	// Test ConstructTranslation
	FMatrix4x4<T> m3s = FMatrix4x4<T>::ConstructTranslation(FVector3<T>(T(5), T(6), T(7)));
	if (m3s[3][0] != T(5) || m3s[3][1] != T(6) || m3s[3][2] != T(7))
		return __LINE__;

	// Test ConstructRotationX - rotates Y-axis to Z-axis
	FMatrix4x4<T> m4s = FMatrix4x4<T>::ConstructRotationX(FMath::DegToRad(T(90)));
	FVector3<T> VYs(T(0), T(1), T(0));
	FVector3<T> ResultYs = m4s.Transform3x3(VYs);
	if (FMath::Abs(ResultYs.x - T(0)) > Epsilon ||
	    FMath::Abs(ResultYs.y - T(0)) > Epsilon ||
	    FMath::Abs(ResultYs.z - T(1)) > Epsilon)
		return __LINE__;

	// Test ConstructRotationY - rotates Z-axis to X-axis
	FMatrix4x4<T> m5s = FMatrix4x4<T>::ConstructRotationY(FMath::DegToRad(T(90)));
	FVector3<T> VZs(T(0), T(0), T(1));
	FVector3<T> ResultZs = m5s.Transform3x3(VZs);
	if (FMath::Abs(ResultZs.x - T(1)) > Epsilon ||
	    FMath::Abs(ResultZs.y - T(0)) > Epsilon ||
	    FMath::Abs(ResultZs.z - T(0)) > Epsilon)
		return __LINE__;

	// Test ConstructRotationZ - rotates X-axis to Y-axis
	FMatrix4x4<T> m6s = FMatrix4x4<T>::ConstructRotationZ(FMath::DegToRad(T(90)));
	FVector3<T> VXs(T(1), T(0), T(0));
	FVector3<T> ResultXs = m6s.Transform3x3(VXs);
	if (FMath::Abs(ResultXs.x - T(0)) > Epsilon ||
	    FMath::Abs(ResultXs.y - T(1)) > Epsilon ||
	    FMath::Abs(ResultXs.z - T(0)) > Epsilon)
		return __LINE__;

	// Test ConstructRotationXYZ with known values
	FMatrix4x4<T> m7s = FMatrix4x4<T>::ConstructRotationXYZ(FMath::DegToRad(T(30)), FMath::DegToRad(T(45)), FMath::DegToRad(T(60)));
	FVector3<T> v1s(T(1), T(0), T(0));
	FVector3<T> Result1s = m7s.Transform3x3(v1s);
	if (FMath::Abs(Result1s.x - T(0.353553355)) > Epsilon ||
	    FMath::Abs(Result1s.y - T(0.926776707)) > Epsilon ||
	    FMath::Abs(Result1s.z - T(0.126826555)) > Epsilon)
		return __LINE__;

	// Test ConstructArbitraryRotation - rotation around Z-axis at origin
	FVector3<T> OriginStatic(T(0), T(0), T(0));
	FVector3<T> AxisZStatic(T(0), T(0), T(1));
	FMatrix4x4<T> m8s = FMatrix4x4<T>::ConstructArbitraryRotation(OriginStatic, AxisZStatic, FMath::DegToRad(T(90)));
	FVector3<T> v2s(T(1), T(0), T(0));
	FVector3<T> Result2s = m8s.Transform3x3(v2s);
	if (FMath::Abs(Result2s.x - T(0)) > Epsilon ||
	    FMath::Abs(Result2s.y - T(1)) > Epsilon ||
	    FMath::Abs(Result2s.z - T(0)) > Epsilon)
		return __LINE__;

	// Test ConstructArbitraryRotation - rotation around offset axis
	FVector3<T> OriginOff(T(1), T(2), T(3));
	FVector3<T> AxisY(T(0), T(1), T(0));
	FMatrix4x4<T> m8sOff = FMatrix4x4<T>::ConstructArbitraryRotation(OriginOff, AxisY, FMath::DegToRad(T(180)));

	// Point on axis should remain unchanged
	FVector3<T> PointOnAxis = OriginOff + FVector3<T>(T(0), T(1), T(0));
	FVector3<T> PointOnAxisResult = m8sOff * PointOnAxis;
	if (FMath::Abs(PointOnAxisResult.x - PointOnAxis.x) > Epsilon ||
	    FMath::Abs(PointOnAxisResult.y - PointOnAxis.y) > Epsilon ||
	    FMath::Abs(PointOnAxisResult.z - PointOnAxis.z) > Epsilon)
		return __LINE__;

	// Point offset from axis should rotate 180° around origin
	FVector3<T> PointOffAxis(T(2), T(2), T(3));
	FVector3<T> PointOffAxisResult = m8sOff * PointOffAxis;
	if (FMath::Abs(PointOffAxisResult.x - T(0)) > Epsilon ||
	    FMath::Abs(PointOffAxisResult.y - T(2)) > Epsilon ||
	    FMath::Abs(PointOffAxisResult.z - T(3)) > Epsilon)
		return __LINE__;

	// Test ConstructScaling
	FMatrix4x4<T> m9s = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	if (m9s[0][0] != T(2) || m9s[1][1] != T(3) || m9s[2][2] != T(4) || m9s[3][3] != T(1))
		return __LINE__;

	// Test Determinant - Identity matrix
	FMatrix4x4<T> MIdent = FMatrix4x4<T>::ConstructIdentity();
	T DetIdent = FMatrix4x4<T>::Determinant(MIdent);
	if (FMath::Abs(DetIdent - T(1)) > Epsilon)
		return __LINE__;

	// Test Determinant - Zero matrix
	FMatrix4x4<T> MZero = FMatrix4x4<T>::ConstructZero();
	T DetZero = FMatrix4x4<T>::Determinant(MZero);
	if (FMath::Abs(DetZero - T(0)) > Epsilon)
		return __LINE__;

	// Test Inverse fails on singular matrix and leaves data unchanged
	FMatrix4x4<T> MSingular(
		FVector4<T>(T(1), T(2), T(3), T(4)),
		FVector4<T>(T(2), T(4), T(6), T(8)),
		FVector4<T>(T(0), T(0), T(0), T(0)),
		FVector4<T>(T(1), T(1), T(1), T(1))
	);
	FMatrix4x4<T> MSingularCopy = MSingular;
	if (MSingularCopy.Inverse())
		return __LINE__;
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			if (MSingularCopy[i][j] != MSingular[i][j])
				return __LINE__;
		}
	}

	// Test Determinant - Scale matrix
	FMatrix4x4<T> MScale = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(2), T(3), T(4)));
	T DetScale = FMatrix4x4<T>::Determinant(MScale);
	if (FMath::Abs(DetScale - T(24)) > Epsilon)
		return __LINE__;

	// Test Determinant - Negative scale values
	FMatrix4x4<T> MNegScale = FMatrix4x4<T>::ConstructScaling(FVector3<T>(T(-2), T(3), T(-4)));
	T DetNegScale = FMatrix4x4<T>::Determinant(MNegScale);
	if (FMath::Abs(DetNegScale - T(24)) > Epsilon)
		return __LINE__;
	if (MNegScale[0][0] != T(-2) || MNegScale[1][1] != T(3) || MNegScale[2][2] != T(-4))
		return __LINE__;

	// Test Determinant - Known matrix
	FMatrix4x4<T> MTest(
		FVector4<T>(T(1), T(0), T(2), T(-1)),
		FVector4<T>(T(3), T(0), T(0), T(5)),
		FVector4<T>(T(2), T(1), T(4), T(-3)),
		FVector4<T>(T(1), T(0), T(5), T(0))
	);
	T DetTest = FMatrix4x4<T>::Determinant(MTest);
	if (FMath::Abs(DetTest - T(30)) > Epsilon)
		return __LINE__;

	// Test Determinant - Rotation matrix should be ±1
	FMatrix4x4<T> MRot = FMatrix4x4<T>::ConstructRotationZ(FMath::DegToRad(T(45)));
	T DetRot = FMatrix4x4<T>::Determinant(MRot);
	if (FMath::Abs(FMath::Abs(DetRot) - T(1)) > Epsilon)
		return __LINE__;

	// Test Inverse (static function)
	FMatrix4x4<T> m1g = FMatrix4x4<T>::ConstructIdentity();
	m1g[0][0] = T(2);
	FMatrix4x4<T> M1Inv = FMatrix4x4<T>::Inverse(m1g);
	if (FMath::Abs(M1Inv[0][0] - T(0.5)) > Epsilon)
		return __LINE__;

	// Test InverseOrthogonal (static function)
	FMatrix4x4<T> m2g = FMatrix4x4<T>::ConstructRotationZ(FMath::DegToRad(T(45)));
	m2g.SetTranslation(FVector3<T>(T(10), T(20), T(30)));
	FMatrix4x4<T> M2Inv = FMatrix4x4<T>::InverseOrthogonal(m2g);
	FMatrix4x4<T> ShouldBeIdentity2 = m2g * M2Inv;

	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			T Expected = (i == j) ? T(1) : T(0);
			if (FMath::Abs(ShouldBeIdentity2[i][j] - Expected) > Epsilon)
				return __LINE__;
		}
	}

	// Test Transpose (static function)
	FMatrix4x4<T> m3g = FMatrix4x4<T>::ConstructIdentity();
	m3g[0][1] = T(2);
	m3g[1][0] = T(3);
	FMatrix4x4<T> M3T = FMatrix4x4<T>::Transpose(m3g);
	if (M3T[0][1] != T(3) || M3T[1][0] != T(2))
		return __LINE__;

	// Test Transpose3x3 (static function)
	FMatrix4x4<T> m4g = FMatrix4x4<T>::ConstructIdentity();
	m4g[0][1] = T(2);
	m4g[1][0] = T(3);
	m4g[3][3] = T(5);
	FMatrix4x4<T> M4T = FMatrix4x4<T>::Transpose3x3(m4g);
	if (M4T[0][1] != T(3) || M4T[1][0] != T(2) || M4T[3][3] != T(5))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FMatrix4x4_float32
// Description:	Run all FMatrix4x4<float32> tests
// ----------------------------------------------------------------
static int FUnitTest_FMatrix4x4_float32()
{
	return TestFMatrix4x4<float32>();
}
F_UNITTEST_REGISTER("FMatrix4x4<float32>", FUnitTest_FMatrix4x4_float32);

// ----------------------------------------------------------------
// Function:	FUnitTest_FMatrix4x4_float64
// Description:	Run all FMatrix4x4<float64> tests
// ----------------------------------------------------------------
static int FUnitTest_FMatrix4x4_float64()
{
	return TestFMatrix4x4<float64>();
}
F_UNITTEST_REGISTER("FMatrix4x4<float64>", FUnitTest_FMatrix4x4_float64);
