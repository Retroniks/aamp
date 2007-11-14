// ----------------------------------------------------------------
// File: mat4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_MAT4
#define FRAMEWORK_MATH_MAT4

#include <framework/base/base.h>
#include "vector3.h"
#include "vector4.h"
#include "mat3.h"

//namespace NMath
//{
	//
	// 4x4 fp32 matrix
	//
	class mat4
	{
	public:
		mat4();
		mat4(const fp32 *pMatrix);
		mat4(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		mat4(const vec3 &X, const vec3 &Y, const vec3 &Z);
		explicit mat4(const mat3 &m);

		// Operators
		vec3		operator *(const vec3 &v) const;
		vec4		operator *(const vec4 &v) const;
		friend vec3 operator *(const vec3 &v, const mat4 &m);
		friend vec4 operator *(const vec4 &v, const mat4 &m);
		mat4		operator *(const mat4 &m) const;
		void		operator *=(const mat4 &m);
		fp32*		operator [](int i);
		const fp32* operator [](int i) const;

		// Functions
		const mat4&	LoadZero();
		const mat4&	LoadIdentity();
		void 		LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		void 		LoadTranslate(fp32 x, fp32 y, fp32 z);
		void 		LoadTranslate(const vec3 &v);
		void 		LoadScale(fp32 x, fp32 y, fp32 z);
		void 		LoadRotateX(fp32 Angle);
		void 		LoadRotateY(fp32 Angle);
		void 		LoadRotateZ(fp32 Angle);

		void 		Translate(fp32 x, fp32 y, fp32 z);
		void 		Translate(const vec3 &v);
		void 		RotateX(fp32 Angle);
		void 		RotateY(fp32 Angle);
		void 		RotateZ(fp32 Angle);
		void 		Scale(fp32 x, fp32 y, fp32 z);

		void		LookAt(const vec3 &View, const vec3 &Up);
		void		LookAt(const vec3 &Position, const vec3 &View, const vec3 &Up);
		void		LoadOrthoProjection(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax);

		void 		SetUpper3x3(const mat3 &mat3x3);
		mat3 		GetUpper3x3()							const;
		mat4 		GetTranspose()							const;
		mat4		GetOrthogonalInverse()					const; 

		// Inline
		void		SetXAxis(const vec3 &v)							{ k[0][0] = v.x; k[0][1] = v.y; k[0][2] = v.z; }
		void		SetYAxis(const vec3 &v)							{ k[1][0] = v.x; k[1][1] = v.y; k[1][2] = v.z; }
		void		SetZAxis(const vec3 &v)							{ k[2][0] = v.x; k[2][1] = v.y; k[2][2] = v.z; }
		void		SetTranslation(const vec3 &v)					{ k[3][0] = v.x; k[3][1] = v.y; k[3][2] = v.z; }
		vec3		GetXAxis()								const	{ return vec3(k[0][0], k[0][1], k[0][2]); }
		vec3		GetYAxis()								const	{ return vec3(k[1][0], k[1][1], k[1][2]); }
		vec3		GetZAxis()								const	{ return vec3(k[2][0], k[2][1], k[2][2]); }
		vec3		GetTranslation()						const	{ return vec3(k[3][0], k[3][1], k[3][2]); }

		const fp32*	GetPointer()							const	{ return &k[0][0]; }
		fp32*		GetPointer()									{ return &k[0][0]; }

		fp32		k[4][4];
	};
//}

// GLSL Compatibility
//typedef NMath::mat4<fp32>	mat4;

#endif
