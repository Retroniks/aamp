// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: FMatrix4.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/base.h>
#include <framework/base/cpu/v128.h>
#include "vec3.h"
#include "vec4.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMatrix4
// Description: 4x4 matrix
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class F_ALIGN(16) FMatrix4
{
public:
	FMatrix4();
	FMatrix4(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
	FMatrix4(const vec3& X, const vec3& Y, const vec3& Z);
	FMatrix4(const vec4& X, const vec4& Y, const vec4& Z, const vec4& W);
	explicit FMatrix4(const fp32* pMatrix); // explicit for performance reasons

	void LoadZero();
	void LoadIdentity();
	void LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
	void LoadTranslation(fp32 x, fp32 y, fp32 z);
	void LoadTranslation(const vec3& v);
	void LoadRotateX(fp32 Angle);
	void LoadRotateY(fp32 Angle);
	void LoadRotateZ(fp32 Angle);
	void LoadScale(fp32 x, fp32 y, fp32 z);

	void Translate(fp32 x, fp32 y, fp32 z);
	void Translate(const vec3& v);
	void RotateX(fp32 Angle);
	void RotateY(fp32 Angle);
	void RotateZ(fp32 Angle);
	void Rotate(const vec3& Origin, const vec3& Axis, fp32 Angle);
	void Scale(fp32 x, fp32 y, fp32 z);

	vec3 Multiply3x3(const vec3& v) const;
	vec3 Multiply3x3Transpose(const vec3& v) const;

	bool InverseSelf();
	void InverseOrthogonalSelf();
	void TransposeSelf();
	void Transpose3x3Self();

	FMatrix4 Inverse() const;
	FMatrix4 InverseOrthogonal() const;
	FMatrix4 Transpose() const;
	FMatrix4 Transpose3x3() const;

	// FIXME: Move camera functions to FMathUtil or similar
	void LoadLookAt(const vec3& View, const vec3& Up);
	void LoadLookAt(const vec3& Position, const vec3& View, const vec3& Up);
	void LoadOrthoProjection(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax);
	void LoadPerspectiveProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far);

	F_FORCEINLINE void SetRow(int i, const vec3& v)						{ s[0][i] = v.x; s[1][i] = v.y; s[2][i] = v.z; }
	F_FORCEINLINE void SetRow(int i, const vec4& v)						{ s[0][i] = v.x; s[1][i] = v.y; s[2][i] = v.z; s[3][i] = v.w; }
	F_FORCEINLINE void SetColumn(int i, const vec3& v)					{ s[i][0] = v.x; s[i][1] = v.y; s[i][2] = v.z; }
	F_FORCEINLINE void SetColumn(int i, const vec4& v)					{ s[i][0] = v.x; s[i][1] = v.y; s[i][2] = v.z; s[i][3] = v.w; }
	F_FORCEINLINE void SetXAxis(const vec3& v)							{ SetColumn(0, v); }
	F_FORCEINLINE void SetYAxis(const vec3& v)							{ SetColumn(1, v); }
	F_FORCEINLINE void SetZAxis(const vec3& v)							{ SetColumn(2, v); }
	F_FORCEINLINE void SetTranslation(const vec3& v)					{ SetColumn(3, v); }
	F_FORCEINLINE vec3 GetRow(int i)							const	{ return vec3(s[0][i], s[1][i], s[2][i]); }
	F_FORCEINLINE vec3 GetColumn(int i)							const	{ return vec3(s[i][0], s[i][1], s[i][2]); }
	F_FORCEINLINE vec3 GetXAxis()								const	{ return GetColumn(0); }
	F_FORCEINLINE vec3 GetYAxis()								const	{ return GetColumn(1); }
	F_FORCEINLINE vec3 GetZAxis()								const	{ return GetColumn(2); }
	F_FORCEINLINE vec3 GetTranslation()							const	{ return GetColumn(3); }
	F_FORCEINLINE fp32* GetPtr()										{ return &s[0][0]; }
	F_FORCEINLINE const fp32* GetPtr()							const	{ return &s[0][0]; }

	F_FORCEINLINE fp32* operator [] (int i)								{ return s[i]; }
	F_FORCEINLINE const fp32* operator [] (int i)				const	{ return s[i]; }
	vec3 operator * (const vec3& v) const;
	vec4 operator * (const vec4& v) const;
	FMatrix4 operator * (const FMatrix4& m) const;
	void operator *= (const FMatrix4& m);
	friend vec3 operator * (const vec3& v, const FMatrix4& m);
	friend vec4 operator * (const vec4& v, const FMatrix4& m);

	static FMatrix4 ms_Identity;

private:
	union
	{
		fp32 s[4][4];	// Scalars
		v128 v[4];		// Vectors
	};
};

typedef FMatrix4 mat4;
