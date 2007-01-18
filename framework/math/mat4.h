// ----------------------------------------------------------------
// File: mat4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_MAT4
#define FRAMEWORK_MATH_MAT4

#include <foo/base/base.h>
#include <foo/base/math.h>
#include "vector3.h"
#include "vector4.h"
#include "matrix3.h"

//namespace NMath
//{
	//
	// 4x4 fp32 matrix
	//
	class mat4
	{
	public:
		//
		mat4()
		{
		}

		//
		mat4(fp32 k00, fp32 k01, fp32 k02, fp32 k03, fp32 k10, fp32 k11, fp32 k12, fp32 k13, fp32 k20, fp32 k21, fp32 k22, fp32 k23, fp32 k30, fp32 k31, fp32 k32, fp32 k33)
		{
			k[0][0] = k00; k[1][0] = k01; k[2][0] = k02; k[3][0] = k03;
			k[0][1] = k10; k[1][1] = k11; k[2][1] = k12; k[3][1] = k13;
			k[0][2] = k20; k[1][2] = k21; k[2][2] = k22; k[3][2] = k23;
			k[0][3] = k30; k[1][3] = k31; k[2][3] = k32; k[3][3] = k33;
		}

		//
		mat4(const fp32 *pMatrix)
		{
			int i = 0;

			for (int y = 0; y < 4; y++)
				for (int x = 0; x < 4; x++)
					k[y][x] = pMatrix[i++];
		}

		//
		mat4(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			LoadEuler(AngleX, AngleY, AngleZ);
		}

		//
		explicit mat4(const mat3 &M)
		{
			for (int y = 0; y < 3; y++)
				for (int x = 0; x < 3; x++)
					k[y][x] = M.k[y][x];

			k[3][0] = k[3][1] = k[3][2] = k[2][3] = k[1][3] = k[0][3] = 0;
			k[3][3] = 1;
		}

		//
		/*
		mat4(const vec3 &Row0, const vec3 &Row1, const vec3 &Row2)
		{
			k[0][0] = Row0.x; k[0][1] = Row0.y; k[0][2] = Row0.z; k[0][3] = 0;
			k[1][0] = Row1.x; k[1][1] = Row1.y; k[1][2] = Row1.z; k[1][3] = 0;
			k[2][0] = Row2.x; k[2][1] = Row2.y; k[2][2] = Row2.z; k[2][3] = 0;
			k[3][0] = 0; k[3][1] = 0; k[3][2] = 0; k[3][3] = 1;
		}
		*/

		//
		vec3 operator *(const vec3 &v) const
		{
			return vec3(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0],
						v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1],
						v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2]);
		}

		//
		vec4 operator *(const vec4 &v) const
		{
			return vec4(v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0] + v.w*k[3][0],
						v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1] + v.w*k[3][1],
						v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2] + v.w*k[3][2],
						v.x*k[0][3] + v.y*k[1][3] + v.z*k[2][3] + v.w*k[3][3]);
		}

		//
		friend vec3 operator *(const vec3 &v, const mat4 &m)
		{
			return vec3(v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + m.k[0][3],
						v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + m.k[1][3],
						v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + m.k[2][3]);
		}

		//
		friend vec4 operator *(const vec4 &v, const mat4 &m)
		{
			return vec4(v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + v.w*m.k[0][3],
						v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + v.w*m.k[1][3],
						v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + v.w*m.k[2][3],
						v.x*m.k[3][0] + v.y*m.k[3][1] + v.z*m.k[3][2] + v.w*m.k[3][3]);
		}

		//
		mat4 operator *(const mat4 &Matrix) const
		{
			mat4 Result;

			for (int32 i = 0; i < 4; i++)
				for (int32 j = 0; j < 4; j++)
				{
					Result.k[i][j] = 0;

					for (int32 a = 0; a < 4; a++)
						Result.k[i][j] += k[a][j] * Matrix.k[i][a];
				}

			return Result;
		}

		//
		fp32* operator [](int i)
		{
			return k[i];
		}

		//
		const fp32* operator [](int i) const
		{
			return k[i];
		}

		//
		mat3 GetMat3() const
		{
			mat3 M;

			for (int y = 0; y < 3; y++)
				for (int x = 0; x < 3; x++)
					M.k[x][y] = k[x][y];

			return M;
		}

		//
		mat4 LoadIdentity()
		{
			k[0][1] = k[0][2] = k[0][3] = 0;
			k[1][0] = k[1][2] = k[1][3] = 0;
			k[2][0] = k[2][1] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[0][0] = k[1][1] = k[2][2] = k[3][3] = 1;

			return *this;
		}

		//
		void LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			LoadRotateX(AngleX);
			RotateY(AngleY);
			RotateZ(AngleZ);
		}

		//
		void LoadTranslate(fp32 x, fp32 y, fp32 z)
		{
			k[0][1] = k[0][2] = k[0][3] = 0;
			k[1][0] = k[1][2] = k[1][3] = 0;
			k[2][0] = k[2][1] = k[2][3] = 0;
			k[0][0] = k[1][1] = k[2][2] = k[3][3] = 1;

			k[3][0] = x;
			k[3][1] = y;
			k[3][2] = z;
		}

		//
		void LoadTranslate(const vec3 &v)
		{
			k[0][1] = k[0][2] = k[0][3] = 0;
			k[1][0] = k[1][2] = k[1][3] = 0;
			k[2][0] = k[2][1] = k[2][3] = 0;
			k[0][0] = k[1][1] = k[2][2] = k[3][3] = 1;

			k[3][0] = v.x;
			k[3][1] = v.y;
			k[3][2] = v.z;
		}

		//
		void LoadScale(fp32 x, fp32 y, fp32 z)
		{
			k[0][1] = k[0][2] = k[0][3] = 0;
			k[1][0] = k[1][2] = k[1][3] = 0;
			k[2][0] = k[2][1] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[3][3] = 1;

			k[0][0] = x;
			k[1][1] = y;
			k[2][2] = z;
		}

		//
		void LoadRotateX(fp32 Angle)
		{
			fp32 sina = (fp32)NFoo::sin(Angle);
			fp32 cosa = (fp32)NFoo::cos(Angle);

			k[0][1] = k[0][2] = k[0][3] = 0;
			k[1][0] = k[1][3] = 0;
			k[2][0] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[0][0] = k[3][3] = 1;

			k[1][1] = cosa; k[1][2] =-sina;
			k[2][1] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateY(fp32 Angle)
		{
			fp32 sina = (fp32)NFoo::sin(Angle);
			fp32 cosa = (fp32)NFoo::cos(Angle);

			k[0][1] = k[0][3] = 0;
			k[1][0] = k[1][2] = k[1][3] = 0;
			k[2][1] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[1][1] = k[3][3] = 1;

			k[0][0] = cosa; k[0][2] =-sina;
			k[2][0] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateZ(fp32 Angle)
		{
			fp32 sina = (fp32)NFoo::sin(Angle);
			fp32 cosa = (fp32)NFoo::cos(Angle);

			k[0][2] = k[0][3] = 0;
			k[1][2] = k[1][3] = 0;
			k[2][0] = k[2][1] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[2][2] = k[3][3] = 1;

			k[0][0] = cosa; k[0][1] =-sina;
			k[1][0] = sina; k[1][1] = cosa;
		}

		//
		void Translate(fp32 x, fp32 y, fp32 z)
		{
			// FIXME
			mat4 M;
			M.LoadTranslate(x, y, z);

			*this = M * *this;
		}

		//
		void Translate(const vec3 &v)
		{
			mat4 M;
			M.LoadTranslate(v);

			*this = M * *this;
		}

		//
		void Scale(fp32 x, fp32 y, fp32 z)
		{
			mat4 M;
			M.LoadScale(x ,y, z);

			*this = M * *this;
		}

		//
		void RotateX(fp32 Angle)
		{
			mat4 M;
			M.LoadRotateX(Angle);

			*this = M * *this;
		}

		//
		void RotateY(fp32 Angle)
		{
			mat4 M;
			M.LoadRotateY(Angle);

			*this = M * *this;
		}

		//
		void RotateZ(fp32 Angle)
		{
			mat4 M;
			M.LoadRotateZ(Angle);

			*this = M * *this;
		}

		//
		mat4 GetTranspose() const
		{
			mat4 Result;

			for (int i = 0; i < 4; i++)
				for (int j = 0; j < 4; j++)
					Result.k[i][j] = k[j][i];

			return Result;
		}

		//
		void		LookAt(const vec3 &Position, const vec3 &View, const vec3 &Up);

		void		SetRight(const vec3 &v)							{ k[0][0] = v.x; k[1][0] = v.y; k[2][0] = v.z; }
		void		SetUp(const vec3 &v)							{ k[0][1] = v.x; k[1][1] = v.y; k[2][1] = v.z; }
		void		SetView(const vec3 &v)							{ k[0][2] = v.x; k[1][2] = v.y; k[2][2] = v.z; }
		void		SetTranslation(const vec3 &v)					{ k[3][0] = v.x; k[3][1] = v.y; k[3][2] = v.z; }

		fp32*		GetPointer()									{ return &k[0][0]; }
		const fp32*	GetPointer()							const	{ return &k[0][0]; }

		fp32 k[4][4];
	};
//}

// GLSL Compatibility
//typedef NMath::mat4<fp32>	mat4;

#endif
