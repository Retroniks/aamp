// ----------------------------------------------------------------
// File: mat4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/memory/memory.h>
#include "vec3.h"
#include "vec4.h"

// ----------------------------------------------------------------
// Class:		FMatrix4x4
// Description: 4x4 matrix stored as column major
// ----------------------------------------------------------------
template <typename T>
class F_ALIGN(16) FMatrix4x4
{
public:
	// Construct an uninitialized matrix
	FMatrix4x4();
	// Construct from three column vectors
	FMatrix4x4(const FVector3<T>& X, const FVector3<T>& Y, const FVector3<T>& Z);
	// Construct from four column vectors
	FMatrix4x4(const FVector4<T>& X, const FVector4<T>& Y, const FVector4<T>& Z, const FVector4<T>& W);
	// Construct from pointer to 16 floats in column order
	explicit FMatrix4x4(const T* pMatrix);
	// Typecast a vector of another type
	template <typename T2> explicit FMatrix4x4(const FMatrix4x4<T2>&);

	// Set all elements to zero
	void ConstructZero();
	// Construct identity matrix
	void ConstructIdentity();
	// Construct a scaling matrix
	void ConstructScaling(const FVector3<T>& Scaling);
	// Construct a rotation matrix around the X-axis
	void ConstructRotationX(T Angle);
	// Construct a rotation matrix around the Y-axis
	void ConstructRotationY(T Angle);
	// Construct a rotation matrix around the Z-axis
	void ConstructRotationZ(T Angle);
	// Construct a rotation matrix around all three axies in that order
	void ConstructRotationXYZ(T AngleX, T AngleY, T AngleZ);
	// Construct a translation matrix
	void ConstructTranslation(const FVector3<T>& Translation);

	// Performs T*M where T is a translation matrix and M is this
	void Translate(const FVector3<T>& Translation);
	// Performs R*M where R is a rotation matrix around X and M is this
	void RotateX(T Angle);
	// Performs R*M where R is a rotation matrix around Y and M is this
	void RotateY(T Angle);
	// Performs R*M where R is a rotation matrix around Z and M is this
	void RotateZ(T Angle);
	// Performs R*M where R is a rotation matrix and M is this
	void Rotate(const FVector3<T>& Origin, const FVector3<T>& Axis, T Angle);
	// Performs S*M where S is a scaling matrix and M is this
	void Scale(const FVector3<T>& Scaling);

	// Vector multiplication M*v where M is upper left 3x3 of this
	FVector3<T> VectorMultiply3x3(const FVector3<T>& v) const;
	// Vector multiplication v*M where M is upper left 3x3 of this
	FVector3<T> VectorMultiply3x3Transpose(const FVector3<T>& v) const;

	// Inverse and returns true if successful
	bool Inverse();
	// Inverse an orthagonal matrix and returns true if successful (faster than Inverse)
	void InverseOrthogonal();
	// Transpose entire matrix
	void Transpose();
	// Transpose upper left 3x3 matrix
	void Transpose3x3();
	// Makes the upper 3x3 vectors normalized and orthogonal to each other
	void OrthoNormalize();
	// Returns true if this is an orthonormal matrix
	bool IsOrthonormal() const;

	// Returns the inverse
	FMatrix4x4<T> GetInverse() const;
	// Returns the inverse of an orthagonal matrix
	FMatrix4x4<T> GetInverseOrthogonal() const;
	// Returns the transpose
	FMatrix4x4<T> GetTranspose() const;
	// Returns the transpose of upper left 3x3
	FMatrix4x4<T> GetTranspose3x3() const;

	// Set xyz in the specified row
	F_FORCEINLINE void SetRowV3(int i, const FVector3<T>& v) { m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; }
	// Set xyzw in the specified row
	F_FORCEINLINE void SetRowV4(int i, const FVector4<T>& v) { m_c[0][i] = v.x; m_c[1][i] = v.y; m_c[2][i] = v.z; m_c[3][i] = v.w; }
	// Set xyz in the specified column
	F_FORCEINLINE void SetColumnV3(int i, const FVector3<T>& v) { m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; }
	// Set xyzw in the specified column
	F_FORCEINLINE void SetColumnV4(int i, const FVector4<T>& v) { m_c[i][0] = v.x; m_c[i][1] = v.y; m_c[i][2] = v.z; m_c[i][3] = v.w; }
	// Set X-axis in a transformation matrix
	F_FORCEINLINE void SetXAxis(const FVector3<T>& v) { SetColumnV3(0, v); }
	// Set Y-axis in a transformation matrix
	F_FORCEINLINE void SetYAxis(const FVector3<T>& v) { SetColumnV3(1, v); }
	// Set Z-axis in a transformation matrix
	F_FORCEINLINE void SetZAxis(const FVector3<T>& v) { SetColumnV3(2, v); }
	// Set translation in a transformation matrix
	F_FORCEINLINE void SetTranslation(const FVector3<T>& v) { SetColumnV3(3, v); }

	// Returns a 3-dimensional vector of the specified row
	F_FORCEINLINE FVector3<T> GetRowV3(int i) const { return FVector3<T>(m_c[0][i], m_c[1][i], m_c[2][i]); }
	// Returns a 4-dimensional vector of the specified row
	F_FORCEINLINE FVector4<T> GetRowV4(int i) const { return FVector4<T>(m_c[0][i], m_c[1][i], m_c[2][i], m_c[3][i]); }
	// Returns a 3-dimensional vector of the specified column
	F_FORCEINLINE FVector3<T> GetColumnV3(int i) const { return FVector3<T>(m_c[i][0], m_c[i][1], m_c[i][2]); }
	// Returns a 4-dimensional vector of the specified column
	F_FORCEINLINE FVector4<T> GetColumnV4(int i) const { return FVector4<T>(m_c[i][0], m_c[i][1], m_c[i][2], m_c[i][3]); }
	// Returns the X axis of a transformation matrix
	F_FORCEINLINE FVector3<T> GetXAxis() const { return GetColumnV3(0); }
	// Returns the Y axis of a transformation matrix
	F_FORCEINLINE FVector3<T> GetYAxis() const { return GetColumnV3(1); }
	// Returns the Z axis of a transformation matrix
	F_FORCEINLINE FVector3<T> GetZAxis() const { return GetColumnV3(2); }
	// Returns the translation of a transformation matrix
	F_FORCEINLINE FVector3<T> GetTranslation() const { return GetColumnV3(3); }
	// Returns a pointer all 16 floats in column order
	F_FORCEINLINE T* GetPtr() { return &m_c[0][0]; }
	// Returns a const pointer all 16 floats in column order
	F_FORCEINLINE const T* GetPtr() const { return &m_c[0][0]; }

	// Returns a pointer to a row specified by the an index
	F_FORCEINLINE T* operator [] (int i) { return m_c[i]; }
	// Returns a const pointer to a row specified by the an index
	F_FORCEINLINE const T* operator [] (int i) const { return m_c[i]; }

	// Matrix multiplication M = M*N
	void operator *= (const FMatrix4x4<T>&);
	// Matrix multiplication M*M and returns the result
	FMatrix4x4<T> operator * (const FMatrix4x4<T>&) const;
	// Vector multiplication M*v with v.w = 1 and returns the result
	FVector3<T> operator * (const FVector3<T>&) const;
	// Vector multiplication M*v and returns the result
	FVector4<T> operator * (const FVector4<T>&) const;
	// Vector multiplication v*M with v.w = 1 and returns the result
	template <typename T2> friend FVector3<T2> operator * (const FVector3<T2>&, const FMatrix4x4<T2>&);
	// Vector multiplication v*M and returns the result
	template <typename T2> friend FVector4<T2> operator * (const FVector4<T2>&, const FMatrix4x4<T2>&);
	// operator ==
	bool operator == (const FMatrix4x4<T>& Other) const { return FMemory::Compare(this, &Other, sizeof(T)) == 0; }

	// Identity matrix
	static FMatrix4x4<T> ms_Identity;

private:
	// 4 columns of 4 floats
	T m_c[4][4];
};

typedef FMatrix4x4<fp32> mat4;

#include "mat4.inl"
