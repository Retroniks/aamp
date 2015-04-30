// ----------------------------------------------------------------
// File: mat4.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/base/cpu/v128util.h>
#include "quaternion.h"
#include "mat4.h"

//#define MAT4_USE_V128

const fp64 MAT4_INVERSE_EPSILON = 1e-14;

FMatrix4 FMatrix4::ms_Identity(vec4(1,0,0,0), vec4(0,1,0,0), vec4(0,0,1,0), vec4(0,0,0,1));

// ----------------------------------------------------------------
// Function:	FMatrix4
// Description: N/A
// ----------------------------------------------------------------
FMatrix4::FMatrix4()
{
}

// ----------------------------------------------------------------
// Function:	FMatrix4
// Description: N/A
// ----------------------------------------------------------------
FMatrix4::FMatrix4(const vec3& X, const vec3& Y, const vec3& Z)
{
	ConstructIdentity();
	SetColumnV3(0, X);
	SetColumnV3(1, Y);
	SetColumnV3(2, Z);
}

// ----------------------------------------------------------------
// Function:	FMatrix4
// Description: N/A
// ----------------------------------------------------------------
FMatrix4::FMatrix4(const vec4& X, const vec4& Y, const vec4& Z, const vec4& W)
{
	SetColumnV4(0, X);
	SetColumnV4(1, Y);
	SetColumnV4(2, Z);
	SetColumnV4(3, W);
}

// ----------------------------------------------------------------
// Function:	FMatrix4
// Description: N/A
// ----------------------------------------------------------------
FMatrix4::FMatrix4(const fp32* pMatrix)
{
	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			m_c[y][x] = *pMatrix++;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec3 FMatrix4::operator * (const vec3& v) const
{
	return vec3(v.x*m_c[0][0] + v.y*m_c[1][0] + v.z*m_c[2][0] + m_c[3][0],
	            v.x*m_c[0][1] + v.y*m_c[1][1] + v.z*m_c[2][1] + m_c[3][1],
	            v.x*m_c[0][2] + v.y*m_c[1][2] + v.z*m_c[2][2] + m_c[3][2]);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec4 FMatrix4::operator * (const vec4& v) const
{
#ifdef MAT4_USE_V128
	return v128_MulVT(m_c128[0], m_c128[1], m_c128[2], m_c128[3], v.v);
#else
	return vec4(v.x*m_c[0][0] + v.y*m_c[1][0] + v.z*m_c[2][0] + v.w*m_c[3][0],
	            v.x*m_c[0][1] + v.y*m_c[1][1] + v.z*m_c[2][1] + v.w*m_c[3][1],
	            v.x*m_c[0][2] + v.y*m_c[1][2] + v.z*m_c[2][2] + v.w*m_c[3][2],
	            v.x*m_c[0][3] + v.y*m_c[1][3] + v.z*m_c[2][3] + v.w*m_c[3][3]);
#endif
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec3 operator * (const vec3& v, const FMatrix4& M)
{
	return vec3(v.x*M.m_c[0][0] + v.y*M.m_c[0][1] + v.z*M.m_c[0][2] + M.m_c[0][3],
	            v.x*M.m_c[1][0] + v.y*M.m_c[1][1] + v.z*M.m_c[1][2] + M.m_c[1][3],
	            v.x*M.m_c[2][0] + v.y*M.m_c[2][1] + v.z*M.m_c[2][2] + M.m_c[2][3]);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec4 operator * (const vec4& v, const FMatrix4& M)
{
#ifdef MAT4_USE_V128
	return v128_MulV(M.m_c128[0], M.m_c128[1], M.m_c128[2], M.m_c128[3], v.v);
#else
	return vec4(v.x*M.m_c[0][0] + v.y*M.m_c[0][1] + v.z*M.m_c[0][2] + v.w*M.m_c[0][3],
	            v.x*M.m_c[1][0] + v.y*M.m_c[1][1] + v.z*M.m_c[1][2] + v.w*M.m_c[1][3],
	            v.x*M.m_c[2][0] + v.y*M.m_c[2][1] + v.z*M.m_c[2][2] + v.w*M.m_c[2][3],
	            v.x*M.m_c[3][0] + v.y*M.m_c[3][1] + v.z*M.m_c[3][2] + v.w*M.m_c[3][3]);
#endif
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
FMatrix4 FMatrix4::operator * (const FMatrix4& M) const
{
	FMatrix4 R;

#ifdef MAT4_USE_V128
	v128_MulM(
		M.m_c128[0], M.m_c128[1], M.m_c128[2], M.m_c128[3],
		m_c128[0], m_c128[1], m_c128[2], m_c128[3],
		R.m_c128[0], R.m_c128[1], R.m_c128[2], R.m_c128[3]
	);
#else
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
		{
			R.m_c[i][j] = 0;

			for (int a = 0; a < 4; a++)
				R.m_c[i][j] += m_c[a][j] * M.m_c[i][a];
		}
#endif

	return R;
}

// ----------------------------------------------------------------
// Function:	operator *=
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::operator *= (const FMatrix4& M)
{
	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	VectorMultiply3x3
// Description: N/A
// ----------------------------------------------------------------
vec3 FMatrix4::VectorMultiply3x3(const vec3& v) const
{
	return vec3(v.x*m_c[0][0] + v.y*m_c[1][0] + v.z*m_c[2][0],
	            v.x*m_c[0][1] + v.y*m_c[1][1] + v.z*m_c[2][1],
	            v.x*m_c[0][2] + v.y*m_c[1][2] + v.z*m_c[2][2]);
}

// ----------------------------------------------------------------
// Function:	VectorMultiply3x3Transpose
// Description: N/A
// ----------------------------------------------------------------
vec3 FMatrix4::VectorMultiply3x3Transpose(const vec3& v) const
{
	return vec3(v.x*m_c[0][0] + v.y*m_c[0][1] + v.z*m_c[0][2],
	            v.x*m_c[1][0] + v.y*m_c[1][1] + v.z*m_c[1][2],
	            v.x*m_c[2][0] + v.y*m_c[2][1] + v.z*m_c[2][2]);
}

// ----------------------------------------------------------------
// Function:	ConstructZero
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructZero()
{
	FMemory::Zero(m_c, sizeof(m_c));
}

// ----------------------------------------------------------------
// Function:	ConstructIdentity
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructIdentity()
{
	m_c[0][1] = m_c[0][2] = m_c[0][3] = 0;
	m_c[1][0] = m_c[1][2] = m_c[1][3] = 0;
	m_c[2][0] = m_c[2][1] = m_c[2][3] = 0;
	m_c[3][0] = m_c[3][1] = m_c[3][2] = 0;
	m_c[0][0] = m_c[1][1] = m_c[2][2] = m_c[3][3] = 1;
}

// ----------------------------------------------------------------
// Function:	ConstructScaling
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructScaling(const vec3& Scaling)
{
	ConstructIdentity();

	m_c[0][0] = Scaling.x;
	m_c[1][1] = Scaling.y;
	m_c[2][2] = Scaling.z;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationX
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructRotationX(fp32 Angle)
{
	fp32 Sin;
	fp32 Cos;
	FMath::SinCos(Angle, Sin, Cos);

	ConstructIdentity();

	m_c[1][1] = Cos; m_c[2][1] =-Sin;
	m_c[1][2] = Sin; m_c[2][2] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationY
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructRotationY(fp32 Angle)
{
	fp32 Sin;
	fp32 Cos;
	FMath::SinCos(Angle, Sin, Cos);

	ConstructIdentity();

	m_c[0][0] = Cos; m_c[0][2] =-Sin;
	m_c[2][0] = Sin; m_c[2][2] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationZ
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructRotationZ(fp32 Angle)
{
	fp32 Sin;
	fp32 Cos;
	FMath::SinCos(Angle, Sin, Cos);


	ConstructIdentity();

	m_c[0][0] = Cos; m_c[1][0] =-Sin;
	m_c[0][1] = Sin; m_c[1][1] = Cos;
}

// ----------------------------------------------------------------
// Function:	ConstructRotationXYZ
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructRotationXYZ(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	ConstructRotationX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

// ----------------------------------------------------------------
// Function:	ConstructTranslation
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::ConstructTranslation(const vec3& Translation)
{
	ConstructIdentity();
	SetTranslation(Translation);
}

// ----------------------------------------------------------------
// Function:	Translate
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Translate(const vec3& Translation)
{
	FMatrix4 M;
	M.ConstructTranslation(Translation);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	Scale
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Scale(const vec3& Scaling)
{
	FMatrix4 M;
	M.ConstructScaling(Scaling);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateX
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::RotateX(fp32 Angle)
{
	FMatrix4 M;
	M.ConstructRotationX(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateY
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::RotateY(fp32 Angle)
{
	FMatrix4 M;
	M.ConstructRotationY(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateZ
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::RotateZ(fp32 Angle)
{
	FMatrix4 M;
	M.ConstructRotationZ(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	Rotate
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Rotate(const vec3& Origin, const vec3& Axis, fp32 Angle)
{
	FQuaternion<fp32> Q(Axis, Angle);
	const mat4 R = Q.GetMatrix();
	const vec3 t = GetTranslation();

	SetTranslation(t - Origin);
	*this = R * *this;
	SetTranslation(t);
}

// ----------------------------------------------------------------
// Function:	Inverse
// Description: Code from DOOM 3 SDK
// ----------------------------------------------------------------
bool FMatrix4::Inverse()
{
	fp32 det, invDet;

	// 2x2 sub-determinants required to calculate 4x4 determinant
	fp32 det2_01_01 = m_c[0][0] * m_c[1][1] - m_c[0][1] * m_c[1][0];
	fp32 det2_01_02 = m_c[0][0] * m_c[1][2] - m_c[0][2] * m_c[1][0];
	fp32 det2_01_03 = m_c[0][0] * m_c[1][3] - m_c[0][3] * m_c[1][0];
	fp32 det2_01_12 = m_c[0][1] * m_c[1][2] - m_c[0][2] * m_c[1][1];
	fp32 det2_01_13 = m_c[0][1] * m_c[1][3] - m_c[0][3] * m_c[1][1];
	fp32 det2_01_23 = m_c[0][2] * m_c[1][3] - m_c[0][3] * m_c[1][2];

	// 3x3 sub-determinants required to calculate 4x4 determinant
	fp32 det3_201_012 = m_c[2][0] * det2_01_12 - m_c[2][1] * det2_01_02 + m_c[2][2] * det2_01_01;
	fp32 det3_201_013 = m_c[2][0] * det2_01_13 - m_c[2][1] * det2_01_03 + m_c[2][3] * det2_01_01;
	fp32 det3_201_023 = m_c[2][0] * det2_01_23 - m_c[2][2] * det2_01_03 + m_c[2][3] * det2_01_02;
	fp32 det3_201_123 = m_c[2][1] * det2_01_23 - m_c[2][2] * det2_01_13 + m_c[2][3] * det2_01_12;

	det = ( - det3_201_123 * m_c[3][0] + det3_201_023 * m_c[3][1] - det3_201_013 * m_c[3][2] + det3_201_012 * m_c[3][3] );

	if ( FMath::Abs( det ) < MAT4_INVERSE_EPSILON ) {
		return false;
	}

	invDet = 1.0f / det;

	// remaining 2x2 sub-determinants
	fp32 det2_03_01 = m_c[0][0] * m_c[3][1] - m_c[0][1] * m_c[3][0];
	fp32 det2_03_02 = m_c[0][0] * m_c[3][2] - m_c[0][2] * m_c[3][0];
	fp32 det2_03_03 = m_c[0][0] * m_c[3][3] - m_c[0][3] * m_c[3][0];
	fp32 det2_03_12 = m_c[0][1] * m_c[3][2] - m_c[0][2] * m_c[3][1];
	fp32 det2_03_13 = m_c[0][1] * m_c[3][3] - m_c[0][3] * m_c[3][1];
	fp32 det2_03_23 = m_c[0][2] * m_c[3][3] - m_c[0][3] * m_c[3][2];

	fp32 det2_13_01 = m_c[1][0] * m_c[3][1] - m_c[1][1] * m_c[3][0];
	fp32 det2_13_02 = m_c[1][0] * m_c[3][2] - m_c[1][2] * m_c[3][0];
	fp32 det2_13_03 = m_c[1][0] * m_c[3][3] - m_c[1][3] * m_c[3][0];
	fp32 det2_13_12 = m_c[1][1] * m_c[3][2] - m_c[1][2] * m_c[3][1];
	fp32 det2_13_13 = m_c[1][1] * m_c[3][3] - m_c[1][3] * m_c[3][1];
	fp32 det2_13_23 = m_c[1][2] * m_c[3][3] - m_c[1][3] * m_c[3][2];

	// remaining 3x3 sub-determinants
	fp32 det3_203_012 = m_c[2][0] * det2_03_12 - m_c[2][1] * det2_03_02 + m_c[2][2] * det2_03_01;
	fp32 det3_203_013 = m_c[2][0] * det2_03_13 - m_c[2][1] * det2_03_03 + m_c[2][3] * det2_03_01;
	fp32 det3_203_023 = m_c[2][0] * det2_03_23 - m_c[2][2] * det2_03_03 + m_c[2][3] * det2_03_02;
	fp32 det3_203_123 = m_c[2][1] * det2_03_23 - m_c[2][2] * det2_03_13 + m_c[2][3] * det2_03_12;

	fp32 det3_213_012 = m_c[2][0] * det2_13_12 - m_c[2][1] * det2_13_02 + m_c[2][2] * det2_13_01;
	fp32 det3_213_013 = m_c[2][0] * det2_13_13 - m_c[2][1] * det2_13_03 + m_c[2][3] * det2_13_01;
	fp32 det3_213_023 = m_c[2][0] * det2_13_23 - m_c[2][2] * det2_13_03 + m_c[2][3] * det2_13_02;
	fp32 det3_213_123 = m_c[2][1] * det2_13_23 - m_c[2][2] * det2_13_13 + m_c[2][3] * det2_13_12;

	fp32 det3_301_012 = m_c[3][0] * det2_01_12 - m_c[3][1] * det2_01_02 + m_c[3][2] * det2_01_01;
	fp32 det3_301_013 = m_c[3][0] * det2_01_13 - m_c[3][1] * det2_01_03 + m_c[3][3] * det2_01_01;
	fp32 det3_301_023 = m_c[3][0] * det2_01_23 - m_c[3][2] * det2_01_03 + m_c[3][3] * det2_01_02;
	fp32 det3_301_123 = m_c[3][1] * det2_01_23 - m_c[3][2] * det2_01_13 + m_c[3][3] * det2_01_12;

	m_c[0][0] = - det3_213_123 * invDet;
	m_c[1][0] = + det3_213_023 * invDet;
	m_c[2][0] = - det3_213_013 * invDet;
	m_c[3][0] = + det3_213_012 * invDet;

	m_c[0][1] = + det3_203_123 * invDet;
	m_c[1][1] = - det3_203_023 * invDet;
	m_c[2][1] = + det3_203_013 * invDet;
	m_c[3][1] = - det3_203_012 * invDet;

	m_c[0][2] = + det3_301_123 * invDet;
	m_c[1][2] = - det3_301_023 * invDet;
	m_c[2][2] = + det3_301_013 * invDet;
	m_c[3][2] = - det3_301_012 * invDet;

	m_c[0][3] = - det3_201_123 * invDet;
	m_c[1][3] = + det3_201_023 * invDet;
	m_c[2][3] = - det3_201_013 * invDet;
	m_c[3][3] = + det3_201_012 * invDet;

	return true;
}

// ----------------------------------------------------------------
// Function:	InverseOrthogonal
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::InverseOrthogonal()
{
	vec3 Translation = GetTranslation();
	vec3 NewTranslation(
	    -vec3::Dot(Translation, GetColumnV3(0)),
	    -vec3::Dot(Translation, GetColumnV3(1)),
	    -vec3::Dot(Translation, GetColumnV3(2)));

	Transpose3x3();
	SetTranslation(NewTranslation);
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Transpose()
{
//	mTranspose(Translation, Translation[0], Translation[1], Translation[2], Translation[3]);

	fp32 Tmp;

	for (int i = 0; i < 4; i++)
	{
		for (int j = i+1; j < 4; j++)
		{
			Tmp = m_c[i][j];
			m_c[i][j] = m_c[j][i];
			m_c[j][i] = Tmp;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Transpose3x3
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Transpose3x3()
{
	fp32 Tmp;

	for (int i = 0; i < 3; i++)
	{
		for (int j = i+1; j < 3; j++)
		{
			Tmp = m_c[i][j];
			m_c[i][j] = m_c[j][i];
			m_c[j][i] = Tmp;
		}
	}
}

// ----------------------------------------------------------------
// Function:	GetInverse
// Description: N/A
// ----------------------------------------------------------------
FMatrix4 FMatrix4::GetInverse() const
{
	FMatrix4 M = *this;
	F_VERIFY( M.Inverse() );
	return M;
}

// ----------------------------------------------------------------
// Function:	GetInverseOrthogonal
// Description: N/A
// ----------------------------------------------------------------
FMatrix4 FMatrix4::GetInverseOrthogonal() const
{
	FMatrix4 M = *this;
	M.InverseOrthogonal();
	return M;
}

// ----------------------------------------------------------------
// Function:	GetTranspose
// Description: N/A
// ----------------------------------------------------------------
FMatrix4 FMatrix4::GetTranspose() const
{
	FMatrix4 M;

	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			M.m_c[i][j] = m_c[j][i];
		}
	}

	return M;
}

// ----------------------------------------------------------------
// Function:	GetTranspose3x3
// Description: N/A
// ----------------------------------------------------------------
FMatrix4 FMatrix4::GetTranspose3x3() const
{
	FMatrix4 M = *this;
	M.Transpose3x3();
	return M;
}

// ----------------------------------------------------------------
// Function:	IsOrthonormal
// Description: N/A
// ----------------------------------------------------------------
bool FMatrix4::IsOrthonormal() const
{
	const vec3 x = GetXAxis();
	const vec3 y = GetYAxis();
	const vec3 z = GetZAxis();

	if (!x.IsNormalized() || !y.IsNormalized() || !z.IsNormalized())
		return false;

	if (!x.IsOrthogonal(y))
		return false;
	if (!x.IsOrthogonal(z))
		return false;
	if (!y.IsOrthogonal(z))
		return false;

	return true;
}
