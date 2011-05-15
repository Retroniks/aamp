// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: FMatrix4.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/libc.h>
#include <framework/base/cpu/v128_impl.h>
#include "quaternion.h"
#include "mat4.h"

const fp64 MAT4_INVERSE_EPSILON = 1e-14;

FMatrix4 FMatrix4::ms_Identity(vec4(1,0,0,0), vec4(0,1,0,0), vec4(0,0,1,0), vec4(0,0,0,1));

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMatrix4
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4::FMatrix4()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMatrix4
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4::FMatrix4(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadEuler(AngleX, AngleY, AngleZ);
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMatrix4
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4::FMatrix4(const vec3& X, const vec3& Y, const vec3& Z)
{
	LoadIdentity();
	SetColumn(0, X);
	SetColumn(1, Y);
	SetColumn(2, Z);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMatrix4
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4::FMatrix4(const vec4& X, const vec4& Y, const vec4& Z, const vec4& W)
{
	SetColumn(0, X);
	SetColumn(1, Y);
	SetColumn(2, Z);
	SetColumn(3, W);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FMatrix4
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4::FMatrix4(const fp32* pMatrix)
{
	int i = 0;

	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			s[y][x] = pMatrix[i++];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator *
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 FMatrix4::operator * (const vec3& v) const
{
	return vec3(v.x*s[0][0] + v.y*s[1][0] + v.z*s[2][0] + s[3][0],
	            v.x*s[0][1] + v.y*s[1][1] + v.z*s[2][1] + s[3][1],
	            v.x*s[0][2] + v.y*s[1][2] + v.z*s[2][2] + s[3][2]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator *
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec4 FMatrix4::operator * (const vec4& v) const
{
	return vec4(v.x*s[0][0] + v.y*s[1][0] + v.z*s[2][0] + v.w*s[3][0],
	            v.x*s[0][1] + v.y*s[1][1] + v.z*s[2][1] + v.w*s[3][1],
	            v.x*s[0][2] + v.y*s[1][2] + v.z*s[2][2] + v.w*s[3][2],
	            v.x*s[0][3] + v.y*s[1][3] + v.z*s[2][3] + v.w*s[3][3]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator *
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 operator * (const vec3& v, const FMatrix4& m)
{
	return vec3(v.x*m.s[0][0] + v.y*m.s[0][1] + v.z*m.s[0][2] + m.s[0][3],
	            v.x*m.s[1][0] + v.y*m.s[1][1] + v.z*m.s[1][2] + m.s[1][3],
	            v.x*m.s[2][0] + v.y*m.s[2][1] + v.z*m.s[2][2] + m.s[2][3]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator *
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec4 operator * (const vec4& v, const FMatrix4& m)
{
	return vec4(v.x*m.s[0][0] + v.y*m.s[0][1] + v.z*m.s[0][2] + v.w*m.s[0][3],
	            v.x*m.s[1][0] + v.y*m.s[1][1] + v.z*m.s[1][2] + v.w*m.s[1][3],
	            v.x*m.s[2][0] + v.y*m.s[2][1] + v.z*m.s[2][2] + v.w*m.s[2][3],
	            v.x*m.s[3][0] + v.y*m.s[3][1] + v.z*m.s[3][2] + v.w*m.s[3][3]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator *
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4 FMatrix4::operator * (const FMatrix4& m) const
{
	FMatrix4 Result;

	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
		{
			Result.s[i][j] = 0;

			for (int a = 0; a < 4; a++)
				Result.s[i][j] += s[a][j] * m.s[i][a];
		}

	return Result;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	operator *=
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::operator *= (const FMatrix4& m)
{
	*this = *this * m;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Multiply3x3
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 FMatrix4::Multiply3x3(const vec3& v) const
{
	return vec3(v.x*s[0][0] + v.y*s[1][0] + v.z*s[2][0],
	            v.x*s[0][1] + v.y*s[1][1] + v.z*s[2][1],
	            v.x*s[0][2] + v.y*s[1][2] + v.z*s[2][2]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Multiply3x3Transpose
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec3 FMatrix4::Multiply3x3Transpose(const vec3& v) const
{
	return vec3(v.x*s[0][0] + v.y*s[0][1] + v.z*s[0][2],
	            v.x*s[1][0] + v.y*s[1][1] + v.z*s[1][2],
	            v.x*s[2][0] + v.y*s[2][1] + v.z*s[2][2]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadZero
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadZero()
{
	FMemZero(s, sizeof(s));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadIdentity
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadIdentity()
{
	s[0][1] = s[0][2] = s[0][3] = 0;
	s[1][0] = s[1][2] = s[1][3] = 0;
	s[2][0] = s[2][1] = s[2][3] = 0;
	s[3][0] = s[3][1] = s[3][2] = 0;
	s[0][0] = s[1][1] = s[2][2] = s[3][3] = 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadEuler
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadRotateX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadTranslate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadTranslation(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();
	SetTranslation(vec3(x, y, z));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadTranslate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadTranslation(const vec3& v)
{
	LoadIdentity();
	SetTranslation(v);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadScale
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadScale(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();

	s[0][0] = x;
	s[1][1] = y;
	s[2][2] = z;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadRotateX
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadRotateX(fp32 Angle)
{
	fp32 sina = (fp32)FSin(Angle);
	fp32 cosa = (fp32)FCos(Angle);

	LoadIdentity();

	s[1][1] = cosa; s[2][1] =-sina;
	s[1][2] = sina; s[2][2] = cosa;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadRotateY
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadRotateY(fp32 Angle)
{
	fp32 sina = (fp32)FSin(Angle);
	fp32 cosa = (fp32)FCos(Angle);

	LoadIdentity();

	s[0][0] = cosa; s[0][2] =-sina;
	s[2][0] = sina; s[2][2] = cosa;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadRotateZ
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadRotateZ(fp32 Angle)
{
	fp32 sina = (fp32)FSin(Angle);
	fp32 cosa = (fp32)FCos(Angle);

	LoadIdentity();

	s[0][0] = cosa; s[1][0] =-sina;
	s[0][1] = sina; s[1][1] = cosa;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Translate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::Translate(fp32 x, fp32 y, fp32 z)
{
	FMatrix4 m;
	m.LoadTranslation(x, y, z);

	*this = *this * m;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Translate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::Translate(const vec3& v)
{
	FMatrix4 m;
	m.LoadTranslation(v);

	*this = *this * m;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Scale
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::Scale(fp32 x, fp32 y, fp32 z)
{
	FMatrix4 m;
	m.LoadScale(x ,y, z);

	*this = *this * m;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RotateX
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::RotateX(fp32 Angle)
{
	FMatrix4 m;
	m.LoadRotateX(Angle);

	*this = *this * m;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RotateY
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::RotateY(fp32 Angle)
{
	FMatrix4 m;
	m.LoadRotateY(Angle);

	*this = *this * m;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RotateZ
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::RotateZ(fp32 Angle)
{
	FMatrix4 m;
	m.LoadRotateZ(Angle);

	*this = *this * m;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Rotate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::Rotate(const vec3& Origin, const vec3& Axis, fp32 Angle)
{
	quat Q(Axis, Angle);

	FMatrix4 R = Q.GetMatrix();
	vec3 t = GetTranslation();

	SetTranslation(t - Origin);
	*this = R * *this;
	SetTranslation(t);
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InverseSelf
// Description: Code from DOOM 3 SDK
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FMatrix4::InverseSelf()
{
	fp32 det, invDet;

	// 2x2 sub-determinants required to calculate 4x4 determinant
	fp32 det2_01_01 = s[0][0] * s[1][1] - s[0][1] * s[1][0];
	fp32 det2_01_02 = s[0][0] * s[1][2] - s[0][2] * s[1][0];
	fp32 det2_01_03 = s[0][0] * s[1][3] - s[0][3] * s[1][0];
	fp32 det2_01_12 = s[0][1] * s[1][2] - s[0][2] * s[1][1];
	fp32 det2_01_13 = s[0][1] * s[1][3] - s[0][3] * s[1][1];
	fp32 det2_01_23 = s[0][2] * s[1][3] - s[0][3] * s[1][2];

	// 3x3 sub-determinants required to calculate 4x4 determinant
	fp32 det3_201_012 = s[2][0] * det2_01_12 - s[2][1] * det2_01_02 + s[2][2] * det2_01_01;
	fp32 det3_201_013 = s[2][0] * det2_01_13 - s[2][1] * det2_01_03 + s[2][3] * det2_01_01;
	fp32 det3_201_023 = s[2][0] * det2_01_23 - s[2][2] * det2_01_03 + s[2][3] * det2_01_02;
	fp32 det3_201_123 = s[2][1] * det2_01_23 - s[2][2] * det2_01_13 + s[2][3] * det2_01_12;

	det = ( - det3_201_123 * s[3][0] + det3_201_023 * s[3][1] - det3_201_013 * s[3][2] + det3_201_012 * s[3][3] );

	if ( FAbs( det ) < MAT4_INVERSE_EPSILON ) {
		return false;
	}

	invDet = 1.0f / det;

	// remaining 2x2 sub-determinants
	fp32 det2_03_01 = s[0][0] * s[3][1] - s[0][1] * s[3][0];
	fp32 det2_03_02 = s[0][0] * s[3][2] - s[0][2] * s[3][0];
	fp32 det2_03_03 = s[0][0] * s[3][3] - s[0][3] * s[3][0];
	fp32 det2_03_12 = s[0][1] * s[3][2] - s[0][2] * s[3][1];
	fp32 det2_03_13 = s[0][1] * s[3][3] - s[0][3] * s[3][1];
	fp32 det2_03_23 = s[0][2] * s[3][3] - s[0][3] * s[3][2];

	fp32 det2_13_01 = s[1][0] * s[3][1] - s[1][1] * s[3][0];
	fp32 det2_13_02 = s[1][0] * s[3][2] - s[1][2] * s[3][0];
	fp32 det2_13_03 = s[1][0] * s[3][3] - s[1][3] * s[3][0];
	fp32 det2_13_12 = s[1][1] * s[3][2] - s[1][2] * s[3][1];
	fp32 det2_13_13 = s[1][1] * s[3][3] - s[1][3] * s[3][1];
	fp32 det2_13_23 = s[1][2] * s[3][3] - s[1][3] * s[3][2];

	// remaining 3x3 sub-determinants
	fp32 det3_203_012 = s[2][0] * det2_03_12 - s[2][1] * det2_03_02 + s[2][2] * det2_03_01;
	fp32 det3_203_013 = s[2][0] * det2_03_13 - s[2][1] * det2_03_03 + s[2][3] * det2_03_01;
	fp32 det3_203_023 = s[2][0] * det2_03_23 - s[2][2] * det2_03_03 + s[2][3] * det2_03_02;
	fp32 det3_203_123 = s[2][1] * det2_03_23 - s[2][2] * det2_03_13 + s[2][3] * det2_03_12;

	fp32 det3_213_012 = s[2][0] * det2_13_12 - s[2][1] * det2_13_02 + s[2][2] * det2_13_01;
	fp32 det3_213_013 = s[2][0] * det2_13_13 - s[2][1] * det2_13_03 + s[2][3] * det2_13_01;
	fp32 det3_213_023 = s[2][0] * det2_13_23 - s[2][2] * det2_13_03 + s[2][3] * det2_13_02;
	fp32 det3_213_123 = s[2][1] * det2_13_23 - s[2][2] * det2_13_13 + s[2][3] * det2_13_12;

	fp32 det3_301_012 = s[3][0] * det2_01_12 - s[3][1] * det2_01_02 + s[3][2] * det2_01_01;
	fp32 det3_301_013 = s[3][0] * det2_01_13 - s[3][1] * det2_01_03 + s[3][3] * det2_01_01;
	fp32 det3_301_023 = s[3][0] * det2_01_23 - s[3][2] * det2_01_03 + s[3][3] * det2_01_02;
	fp32 det3_301_123 = s[3][1] * det2_01_23 - s[3][2] * det2_01_13 + s[3][3] * det2_01_12;

	s[0][0] = - det3_213_123 * invDet;
	s[1][0] = + det3_213_023 * invDet;
	s[2][0] = - det3_213_013 * invDet;
	s[3][0] = + det3_213_012 * invDet;

	s[0][1] = + det3_203_123 * invDet;
	s[1][1] = - det3_203_023 * invDet;
	s[2][1] = + det3_203_013 * invDet;
	s[3][1] = - det3_203_012 * invDet;

	s[0][2] = + det3_301_123 * invDet;
	s[1][2] = - det3_301_023 * invDet;
	s[2][2] = + det3_301_013 * invDet;
	s[3][2] = - det3_301_012 * invDet;

	s[0][3] = - det3_201_123 * invDet;
	s[1][3] = + det3_201_023 * invDet;
	s[2][3] = - det3_201_013 * invDet;
	s[3][3] = + det3_201_012 * invDet;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InverseOrthogonalSelf
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::InverseOrthogonalSelf()
{
	vec3 Translation = GetTranslation();
	vec3 NewTranslation(
	    -Dot(Translation, GetColumn(0)),
	    -Dot(Translation, GetColumn(1)),
	    -Dot(Translation, GetColumn(2)));

	Transpose3x3Self();
	SetTranslation(NewTranslation);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TransposeSelf
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::TransposeSelf()
{
//	mTranspose(v, v[0], v[1], v[2], v[3]);

	fp32 Tmp;

	for (int i = 0; i < 4; i++)
	{
		for (int j = i+1; j < 4; j++)
		{
			Tmp = s[i][j];
			s[i][j] = s[j][i];
			s[j][i] = Tmp;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Transpose3x3Self
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::Transpose3x3Self()
{
	fp32 Tmp;

	for (int i = 0; i < 3; i++)
	{
		for (int j = i+1; j < 3; j++)
		{
			Tmp = s[i][j];
			s[i][j] = s[j][i];
			s[j][i] = Tmp;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Inverse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4 FMatrix4::Inverse() const
{
	FMatrix4 M = *this;

	bool bInverted = M.InverseSelf();
	F_ASSERT2(bInverted, "Matrix not invertible")

	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InverseOrthogonal
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4 FMatrix4::InverseOrthogonal() const
{
	FMatrix4 M = *this;
	M.InverseOrthogonalSelf();
	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Transpose
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4 FMatrix4::Transpose() const
{
	FMatrix4 M;

	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			M.s[i][j] = s[j][i];
		}
	}

	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Transpose3x3
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FMatrix4 FMatrix4::Transpose3x3() const
{
	FMatrix4 M = *this;
	M.Transpose3x3Self();
	return M;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLookAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadLookAt(const vec3& View, const vec3& Up)
{
	vec3 z = View;
	vec3 x = Cross(z, Up); x.Normalize();
	vec3 y = Cross(x, z);

	LoadIdentity();
	SetRow(0, x);
	SetRow(1, y);
	SetRow(2, -z);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadLookAt
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadLookAt(const vec3& Position, const vec3& View, const vec3& Up)
{
	LoadLookAt(View, Up);
	Translate(-Position);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadOrthoProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadOrthoProjection(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax)
{
	FMemZero(s, sizeof(s));

	fp32 invxdelta = 1.0f / (xmax - xmin);
	fp32 invydelta = 1.0f / (ymax - ymin);
	fp32 invzdelta = 1.0f / (zmax - zmin);

	s[0][0] = 2*invxdelta;
	s[1][1] = 2*invydelta;
	s[2][2] = -2*invzdelta;
	s[3][3] = 1.0f;
	s[3][0] = -(xmax + xmin) * invxdelta;
	s[3][1] = -(ymax + ymin) * invydelta;
	s[3][2] = -(zmax + zmin) * invzdelta;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadPerspectiveProjection
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FMatrix4::LoadPerspectiveProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far)
{
	FMemZero(s, sizeof(s));

	fp32 f = 1.0f / FTan(Fov * 0.5f);
	fp32 d = 1.0f / (Near - Far);

	s[0][0] = f / Aspect;
	s[1][1] = f;
	s[2][2] = (Far + Near) * d;
	s[3][2] = (2.0f * Far * Near) * d;
	s[2][3] = -1;
}
