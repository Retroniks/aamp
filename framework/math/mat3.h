// ----------------------------------------------------------------
// File: mat3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_MAT3
#define FRAMEWORK_MATH_MAT3

#include <foo/base/base.h>
#include "vector3.h"

//namespace NMath
//{
	//
	// 3x3 fp32 matrix
	//
	class mat3
	{
	public:
		mat3();
		mat3(const fp32 *pMatrix);
		mat3(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		mat3(const vec3 &X, const vec3 &Y, const vec3 &Z);

		// Operators
		vec3		operator *(const vec3 &v) const;
		friend vec3 operator *(const vec3 &v, const mat3 &m);
		mat3		operator *(const mat3 &m) const;
		void		operator *=(const mat3 &m);
		fp32*		operator [](int i);
		const fp32* operator [](int i) const;

		// Functions
		const mat3&	LoadIdentity();
		void 		LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		void 		LoadRotateX(fp32 Angle);
		void 		LoadRotateY(fp32 Angle);
		void 		LoadRotateZ(fp32 Angle);

		void 		RotateX(fp32 Angle);
		void 		RotateY(fp32 Angle);
		void 		RotateZ(fp32 Angle);

		mat3 		GetTranspose()							const;

		// Inline
		void		SetXAxis(const vec3 &v)							{ k[0][0] = v.x; k[1][0] = v.y; k[2][0] = v.z; }
		void		SetYAxis(const vec3 &v)							{ k[0][1] = v.x; k[1][1] = v.y; k[2][1] = v.z; }
		void		SetZAxis(const vec3 &v)							{ k[0][2] = v.x; k[1][2] = v.y; k[2][2] = v.z; }
		void		SetTranslation(const vec3 &v)					{ k[3][0] = v.x; k[3][1] = v.y; k[3][2] = v.z; }
		vec3		GetXAxis()								const	{ return vec3(k[0][0], k[1][0], k[2][0]); }
		vec3		GetYAxis()								const	{ return vec3(k[0][1], k[1][1], k[2][1]); }
		vec3		GetZAxis()								const	{ return vec3(k[0][2], k[1][2], k[2][2]); }

		const fp32*	GetPointer()							const	{ return &k[0][0]; }
		fp32*		GetPointer()									{ return &k[0][0]; }

		fp32 k[4][4];
	};
//}

// GLSL Compatibility
//typedef NMath::mat3<fp32>	mat3;

#endif
