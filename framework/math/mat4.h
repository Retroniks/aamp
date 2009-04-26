// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: mat4.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_MATH_MAT4
#define FRAMEWORK_MATH_MAT4

#include <framework/base/base.h>
#include "vec3.h"
#include "vec4.h"

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMatrix4
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMatrix4
	{
	public:
		CMatrix4();
		CMatrix4(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		CMatrix4(const vec3 &X, const vec3 &Y, const vec3 &Z);
		explicit CMatrix4(const fp32 *pMatrix); // explicit for performance reasons

		// Operators
		vec3			operator * (const vec3 &v) const;
		vec4			operator * (const vec4 &v) const;
		friend vec3 	operator * (const vec3 &v, const CMatrix4 &m);
		friend vec4 	operator * (const vec4 &v, const CMatrix4 &m);
		CMatrix4		operator * (const CMatrix4 &m) const;
		void			operator *= (const CMatrix4 &m);
		fp32*			operator [] (int i);
		const fp32* 	operator [] (int i) const;

		// Functions
		vec3			Multiply3x3(const vec3 &v) const;
		vec3			Multiply3x3Transpose(const vec3 &v) const;

		const CMatrix4&	LoadZero();
		const CMatrix4&	LoadIdentity();
		void 			LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		void 			LoadTranslation(fp32 x, fp32 y, fp32 z);
		void 			LoadTranslation(const vec3 &v);
		void 			LoadRotateX(fp32 Angle);
		void 			LoadRotateY(fp32 Angle);
		void 			LoadRotateZ(fp32 Angle);
		void 			LoadScale(fp32 x, fp32 y, fp32 z);

		void 			Translate(fp32 x, fp32 y, fp32 z);
		void 			Translate(const vec3 &v);
		void 			RotateX(fp32 Angle);
		void 			RotateY(fp32 Angle);
		void 			RotateZ(fp32 Angle);
		void			Rotate(const vec3 &Origin, const vec3 &Axis, fp32 Angle);
		void 			Scale(fp32 x, fp32 y, fp32 z);

		void			LookAt(const vec3 &View, const vec3 &Up);
		void			LookAt(const vec3 &Position, const vec3 &View, const vec3 &Up);
		void			LoadOrthoProjection(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax);
		void			LoadPerspectiveProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far);

		CMatrix4 		GetTranspose()							const;
		CMatrix4		GetOrthogonalInverse()					const; 

		// Inlined functions
		void			SetRow(int i, const vec3 &v)					{ k[0][i] = v.x; k[1][i] = v.y; k[2][i] = v.z; }
		void			SetColumn(int i, const vec3 &v)					{ k[i][0] = v.x; k[i][1] = v.y; k[i][2] = v.z; }
		void			SetXAxis(const vec3 &v)							{ SetColumn(0, v); }
		void			SetYAxis(const vec3 &v)							{ SetColumn(1, v); }
		void			SetZAxis(const vec3 &v)							{ SetColumn(2, v); }
		void			SetTranslation(const vec3 &v)					{ SetColumn(3, v); }
		vec3			GetRow(int i)							const	{ return vec3(k[0][i], k[1][i], k[2][i]); }
		vec3			GetColumn(int i)						const	{ return vec3(k[i][0], k[i][1], k[i][2]); }
		vec3			GetXAxis()								const	{ return GetColumn(0); }
		vec3			GetYAxis()								const	{ return GetColumn(1); }
		vec3			GetZAxis()								const	{ return GetColumn(2); }
		vec3			GetTranslation()						const	{ return GetColumn(3); }
		fp32*			GetPointer()									{ return &k[0][0]; }
		const fp32*		GetPointer()							const	{ return &k[0][0]; }

	private:
		fp32			k[4][4];
	};
}

typedef NFramework::CMatrix4 mat4;

#endif
