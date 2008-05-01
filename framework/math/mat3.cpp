// ----------------------------------------------------------------
// File: mat3.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef APA

#include <framework/base/libc.h>
#include "mat3.h"

using namespace NFramework;

mat3::mat3()
{
}

mat3::mat3(const fp32 *pMatrix)
{
	int i = 0;

	for (int y = 0; y < 3; y++)
		for (int x = 0; x < 3; x++)
			k[y][x] = pMatrix[i++];
}

mat3::mat3(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadEuler(AngleX, AngleY, AngleZ);
}

mat3::mat3(const vec3 &X, const vec3 &Y, const vec3 &Z)
{
	SetXAxis(X);
	SetYAxis(Y);
	SetZAxis(Z);
}

vec3 mat3::operator *(const vec3 &v) const
{
	return vec3(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0],
				v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1],
				v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2]);
}

vec3 operator *(const vec3 &v, const mat3 &m)
{
	return vec3(v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2],
				v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2],
				v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2]);
}

mat3 mat3::operator *(const mat3 &m) const
{
	mat3 Result;

	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
		{
			Result.k[i][j] = 0;

			for (int a = 0; a < 3; a++)
				Result.k[i][j] += k[a][j] * m.k[i][a];
		}

	return Result;
}

void mat3::operator *=(const mat3 &m)
{
	*this = *this * m;
}

fp32* mat3::operator [](int i)
{
	return k[i];
}

const fp32* mat3::operator [](int i) const
{
	return k[i];
}

const mat3& mat3::LoadIdentity()
{
	k[0][1] = k[0][2] = 0;
	k[1][0] = k[1][2] = 0;
	k[2][0] = k[2][1] = 0;
	k[0][0] = k[1][1] = k[2][2] = 1;

	return *this;
}

void mat3::LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
{
	LoadRotateX(AngleX);
	RotateY(AngleY);
	RotateZ(AngleZ);
}

void mat3::LoadRotateX(fp32 Angle)
{
	fp32 sina = (fp32)Sin(Angle);
	fp32 cosa = (fp32)Cos(Angle);

	LoadIdentity();

	k[1][1] = cosa; k[2][1] =-sina;
	k[1][2] = sina; k[2][2] = cosa;
}

void mat3::LoadRotateY(fp32 Angle)
{
	fp32 sina = (fp32)Sin(Angle);
	fp32 cosa = (fp32)Cos(Angle);

	LoadIdentity();

	k[0][0] = cosa; k[0][2] =-sina;
	k[2][0] = sina; k[2][2] = cosa;
}

void mat3::LoadRotateZ(fp32 Angle)
{
	fp32 sina = (fp32)Sin(Angle);
	fp32 cosa = (fp32)Cos(Angle);

	LoadIdentity();

	k[0][0] = cosa; k[1][0] =-sina;
	k[0][1] = sina; k[1][1] = cosa;
}

void mat3::RotateX(fp32 Angle)
{
	mat3 m;
	m.LoadRotateX(Angle);

	*this = *this * m;
}

void mat3::RotateY(fp32 Angle)
{
	mat3 m;
	m.LoadRotateY(Angle);

	*this = *this * m;
}

void mat3::RotateZ(fp32 Angle)
{
	mat3 m;
	m.LoadRotateZ(Angle);

	*this = *this * m;
}

mat3 mat3::GetTranspose() const
{
	mat3 Result;

	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++)
			Result.k[i][j] = k[j][i];

	return Result;
}

#endif
