// ----------------------------------------------------------------
// File: mat4.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include "mat4.h"

mat4::mat4()
{
}

mat4::mat4(const fp32 *pMatrix)
{
	int i = 0;

	for (int y = 0; y < 4; y++)
		for (int x = 0; x < 4; x++)
			k[y][x] = pMatrix[i++];
}

mat4::mat4(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadEuler(AngleX, AngleY, AngleZ);
}


mat4::mat4(const vec3 &X, const vec3 &Y, const vec3 &Z)
{
	LoadIdentity();
	SetXAxis(X);
	SetYAxis(Y);
	SetZAxis(Z);
}

mat4::mat4(const mat3 &m)
{
	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			k[y][x] = m.k[y][x];

	k[3][0] = k[3][1] = k[3][2] = k[2][3] = k[1][3] = k[0][3] = 0;
	k[3][3] = 1;
}

vec3 mat4::operator *(const vec3 &v) const
{
	return vec3(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0] + k[3][0],
				v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1] + k[3][1],
				v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2] + k[3][2]);
}

vec4 mat4::operator *(const vec4 &v) const
{
	return vec4(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0] + v.w*k[3][0],
				v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1] + v.w*k[3][1],
				v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2] + v.w*k[3][2],
				v.x*k[0][3] + v.y*k[1][3] + v.z*k[2][3] + v.w*k[3][3]);
}

vec3 operator *(const vec3 &v, const mat4 &m)
{
	return vec3(v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + m.k[0][3],
				v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + m.k[1][3],
				v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + m.k[2][3]);
}

vec4 operator *(const vec4 &v, const mat4 &m)
{
	return vec4(v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + v.w*m.k[0][3],
				v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + v.w*m.k[1][3],
				v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + v.w*m.k[2][3],
				v.x*m.k[3][0] + v.y*m.k[3][1] + v.z*m.k[3][2] + v.w*m.k[3][3]);
}

mat4 mat4::operator *(const mat4 &m) const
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

void mat4::operator *=(const mat4 &m)
{
	*this = *this * m;
}

fp32* mat4::operator [](int i)
{
	return k[i];
}

const fp32* mat4::operator [](int i) const
{
	return k[i];
}

void mat4::SetUpper3x3(const mat3 &mat3x3)
{
	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			k[x][y] = mat3x3.k[x][y];
}

mat3 mat4::GetUpper3x3() const
{
	mat3 m;

	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			m.k[x][y] = k[x][y];

	return m;
}

const mat4& mat4::LoadZero()
{
	NFoo::MemorySet(k, 0, sizeof(k));
	return *this;
}

const mat4& mat4::LoadIdentity()
{
	k[0][1] = k[0][2] = k[0][3] = 0;
	k[1][0] = k[1][2] = k[1][3] = 0;
	k[2][0] = k[2][1] = k[2][3] = 0;
	k[3][0] = k[3][1] = k[3][2] = 0;
	k[0][0] = k[1][1] = k[2][2] = k[3][3] = 1;

	return *this;
}

void mat4::LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadRotateX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

void mat4::LoadTranslate(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();
	SetTranslation(vec3(x, y, z));
}

void mat4::LoadTranslate(const vec3 &v)
{
	LoadIdentity();
	SetTranslation(v);
}

void mat4::LoadScale(fp32 x, fp32 y, fp32 z)
{
	LoadIdentity();

	k[0][0] = x;
	k[1][1] = y;
	k[2][2] = z;
}

void mat4::LoadRotateX(fp32 Angle)
{
	fp32 sina = (fp32)NFoo::sin(Angle);
	fp32 cosa = (fp32)NFoo::cos(Angle);

	LoadIdentity();

	k[1][1] = cosa; k[2][1] =-sina;
	k[1][2] = sina; k[2][2] = cosa;
}

void mat4::LoadRotateY(fp32 Angle)
{
	fp32 sina = (fp32)NFoo::sin(Angle);
	fp32 cosa = (fp32)NFoo::cos(Angle);

	LoadIdentity();

	k[0][0] = cosa; k[0][2] =-sina;
	k[2][0] = sina; k[2][2] = cosa;
}

void mat4::LoadRotateZ(fp32 Angle)
{
	fp32 sina = (fp32)NFoo::sin(Angle);
	fp32 cosa = (fp32)NFoo::cos(Angle);

	LoadIdentity();

	k[0][0] = cosa; k[1][0] =-sina;
	k[0][1] = sina; k[1][1] = cosa;
}

void mat4::Translate(fp32 x, fp32 y, fp32 z)
{
	mat4 m;
	m.LoadTranslate(x, y, z);

	*this = *this * m;
}

void mat4::Translate(const vec3 &v)
{
	mat4 m;
	m.LoadTranslate(v);

	*this = *this * m;
}

void mat4::Scale(fp32 x, fp32 y, fp32 z)
{
	mat4 m;
	m.LoadScale(x ,y, z);

	*this = *this * m;
}

void mat4::RotateX(fp32 Angle)
{
	mat4 m;
	m.LoadRotateX(Angle);

	*this = *this * m;
}

void mat4::RotateY(fp32 Angle)
{
	mat4 m;
	m.LoadRotateY(Angle);

	*this = *this * m;
}

void mat4::RotateZ(fp32 Angle)
{
	mat4 m;
	m.LoadRotateZ(Angle);

	*this = *this * m;
}

mat4 mat4::GetTranspose() const
{
	mat4 Result;

	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			Result.k[i][j] = k[j][i];

	return Result;
}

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

void mat4::LookAt(const vec3 &View, const vec3 &Up)
{
	mat3 M;
	vec3 z = View;
	vec3 x = z.Cross(Up); x.Normalize();
	vec3 y = x.Cross(z);

	LoadIdentity();
	M.SetXAxis(x);
	M.SetYAxis(y);
	M.SetZAxis(-z);
	SetUpper3x3(M.GetTranspose());
}

void mat4::LookAt(const vec3 &Position, const vec3 &View, const vec3 &Up)
{
	LookAt(View, Up);
	Translate(-Position);
}

void mat4::LoadOrthoProjection( fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax )
{
	NFoo::MemorySet(k, 0, sizeof(k));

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
