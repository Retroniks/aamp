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
	// Class:		mat4
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class mat4
	{
	public:
		mat4();
		mat4(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		mat4(const vec3 &X, const vec3 &Y, const vec3 &Z);
		mat4(const vec4 &X, const vec4 &Y, const vec4 &Z, const vec4 &W);
		explicit mat4(const fp32 *pMatrix); // explicit for performance reasons

		// Functions
		vec3		Multiply3x3(const vec3 &v) const;
		vec3		Multiply3x3Transpose(const vec3 &v) const;

		void		LoadZero();
		void		LoadIdentity();
		void 		LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ);
		void 		LoadTranslation(fp32 x, fp32 y, fp32 z);
		void 		LoadTranslation(const vec3 &v);
		void 		LoadRotateX(fp32 Angle);
		void 		LoadRotateY(fp32 Angle);
		void 		LoadRotateZ(fp32 Angle);
		void 		LoadScale(fp32 x, fp32 y, fp32 z);

		void 		Translate(fp32 x, fp32 y, fp32 z);
		void 		Translate(const vec3 &v);
		void 		RotateX(fp32 Angle);
		void 		RotateY(fp32 Angle);
		void 		RotateZ(fp32 Angle);
		void		Rotate(const vec3 &Origin, const vec3 &Axis, fp32 Angle);
		void 		Scale(fp32 x, fp32 y, fp32 z);

		bool		Invert(); // Expensive!

		void		LoadLookAt(const vec3 &View, const vec3 &Up);
		void		LoadLookAt(const vec3 &Position, const vec3 &View, const vec3 &Up);
		void		LoadOrthoProjection(fp32 xmin, fp32 xmax, fp32 ymin, fp32 ymax, fp32 zmin, fp32 zmax);
		void		LoadPerspectiveProjection(fp32 Fov, fp32 Aspect, fp32 Near, fp32 Far);

		mat4		GetInverse() const;  // Expensive!
		mat4 		GetTranspose() const;
		mat4		GetOrthogonalInverse() const; 

		F_FORCEINLINE void			SetRow(int i, const vec3 &v)					{ k[0][i] = v.x; k[1][i] = v.y; k[2][i] = v.z; }
		F_FORCEINLINE void			SetRow(int i, const vec4 &v)					{ k[0][i] = v.x; k[1][i] = v.y; k[2][i] = v.z; k[3][i] = v.w; }
		F_FORCEINLINE void			SetColumn(int i, const vec3 &v)					{ k[i][0] = v.x; k[i][1] = v.y; k[i][2] = v.z; }
		F_FORCEINLINE void			SetColumn(int i, const vec4 &v)					{ k[i][0] = v.x; k[i][1] = v.y; k[i][2] = v.z; k[i][3] = v.w; }
		F_FORCEINLINE void			SetXAxis(const vec3 &v)							{ SetColumn(0, v); }
		F_FORCEINLINE void			SetYAxis(const vec3 &v)							{ SetColumn(1, v); }
		F_FORCEINLINE void			SetZAxis(const vec3 &v)							{ SetColumn(2, v); }
		F_FORCEINLINE void			SetTranslation(const vec3 &v)					{ SetColumn(3, v); }
		F_FORCEINLINE vec3			GetRow(int i)							const	{ return vec3(k[0][i], k[1][i], k[2][i]); }
		F_FORCEINLINE vec3			GetColumn(int i)						const	{ return vec3(k[i][0], k[i][1], k[i][2]); }
		F_FORCEINLINE vec3			GetXAxis()								const	{ return GetColumn(0); }
		F_FORCEINLINE vec3			GetYAxis()								const	{ return GetColumn(1); }
		F_FORCEINLINE vec3			GetZAxis()								const	{ return GetColumn(2); }
		F_FORCEINLINE vec3			GetTranslation()						const	{ return GetColumn(3); }
		F_FORCEINLINE fp32*			GetPtr()										{ return &k[0][0]; }
		F_FORCEINLINE const fp32*	GetPtr()								const	{ return &k[0][0]; }

		F_FORCEINLINE fp32*			operator [] (int i)								{ return k[i]; }
		F_FORCEINLINE const fp32* 	operator [] (int i)						const	{ return k[i]; }
		vec3						operator * (const vec3 &v) const;
		vec4						operator * (const vec4 &v) const;
		friend vec3 				operator * (const vec3 &v, const mat4 &m);
		friend vec4 				operator * (const vec4 &v, const mat4 &m);
		mat4						operator * (const mat4 &m) const;
		void						operator *= (const mat4 &m);

		static mat4					ms_Identity;

	private:
		fp32						k[4][4];
	};
}

using NFramework::mat4;

#endif
