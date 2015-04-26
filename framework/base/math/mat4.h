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
// Description: 4x4 matrix stored as column major
// ----------------------------------------------------------------
class F_ALIGN(16) FMatrix4
{
public:
	// Construct an uninitialized matrix
	FMatrix4();
	// Construct from three column vectors
	FMatrix4(const vec3& X, const vec3& Y, const vec3& Z);
	// Construct from four column vectors
	FMatrix4(const vec4& X, const vec4& Y, const vec4& Z, const vec4& W);
	// Construct from pointer to 16 floats in column order
	explicit FMatrix4(const fp32* pMatrix);

	// Set all elements to zero
	void ConstructZero();
	// Construct identity matrix
	void ConstructIdentity();
	// Construct a scaling matrix
	void ConstructScaling(const vec3& Scaling);
	// Construct a rotation matrix around the X-axis
	void ConstructRotationX(fp32 Angle);
	// Construct a rotation matrix around the Y-axis
	void ConstructRotationY(fp32 Angle);
	// Construct a rotation matrix around the Z-axis
	void ConstructRotationZ(fp32 Angle);
	// Construct a rotation matrix around all three axies in that order
	void ConstructRotationXYZ(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
	// Construct a translation matrix
	void ConstructTranslation(const vec3& Translation);

	// Performs T*M where T is a translation matrix and M is this
	void Translate(const vec3& Translation);
	// Performs R*M where R is a rotation matrix around X and M is this
	void RotateX(fp32 Angle);
	// Performs R*M where R is a rotation matrix around Y and M is this
	void RotateY(fp32 Angle);
	// Performs R*M where R is a rotation matrix around Z and M is this
	void RotateZ(fp32 Angle);
	// Performs R*M where R is a rotation matrix and M is this
	void Rotate(const vec3& Origin, const vec3& Axis, fp32 Angle);
	// Performs S*M where S is a scaling matrix and M is this
	void Scale(const vec3& Scaling);

	// Vector multiplication M*v where M is upper left 3x3 of this
	vec3 VectorMultiply3x3(const vec3& v) const;
	// Vector multiplication v*M where M is upper left 3x3 of this
	vec3 VectorMultiply3x3Transpose(const vec3& v) const;

	// Inverse and returns true if successful
	bool Inverse();
	// Inverse an orthagonal matrix and returns true if successful (faster than Inverse)
	void InverseOrthogonal();
	// Transpose entire matrix
	void Transpose();
	// Transpose upper left 3x3 matrix
	void Transpose3x3();

	// Returns the inverse
	FMatrix4 GetInverse() const;
	// Returns the inverse of an orthagonal matrix
	FMatrix4 GetInverseOrthogonal() const;
	// Returns the transpose
	FMatrix4 GetTranspose() const;
	// Returns the transpose of upper left 3x3
	FMatrix4 GetTranspose3x3() const;

	// Returns true if this is an orthonormal matrix
	bool IsOrthonormal() const;

	// Set xyz in the specified row
	F_FORCEINLINE void SetRowV3(int i, const vec3& v) { m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; }
	// Set xyzw in the specified row
	F_FORCEINLINE void SetRowV4(int i, const vec4& v) { m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; m_c[3][i] = v.w; }
	// Set xyz in the specified column
	F_FORCEINLINE void SetColumnV3(int i, const vec3& v) { m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; }
	// Set xyzw in the specified column
	F_FORCEINLINE void SetColumnV4(int i, const vec4& v) { m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; m_c[i][3] = v.w; }
	// Set X-axis in a transformation matrix
	F_FORCEINLINE void SetXAxis(const vec3& v) { SetColumnV3(0, v); }
	// Set Y-axis in a transformation matrix
	F_FORCEINLINE void SetYAxis(const vec3& v) { SetColumnV3(1, v); }
	// Set Z-axis in a transformation matrix
	F_FORCEINLINE void SetZAxis(const vec3& v) { SetColumnV3(2, v); }
	// Set translation in a transformation matrix
	F_FORCEINLINE void SetTranslation(const vec3& v) { SetColumnV3(3, v); }

	// Returns a 3-dimensional vector of the specified row
	F_FORCEINLINE vec3 GetRowV3(int i) const { return vec3(m_c[0][i], m_c[1][i], m_c[2][i]); }
	// Returns a 4-dimensional vector of the specified row
	F_FORCEINLINE vec4 GetRowV4(int i) const { return vec4(m_c[0][i], m_c[1][i], m_c[2][i], m_c[3][i]); }
	// Returns a 3-dimensional vector of the specified column
	F_FORCEINLINE vec3 GetColumnV3(int i) const { return vec3(m_c[i][0], m_c[i][1], m_c[i][2]); }
	// Returns a 4-dimensional vector of the specified column
	F_FORCEINLINE vec4 GetColumnV4(int i) const { return vec4(m_c[i][0], m_c[i][1], m_c[i][2], m_c[i][3]); }
	// Returns the X axis of a transformation matrix
	F_FORCEINLINE vec3 GetXAxis() const { return GetColumnV3(0); }
	// Returns the Y axis of a transformation matrix
	F_FORCEINLINE vec3 GetYAxis() const { return GetColumnV3(1); }
	// Returns the Z axis of a transformation matrix
	F_FORCEINLINE vec3 GetZAxis() const { return GetColumnV3(2); }
	// Returns the translation of a transformation matrix
	F_FORCEINLINE vec3 GetTranslation() const { return GetColumnV3(3); }
	// Returns a pointer all 16 floats in column order
	F_FORCEINLINE fp32* GetPtr() { return &m_c[0][0]; }
	// Returns a const pointer all 16 floats in column order
	F_FORCEINLINE const fp32* GetPtr() const { return &m_c[0][0]; }

	// Returns a pointer to a row specified by the an index
	F_FORCEINLINE fp32* operator [] (int i) { return m_c[i]; }
	// Returns a const pointer to a row specified by the an index
	F_FORCEINLINE const fp32* operator [] (int i) const { return m_c[i]; }

	// Vector multiplication M*v with v.w = 1 and returns the result
	vec3 operator * (const vec3& v) const;
	// Vector multiplication M*v and returns the result
	vec4 operator * (const vec4& v) const;
	// Vector multiplication v*M with v.w = 1 and returns the result
	friend vec3 operator * (const vec3& v, const FMatrix4& m);
	// Vector multiplication v*M and returns the result
	friend vec4 operator * (const vec4& v, const FMatrix4& m);
	// Matrix multiplication M*M and returns the result
	FMatrix4 operator * (const FMatrix4& m) const;
	// Matrix multiplication M = M*N
	void operator *= (const FMatrix4& m);

	// Identity matrix
	static FMatrix4 ms_Identity;

private:
	union
	{
		// 4 columns of 4 floats
		fp32 m_c[4][4];
		// 4 columns of v128
		v128 m_c128[4];
	};
};

typedef FMatrix4 mat4;
