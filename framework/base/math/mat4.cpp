// ----------------------------------------------------------------
// File: mat4.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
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
FMatrix4::FMatrix4(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadEulerAngles(AngleX, AngleY, AngleZ);
}


// ----------------------------------------------------------------
// Function:	FMatrix4
// Description: N/A
// ----------------------------------------------------------------
FMatrix4::FMatrix4(const vec3& X, const vec3& Y, const vec3& Z)
{
	LoadIdentity();
	SetColumn(0, X);
	SetColumn(1, Y);
	SetColumn(2, Z);
}

// ----------------------------------------------------------------
// Function:	FMatrix4
// Description: N/A
// ----------------------------------------------------------------
FMatrix4::FMatrix4(const vec4& X, const vec4& Y, const vec4& Z, const vec4& W)
{
	SetColumn(0, X);
	SetColumn(1, Y);
	SetColumn(2, Z);
	SetColumn(3, W);
}

// ----------------------------------------------------------------
// Function:	FMatrix4
// Description: N/A
// ----------------------------------------------------------------
FMatrix4::FMatrix4(const fp32* pMatrix)
{
	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			m_s[y][x] = *pMatrix++;
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec3 FMatrix4::operator * (const vec3& v) const
{
	return vec3(v.x*m_s[0][0] + v.y*m_s[1][0] + v.z*m_s[2][0] + m_s[3][0],
	            v.x*m_s[0][1] + v.y*m_s[1][1] + v.z*m_s[2][1] + m_s[3][1],
	            v.x*m_s[0][2] + v.y*m_s[1][2] + v.z*m_s[2][2] + m_s[3][2]);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec4 FMatrix4::operator * (const vec4& v) const
{
#ifdef MAT4_USE_V128
	return v128_MulVT(m_v[0], m_v[1], m_v[2], m_v[3], v.v);
#else
	return vec4(v.x*m_s[0][0] + v.y*m_s[1][0] + v.z*m_s[2][0] + v.w*m_s[3][0],
	            v.x*m_s[0][1] + v.y*m_s[1][1] + v.z*m_s[2][1] + v.w*m_s[3][1],
	            v.x*m_s[0][2] + v.y*m_s[1][2] + v.z*m_s[2][2] + v.w*m_s[3][2],
	            v.x*m_s[0][3] + v.y*m_s[1][3] + v.z*m_s[2][3] + v.w*m_s[3][3]);
#endif
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec3 operator * (const vec3& v, const FMatrix4& M)
{
	return vec3(v.x*M.m_s[0][0] + v.y*M.m_s[0][1] + v.z*M.m_s[0][2] + M.m_s[0][3],
	            v.x*M.m_s[1][0] + v.y*M.m_s[1][1] + v.z*M.m_s[1][2] + M.m_s[1][3],
	            v.x*M.m_s[2][0] + v.y*M.m_s[2][1] + v.z*M.m_s[2][2] + M.m_s[2][3]);
}

// ----------------------------------------------------------------
// Function:	operator *
// Description: N/A
// ----------------------------------------------------------------
vec4 operator * (const vec4& v, const FMatrix4& M)
{
#ifdef MAT4_USE_V128
	return v128_MulV(M.m_v[0], M.m_v[1], M.m_v[2], M.m_v[3], v.v);
#else
	return vec4(v.x*M.m_s[0][0] + v.y*M.m_s[0][1] + v.z*M.m_s[0][2] + v.w*M.m_s[0][3],
	            v.x*M.m_s[1][0] + v.y*M.m_s[1][1] + v.z*M.m_s[1][2] + v.w*M.m_s[1][3],
	            v.x*M.m_s[2][0] + v.y*M.m_s[2][1] + v.z*M.m_s[2][2] + v.w*M.m_s[2][3],
	            v.x*M.m_s[3][0] + v.y*M.m_s[3][1] + v.z*M.m_s[3][2] + v.w*M.m_s[3][3]);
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
		M.m_v[0], M.m_v[1], M.m_v[2], M.m_v[3],
		m_v[0], m_v[1], m_v[2], m_v[3],
		R.m_v[0], R.m_v[1], R.m_v[2], R.m_v[3]
	);
#else
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
		{
			R.m_s[i][j] = 0;

			for (int a = 0; a < 4; a++)
				R.m_s[i][j] += m_s[a][j] * M.m_s[i][a];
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
// Function:	Multiply3x3
// Description: N/A
// ----------------------------------------------------------------
vec3 FMatrix4::Multiply3x3(const vec3& v) const
{
	return vec3(v.x*m_s[0][0] + v.y*m_s[1][0] + v.z*m_s[2][0],
	            v.x*m_s[0][1] + v.y*m_s[1][1] + v.z*m_s[2][1],
	            v.x*m_s[0][2] + v.y*m_s[1][2] + v.z*m_s[2][2]);
}

// ----------------------------------------------------------------
// Function:	Multiply3x3Transpose
// Description: N/A
// ----------------------------------------------------------------
vec3 FMatrix4::Multiply3x3Transpose(const vec3& v) const
{
	return vec3(v.x*m_s[0][0] + v.y*m_s[0][1] + v.z*m_s[0][2],
	            v.x*m_s[1][0] + v.y*m_s[1][1] + v.z*m_s[1][2],
	            v.x*m_s[2][0] + v.y*m_s[2][1] + v.z*m_s[2][2]);
}

// ----------------------------------------------------------------
// Function:	LoadZero
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadZero()
{
	FMemZero(m_s, sizeof(m_s));
}

// ----------------------------------------------------------------
// Function:	LoadIdentity
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadIdentity()
{
	m_s[0][1] = m_s[0][2] = m_s[0][3] = 0;
	m_s[1][0] = m_s[1][2] = m_s[1][3] = 0;
	m_s[2][0] = m_s[2][1] = m_s[2][3] = 0;
	m_s[3][0] = m_s[3][1] = m_s[3][2] = 0;
	m_s[0][0] = m_s[1][1] = m_s[2][2] = m_s[3][3] = 1;
}

// ----------------------------------------------------------------
// Function:	LoadEulerAngles
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadEulerAngles(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadRotateX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

// ----------------------------------------------------------------
// Function:	LoadTranslate
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadTranslation(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();
	SetTranslation(vec3(x, y, z));
}

// ----------------------------------------------------------------
// Function:	LoadTranslate
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadTranslation(const vec3& v)
{
	LoadIdentity();
	SetTranslation(v);
}

// ----------------------------------------------------------------
// Function:	LoadScale
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadScale(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();

	m_s[0][0] = x;
	m_s[1][1] = y;
	m_s[2][2] = z;
}

// ----------------------------------------------------------------
// Function:	LoadRotateX
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadRotateX(fp32 Angle)
{
	fp32 sina = (fp32)FMath::Sin(Angle);
	fp32 cosa = (fp32)FMath::Cos(Angle);

	LoadIdentity();

	m_s[1][1] = cosa; m_s[2][1] =-sina;
	m_s[1][2] = sina; m_s[2][2] = cosa;
}

// ----------------------------------------------------------------
// Function:	LoadRotateY
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadRotateY(fp32 Angle)
{
	fp32 sina = (fp32)FMath::Sin(Angle);
	fp32 cosa = (fp32)FMath::Cos(Angle);

	LoadIdentity();

	m_s[0][0] = cosa; m_s[0][2] =-sina;
	m_s[2][0] = sina; m_s[2][2] = cosa;
}

// ----------------------------------------------------------------
// Function:	LoadRotateZ
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::LoadRotateZ(fp32 Angle)
{
	fp32 sina = (fp32)FMath::Sin(Angle);
	fp32 cosa = (fp32)FMath::Cos(Angle);

	LoadIdentity();

	m_s[0][0] = cosa; m_s[1][0] =-sina;
	m_s[0][1] = sina; m_s[1][1] = cosa;
}

// ----------------------------------------------------------------
// Function:	Translate
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Translate(fp32 x, fp32 y, fp32 z)
{
	FMatrix4 M;
	M.LoadTranslation(x, y, z);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	Translate
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Translate(const vec3& v)
{
	FMatrix4 M;
	M.LoadTranslation(v);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	Scale
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Scale(fp32 x, fp32 y, fp32 z)
{
	FMatrix4 M;
	M.LoadScale(x ,y, z);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateX
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::RotateX(fp32 Angle)
{
	FMatrix4 M;
	M.LoadRotateX(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateY
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::RotateY(fp32 Angle)
{
	FMatrix4 M;
	M.LoadRotateY(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	RotateZ
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::RotateZ(fp32 Angle)
{
	FMatrix4 M;
	M.LoadRotateZ(Angle);

	*this = *this * M;
}

// ----------------------------------------------------------------
// Function:	Rotate
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Rotate(const vec3& Origin, const vec3& Axis, fp32 Angle)
{
	quat Q(Axis, Angle);

	FMatrix4 R = Q.GetMatrix();
	vec3 t = GetTranslation();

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
	fp32 det2_01_01 = m_s[0][0] * m_s[1][1] - m_s[0][1] * m_s[1][0];
	fp32 det2_01_02 = m_s[0][0] * m_s[1][2] - m_s[0][2] * m_s[1][0];
	fp32 det2_01_03 = m_s[0][0] * m_s[1][3] - m_s[0][3] * m_s[1][0];
	fp32 det2_01_12 = m_s[0][1] * m_s[1][2] - m_s[0][2] * m_s[1][1];
	fp32 det2_01_13 = m_s[0][1] * m_s[1][3] - m_s[0][3] * m_s[1][1];
	fp32 det2_01_23 = m_s[0][2] * m_s[1][3] - m_s[0][3] * m_s[1][2];

	// 3x3 sub-determinants required to calculate 4x4 determinant
	fp32 det3_201_012 = m_s[2][0] * det2_01_12 - m_s[2][1] * det2_01_02 + m_s[2][2] * det2_01_01;
	fp32 det3_201_013 = m_s[2][0] * det2_01_13 - m_s[2][1] * det2_01_03 + m_s[2][3] * det2_01_01;
	fp32 det3_201_023 = m_s[2][0] * det2_01_23 - m_s[2][2] * det2_01_03 + m_s[2][3] * det2_01_02;
	fp32 det3_201_123 = m_s[2][1] * det2_01_23 - m_s[2][2] * det2_01_13 + m_s[2][3] * det2_01_12;

	det = ( - det3_201_123 * m_s[3][0] + det3_201_023 * m_s[3][1] - det3_201_013 * m_s[3][2] + det3_201_012 * m_s[3][3] );

	if ( FMath::Abs( det ) < MAT4_INVERSE_EPSILON ) {
		return false;
	}

	invDet = 1.0f / det;

	// remaining 2x2 sub-determinants
	fp32 det2_03_01 = m_s[0][0] * m_s[3][1] - m_s[0][1] * m_s[3][0];
	fp32 det2_03_02 = m_s[0][0] * m_s[3][2] - m_s[0][2] * m_s[3][0];
	fp32 det2_03_03 = m_s[0][0] * m_s[3][3] - m_s[0][3] * m_s[3][0];
	fp32 det2_03_12 = m_s[0][1] * m_s[3][2] - m_s[0][2] * m_s[3][1];
	fp32 det2_03_13 = m_s[0][1] * m_s[3][3] - m_s[0][3] * m_s[3][1];
	fp32 det2_03_23 = m_s[0][2] * m_s[3][3] - m_s[0][3] * m_s[3][2];

	fp32 det2_13_01 = m_s[1][0] * m_s[3][1] - m_s[1][1] * m_s[3][0];
	fp32 det2_13_02 = m_s[1][0] * m_s[3][2] - m_s[1][2] * m_s[3][0];
	fp32 det2_13_03 = m_s[1][0] * m_s[3][3] - m_s[1][3] * m_s[3][0];
	fp32 det2_13_12 = m_s[1][1] * m_s[3][2] - m_s[1][2] * m_s[3][1];
	fp32 det2_13_13 = m_s[1][1] * m_s[3][3] - m_s[1][3] * m_s[3][1];
	fp32 det2_13_23 = m_s[1][2] * m_s[3][3] - m_s[1][3] * m_s[3][2];

	// remaining 3x3 sub-determinants
	fp32 det3_203_012 = m_s[2][0] * det2_03_12 - m_s[2][1] * det2_03_02 + m_s[2][2] * det2_03_01;
	fp32 det3_203_013 = m_s[2][0] * det2_03_13 - m_s[2][1] * det2_03_03 + m_s[2][3] * det2_03_01;
	fp32 det3_203_023 = m_s[2][0] * det2_03_23 - m_s[2][2] * det2_03_03 + m_s[2][3] * det2_03_02;
	fp32 det3_203_123 = m_s[2][1] * det2_03_23 - m_s[2][2] * det2_03_13 + m_s[2][3] * det2_03_12;

	fp32 det3_213_012 = m_s[2][0] * det2_13_12 - m_s[2][1] * det2_13_02 + m_s[2][2] * det2_13_01;
	fp32 det3_213_013 = m_s[2][0] * det2_13_13 - m_s[2][1] * det2_13_03 + m_s[2][3] * det2_13_01;
	fp32 det3_213_023 = m_s[2][0] * det2_13_23 - m_s[2][2] * det2_13_03 + m_s[2][3] * det2_13_02;
	fp32 det3_213_123 = m_s[2][1] * det2_13_23 - m_s[2][2] * det2_13_13 + m_s[2][3] * det2_13_12;

	fp32 det3_301_012 = m_s[3][0] * det2_01_12 - m_s[3][1] * det2_01_02 + m_s[3][2] * det2_01_01;
	fp32 det3_301_013 = m_s[3][0] * det2_01_13 - m_s[3][1] * det2_01_03 + m_s[3][3] * det2_01_01;
	fp32 det3_301_023 = m_s[3][0] * det2_01_23 - m_s[3][2] * det2_01_03 + m_s[3][3] * det2_01_02;
	fp32 det3_301_123 = m_s[3][1] * det2_01_23 - m_s[3][2] * det2_01_13 + m_s[3][3] * det2_01_12;

	m_s[0][0] = - det3_213_123 * invDet;
	m_s[1][0] = + det3_213_023 * invDet;
	m_s[2][0] = - det3_213_013 * invDet;
	m_s[3][0] = + det3_213_012 * invDet;

	m_s[0][1] = + det3_203_123 * invDet;
	m_s[1][1] = - det3_203_023 * invDet;
	m_s[2][1] = + det3_203_013 * invDet;
	m_s[3][1] = - det3_203_012 * invDet;

	m_s[0][2] = + det3_301_123 * invDet;
	m_s[1][2] = - det3_301_023 * invDet;
	m_s[2][2] = + det3_301_013 * invDet;
	m_s[3][2] = - det3_301_012 * invDet;

	m_s[0][3] = - det3_201_123 * invDet;
	m_s[1][3] = + det3_201_023 * invDet;
	m_s[2][3] = - det3_201_013 * invDet;
	m_s[3][3] = + det3_201_012 * invDet;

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
	    -Dot(Translation, GetColumn(0)),
	    -Dot(Translation, GetColumn(1)),
	    -Dot(Translation, GetColumn(2)));

	Transpose3x3();
	SetTranslation(NewTranslation);
}

// ----------------------------------------------------------------
// Function:	Transpose
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::Transpose()
{
//	mTranspose(v, v[0], v[1], v[2], v[3]);

	fp32 Tmp;

	for (int i = 0; i < 4; i++)
	{
		for (int j = i+1; j < 4; j++)
		{
			Tmp = m_s[i][j];
			m_s[i][j] = m_s[j][i];
			m_s[j][i] = Tmp;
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
			Tmp = m_s[i][j];
			m_s[i][j] = m_s[j][i];
			m_s[j][i] = Tmp;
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

	bool bInverted = M.Inverse();
	F_ASSERT2(bInverted, "Matrix not invertible")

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
			M.m_s[i][j] = m_s[j][i];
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
// Function:	GetEulerAngles
// Description: N/A
// ----------------------------------------------------------------
void FMatrix4::GetEulerAngles(fp32& rAngleX, fp32& rAngleY, fp32& rAngleZ) const
{
	rAngleX = FMath::ArcTan2(m_s[2][1], m_s[2][2]);
	rAngleY = FMath::ArcTan2(-m_s[2][0], FMath::Sqrt(m_s[2][1]*m_s[2][1] + m_s[2][2]*m_s[2][2]));
	rAngleZ = FMath::ArcTan2(m_s[1][0], m_s[0][0]);
}
