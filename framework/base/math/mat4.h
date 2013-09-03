// ----------------------------------------------------------------
// File: mat4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/cpu/v128.h>
#include "vec3.h"
#include "vec4.h"

// ----------------------------------------------------------------
// Class:		FMatrix4
// Description: 4x4 matrix
// ----------------------------------------------------------------
class F_ALIGN(16) FMatrix4
{
public:
	// Construct an uninitialized matrix
	FMatrix4();
	// Construct from euler angles
	FMatrix4(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
	// Construct from three column vectors
	FMatrix4(const vec3& X, const vec3& Y, const vec3& Z);
	// Construct from four column vectors
	FMatrix4(const vec4& X, const vec4& Y, const vec4& Z, const vec4& W);
	// Construct from pointer to 16 floats
	explicit FMatrix4(const fp32* pMatrix); // explicit for performance reasons

	void LoadZero();
	void LoadIdentity();
	void LoadEulerAngles(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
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

	bool Inverse();
	void InverseOrthogonal();
	void Transpose();
	void Transpose3x3();

	FMatrix4 GetInverse() const;
	FMatrix4 GetInverseOrthogonal() const;
	FMatrix4 GetTranspose() const;
	FMatrix4 GetTranspose3x3() const;

	void GetEulerAngles(fp32& rAngleX, fp32& rAngleY, fp32& rAngleZ) const;

	F_FORCEINLINE void SetRow(int i, const vec3& v)						{ m_s[0][i] = v.x; m_s[1][i] = v.y; m_s[2][i] = v.z; }
	F_FORCEINLINE void SetRow(int i, const vec4& v)						{ m_s[0][i] = v.x; m_s[1][i] = v.y; m_s[2][i] = v.z; m_s[3][i] = v.w; }
	F_FORCEINLINE void SetColumn(int i, const vec3& v)					{ m_s[i][0] = v.x; m_s[i][1] = v.y; m_s[i][2] = v.z; }
	F_FORCEINLINE void SetColumn(int i, const vec4& v)					{ m_s[i][0] = v.x; m_s[i][1] = v.y; m_s[i][2] = v.z; m_s[i][3] = v.w; }
	F_FORCEINLINE void SetXAxis(const vec3& v)							{ SetColumn(0, v); }
	F_FORCEINLINE void SetYAxis(const vec3& v)							{ SetColumn(1, v); }
	F_FORCEINLINE void SetZAxis(const vec3& v)							{ SetColumn(2, v); }
	F_FORCEINLINE void SetTranslation(const vec3& v)					{ SetColumn(3, v); }
	F_FORCEINLINE vec3 GetRow(int i)							const	{ return vec3(m_s[0][i], m_s[1][i], m_s[2][i]); }
	F_FORCEINLINE vec3 GetColumn(int i)							const	{ return vec3(m_s[i][0], m_s[i][1], m_s[i][2]); }
	F_FORCEINLINE vec3 GetXAxis()								const	{ return GetColumn(0); }
	F_FORCEINLINE vec3 GetYAxis()								const	{ return GetColumn(1); }
	F_FORCEINLINE vec3 GetZAxis()								const	{ return GetColumn(2); }
	F_FORCEINLINE vec3 GetTranslation()							const	{ return GetColumn(3); }
	F_FORCEINLINE fp32* GetPtr()										{ return &m_s[0][0]; }
	F_FORCEINLINE const fp32* GetPtr()							const	{ return &m_s[0][0]; }

	F_FORCEINLINE fp32* operator [] (int i)								{ return m_s[i]; }
	F_FORCEINLINE const fp32* operator [] (int i)				const	{ return m_s[i]; }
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
		fp32 m_s[4][4];	// Scalars
		v128 m_v[4];	// Vectors
	};
};

typedef FMatrix4 mat4;
