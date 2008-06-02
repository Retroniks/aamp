// ----------------------------------------------------------------
// File: mat4.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/libc.h>
#include "mat4.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		mat4
// Description: None
// ----------------------------------------------------------------
mat4::mat4()
{
}

// ----------------------------------------------------------------
// Name:		mat4
// Description: None
// ----------------------------------------------------------------
mat4::mat4(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadEulerRotation(AngleX, AngleY, AngleZ);
}


// ----------------------------------------------------------------
// Name:		mat4
// Description: None
// ----------------------------------------------------------------
mat4::mat4(const vec3 &X, const vec3 &Y, const vec3 &Z)
{
	SetXAxis(X);
	SetYAxis(Y);
	SetZAxis(Z);
}

// ----------------------------------------------------------------
// Name:		mat4
// Description: None
// ----------------------------------------------------------------
mat4::mat4(const fp32 *pMatrix)
{
	int i = 0;

	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			k[y][x] = pMatrix[i++];
}

// ----------------------------------------------------------------
// Name:		operator *
// Description: None
// ----------------------------------------------------------------
vec3 mat4::operator * (const vec3 &v) const
{
	return vec3(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0] + k[3][0],
				v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1] + k[3][1],
				v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2] + k[3][2]);
}

// ----------------------------------------------------------------
// Name:		operator *
// Description: None
// ----------------------------------------------------------------
vec4 mat4::operator * (const vec4 &v) const
{
	return vec4(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0] + v.w*k[3][0],
				v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1] + v.w*k[3][1],
				v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2] + v.w*k[3][2],
				v.x*k[0][3] + v.y*k[1][3] + v.z*k[2][3] + v.w*k[3][3]);
}

// ----------------------------------------------------------------
// Name:		operator *
// Description: None
// ----------------------------------------------------------------
vec3 operator * (const vec3 &v, const mat4 &m)
{
	return vec3(v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + m.k[0][3],
				v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + m.k[1][3],
				v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + m.k[2][3]);
}

// ----------------------------------------------------------------
// Name:		operator *
// Description: None
// ----------------------------------------------------------------
vec4 operator * (const vec4 &v, const mat4 &m)
{
	return vec4(v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + v.w*m.k[0][3],
				v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + v.w*m.k[1][3],
				v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + v.w*m.k[2][3],
				v.x*m.k[3][0] + v.y*m.k[3][1] + v.z*m.k[3][2] + v.w*m.k[3][3]);
}

// ----------------------------------------------------------------
// Name:		operator *
// Description: None
// ----------------------------------------------------------------
mat4 mat4::operator * (const mat4 &m) const
{
	mat4 Result;

	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
		{
			Result.k[i][j] = 0;

			for (int a = 0; a < 4; a++)
				Result.k[i][j] += k[a][j] * m.k[i][a];
		}

	return Result;
}

// ----------------------------------------------------------------
// Name:		operator *=
// Description: None
// ----------------------------------------------------------------
void mat4::operator *= (const mat4 &m)
{
	*this = *this * m;
}

// ----------------------------------------------------------------
// Name:		operator []
// Description: None
// ----------------------------------------------------------------
fp32* mat4::operator [] (int i)
{
	return k[i];
}

// ----------------------------------------------------------------
// Name:		operator []
// Description: None
// ----------------------------------------------------------------
const fp32* mat4::operator [] (int i) const
{
	return k[i];
}

// ----------------------------------------------------------------
// Name:		Multiply3x3
// Description: None
// ----------------------------------------------------------------
vec3 mat4::Multiply3x3(const vec3 &v) const
{
	return vec3(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0],
				v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1],
				v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2]);

}

// ----------------------------------------------------------------
// Name:		Multiply3x3Transpose
// Description: None
// ----------------------------------------------------------------
vec3 mat4::Multiply3x3Transpose(const vec3 &v) const
{
	return vec3(v.x*k[0][0] + v.y*k[0][1] + v.z*k[0][2],
				v.x*k[1][0] + v.y*k[1][1] + v.z*k[1][2],
				v.x*k[2][0] + v.y*k[2][1] + v.z*k[2][2]);
}

// ----------------------------------------------------------------
// Name:		LoadZero
// Description: None
// ----------------------------------------------------------------
const mat4& mat4::LoadZero()
{
	MemFill(k, 0, sizeof(k));
	return *this;
}

// ----------------------------------------------------------------
// Name:		LoadIdentity
// Description: None
// ----------------------------------------------------------------
const mat4& mat4::LoadIdentity()
{
	k[0][1] = k[0][2] = k[0][3] = 0;
	k[1][0] = k[1][2] = k[1][3] = 0;
	k[2][0] = k[2][1] = k[2][3] = 0;
	k[3][0] = k[3][1] = k[3][2] = 0;
	k[0][0] = k[1][1] = k[2][2] = k[3][3] = 1;

	return *this;
}

// ----------------------------------------------------------------
// Name:		LoadEulerRotation
// Description: None
// ----------------------------------------------------------------
void mat4::LoadEulerRotation(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadRotateX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

// ----------------------------------------------------------------
// Name:		LoadTranslate
// Description: None
// ----------------------------------------------------------------
void mat4::LoadTranslation(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();
	SetTranslation(vec3(x, y, z));
}

// ----------------------------------------------------------------
// Name:		LoadTranslate
// Description: None
// ----------------------------------------------------------------
void mat4::LoadTranslation(const vec3 &v)
{
	LoadIdentity();
	SetTranslation(v);
}

// ----------------------------------------------------------------
// Name:		LoadScale
// Description: None
// ----------------------------------------------------------------
void mat4::LoadScale(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();

	k[0][0] = x;
	k[1][1] = y;
	k[2][2] = z;
}

// ----------------------------------------------------------------
// Name:		LoadRotateX
// Description: None
// ----------------------------------------------------------------
void mat4::LoadRotateX(fp32 Angle)
{
	fp32 sina = (fp32)Sin(Angle);
	fp32 cosa = (fp32)Cos(Angle);

	LoadIdentity();

	k[1][1] = cosa; k[2][1] =-sina;
	k[1][2] = sina; k[2][2] = cosa;
}

// ----------------------------------------------------------------
// Name:		LoadRotateY
// Description: None
// ----------------------------------------------------------------
void mat4::LoadRotateY(fp32 Angle)
{
	fp32 sina = (fp32)Sin(Angle);
	fp32 cosa = (fp32)Cos(Angle);

	LoadIdentity();

	k[0][0] = cosa; k[0][2] =-sina;
	k[2][0] = sina; k[2][2] = cosa;
}

// ----------------------------------------------------------------
// Name:		LoadRotateZ
// Description: None
// ----------------------------------------------------------------
void mat4::LoadRotateZ(fp32 Angle)
{
	fp32 sina = (fp32)Sin(Angle);
	fp32 cosa = (fp32)Cos(Angle);

	LoadIdentity();

	k[0][0] = cosa; k[1][0] =-sina;
	k[0][1] = sina; k[1][1] = cosa;
}

// ----------------------------------------------------------------
// Name:		Translate
// Description: None
// ----------------------------------------------------------------
void mat4::Translate(fp32 x, fp32 y, fp32 z)
{
	mat4 m;
	m.LoadTranslation(x, y, z);

	*this = *this * m;
}

// ----------------------------------------------------------------
// Name:		Translate
// Description: None
// ----------------------------------------------------------------
void mat4::Translate(const vec3 &v)
{
	mat4 m;
	m.LoadTranslation(v);

	*this = *this * m;
}

// ----------------------------------------------------------------
// Name:		Scale
// Description: None
// ----------------------------------------------------------------
void mat4::Scale(fp32 x, fp32 y, fp32 z)
{
	mat4 m;
	m.LoadScale(x ,y, z);

	*this = *this * m;
}

// ----------------------------------------------------------------
// Name:		RotateX
// Description: None
// ----------------------------------------------------------------
void mat4::RotateX(fp32 Angle)
{
	mat4 m;
	m.LoadRotateX(Angle);

	*this = *this * m;
}

// ----------------------------------------------------------------
// Name:		RotateY
// Description: None
// ----------------------------------------------------------------
void mat4::RotateY(fp32 Angle)
{
	mat4 m;
	m.LoadRotateY(Angle);

	*this = *this * m;
}

// ----------------------------------------------------------------
// Name:		RotateZ
// Description: None
// ----------------------------------------------------------------
void mat4::RotateZ(fp32 Angle)
{
	mat4 m;
	m.LoadRotateZ(Angle);

	*this = *this * m;
}

// ----------------------------------------------------------------
// Name:		GetTranspose
// Description: None
// ----------------------------------------------------------------
mat4 mat4::GetTranspose() const
{
	mat4 Result;

	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			Result.k[i][j] = k[j][i];

	return Result;
}

// ----------------------------------------------------------------
// Name:		GetOrthogonalInverse
// Description: None
// ----------------------------------------------------------------
mat4 mat4::GetOrthogonalInverse() const
{
	mat4 Inverse;

	Inverse.LoadIdentity();

	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			Inverse.k[i][j] = k[j][i];

	Inverse.Translate(-GetTranslation());

    return Inverse;
}

// ----------------------------------------------------------------
// Name:		LookAt
// Description: None
// ----------------------------------------------------------------
void mat4::LookAt(const vec3 &View, const vec3 &Up)
{
	vec3 z = View;
	vec3 x = z.Cross(Up); x.Normalize();
	vec3 y = x.Cross(z);

	LoadIdentity();
	SetRow(0, x);
	SetRow(1, y);
	SetRow(2, -z);
}

// ----------------------------------------------------------------
// Name:		LookAt
// Description: None
// ----------------------------------------------------------------
void mat4::LookAt(const vec3 &Position, const vec3 &View, const vec3 &Up)
{
	LookAt(View, Up);
	Translate(-Position);
}

// ----------------------------------------------------------------
// Name:		LoadOrthoProjection
// Description: None
// ----------------------------------------------------------------
void mat4::LoadOrthoProjection(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax)
{
	MemFill(k, 0, sizeof(k));

	fp32 invxdelta = 1.0f / (xmax - xmin);
	fp32 invydelta = 1.0f / (ymax - ymin);
	fp32 invzdelta = 1.0f / (zmax - zmin);

	k[0][0] = 2*invxdelta;
	k[1][1] = 2*invydelta;
	k[2][2] = -2*invzdelta;
	k[3][3] = 1.0f;
	k[3][0] = -(xmax + xmin) * invxdelta;
	k[3][1] = -(ymax + ymin) * invydelta;
	k[3][2] = -(zmax + zmin) * invzdelta;
}

// ----------------------------------------------------------------
// Name:		LoadPerspectiveProjection
// Description: None
// ----------------------------------------------------------------
void mat4::LoadPerspectiveProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far)
{
	MemFill(k, 0, sizeof(k));

	fp32 f = 1.0f / Tan(Fov * Pi / 360.0f);
	fp32 d = 1.0f / (Near - Far);

	k[0][0] = f / Aspect;
	k[1][1] = f;
	k[2][2] = (Far + Near) * d;
	k[3][2] = (2.0f * Far * Near) * d;
	k[2][3] = -1;
}
