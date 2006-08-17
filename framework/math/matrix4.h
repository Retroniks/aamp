// ----------------------------------------------------------------
// File: matrix4.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_MATRIX4
#define FRAMEWORK_MATH_MATRIX4

#include <foo/base/base.h>
#include <foo/base/math.h>
#include "vector3.h"
#include "vector4.h"
#include "matrix3.h"

namespace NMath
{
	//
	// 4x4 Matrix
	//
	template <typename T>
	class TMatrix4
	{
	public:
		//
		TMatrix4()
		{
		}

		//
		TMatrix4(T k00, T k01, T k02, T k03, T k10, T k11, T k12, T k13, T k20, T k21, T k22, T k23, T k30, T k31, T k32, T k33)
		{
			k[0][0] = k00; k[1][0] = k01; k[2][0] = k02; k[3][0] = k03;
			k[0][1] = k10; k[1][1] = k11; k[2][1] = k12; k[3][1] = k13;
			k[0][2] = k20; k[1][2] = k21; k[2][2] = k22; k[3][2] = k23;
			k[0][3] = k30; k[1][3] = k31; k[2][3] = k32; k[3][3] = k33;
		}

		//
		TMatrix4(const T *pMatrix)
		{
			int i = 0;

			for (int y = 0; y < 4; y++)
				for (int x = 0; x < 4; x++)
					k[y][x] = pMatrix[i++];
		}

		//
		TMatrix4(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			LoadEuler(AngleX, AngleY, AngleZ);
		}

		//
		explicit TMatrix4(const TMatrix3<T> &M)
		{
			for (int y = 0; y < 3; y++)
				for (int x = 0; x < 3; x++)
					k[y][x] = M.k[y][x];

			k[3][0] = k[3][1] = k[3][2] = k[2][3] = k[1][3] = k[0][3] = 0;
			k[3][3] = 1;
		}

		//
		/*
		TMatrix4(const TVector3<T> &Row0, const TVector3<T> &Row1, const TVector3<T> &Row2)
		{
			k[0][0] = Row0.x; k[0][1] = Row0.y; k[0][2] = Row0.z; k[0][3] = 0;
			k[1][0] = Row1.x; k[1][1] = Row1.y; k[1][2] = Row1.z; k[1][3] = 0;
			k[2][0] = Row2.x; k[2][1] = Row2.y; k[2][2] = Row2.z; k[2][3] = 0;
			k[3][0] = 0; k[3][1] = 0; k[3][2] = 0; k[3][3] = 1;
		}
		*/

		//
		TVector3<T> operator *(const TVector3<T> &v) const
		{
			return TVector3<T>(	v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0],
								v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1],
								v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2]);
		}

		//
		TVector4<T> operator *(const TVector4<T> &v) const
		{
			return TVector4<T>( v.x*k[0][0] + v.y*k[1][0] + v.z*k[2][0] + v.w*k[3][0],
								v.x*k[0][1] + v.y*k[1][1] + v.z*k[2][1] + v.w*k[3][1],
								v.x*k[0][2] + v.y*k[1][2] + v.z*k[2][2] + v.w*k[3][2],
								v.x*k[0][3] + v.y*k[1][3] + v.z*k[2][3] + v.w*k[3][3]);
		}

		//
		friend TVector3<T> operator *(const TVector3<T> &v, const TMatrix4<T> &m)
		{
			return TVector3<T>(	v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + m.k[0][3],
								v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + m.k[1][3],
								v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + m.k[2][3]);
		}

		//
		friend TVector4<T> operator *(const TVector4<T> &v, const TMatrix4<T> &m)
		{
			return TVector4<T>(	v.x*m.k[0][0] + v.y*m.k[0][1] + v.z*m.k[0][2] + v.w*m.k[0][3],
								v.x*m.k[1][0] + v.y*m.k[1][1] + v.z*m.k[1][2] + v.w*m.k[1][3],
								v.x*m.k[2][0] + v.y*m.k[2][1] + v.z*m.k[2][2] + v.w*m.k[2][3],
								v.x*m.k[3][0] + v.y*m.k[3][1] + v.z*m.k[3][2] + v.w*m.k[3][3]);
		}

		//
		TMatrix4 operator *(const TMatrix4 &Matrix) const
		{
			TMatrix4 Result;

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
		T* operator [](int i)
		{
			return k[i];
		}

		//
		const T* operator [](int i) const
		{
			return k[i];
		}

		//
		TMatrix3<T> To3x3() const
		{
			TMatrix3<T> M;

			for (int y = 0; y < 3; y++)
				for (int x = 0; x < 3; x++)
					M.k[x][y] = k[x][y];

			return M;
		}

		//
		void LoadIdentity()
		{
			k[0][1] = k[0][2] = k[0][3] = 0;
			k[1][0] = k[1][2] = k[1][3] = 0;
			k[2][0] = k[2][1] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[0][0] = k[1][1] = k[2][2] = k[3][3] = 1;
		}

		//
		void LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			LoadRotateX(AngleX);
			RotateY(AngleY);
			RotateZ(AngleZ);
		}

		//
		void LoadTranslate(T x, T y, T z)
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
		void LoadTranslate(const TVector3<T> &v)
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
		void LoadScale(T x, T y, T z)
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
		void LoadRotateX(T Angle)
		{
			T sina = (T)NFoo::sin(Angle);
			T cosa = (T)NFoo::cos(Angle);

			k[0][1] = k[0][2] = k[0][3] = 0;
			k[1][0] = k[1][3] = 0;
			k[2][0] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[0][0] = k[3][3] = 1;

			k[1][1] = cosa; k[1][2] =-sina;
			k[2][1] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateY(T Angle)
		{
			T sina = (T)NFoo::sin(Angle);
			T cosa = (T)NFoo::cos(Angle);

			k[0][1] = k[0][3] = 0;
			k[1][0] = k[1][2] = k[1][3] = 0;
			k[2][1] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[1][1] = k[3][3] = 1;

			k[0][0] = cosa; k[0][2] =-sina;
			k[2][0] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateZ(T Angle)
		{
			T sina = (T)NFoo::sin(Angle);
			T cosa = (T)NFoo::cos(Angle);

			k[0][2] = k[0][3] = 0;
			k[1][2] = k[1][3] = 0;
			k[2][0] = k[2][1] = k[2][3] = 0;
			k[3][0] = k[3][1] = k[3][2] = 0;
			k[2][2] = k[3][3] = 1;

			k[0][0] = cosa; k[0][1] =-sina;
			k[1][0] = sina; k[1][1] = cosa;
		}

		//
		void Translate(T x, T y, T z)
		{
			// FIXME
			TMatrix4<T> M;
			M.LoadTranslate(x, y, z);

			*this = M * *this;
		}

		//
		void Translate(const TVector3<T> &v)
		{
			TMatrix4<T> M;
			M.LoadTranslate(v);

			*this = M * *this;
		}

		//
		void Scale(T x, T y, T z)
		{
			TMatrix4<T> M;
			M.LoadScale(x ,y, z);

			*this = M * *this;
		}

		//
		void RotateX(T Angle)
		{
			TMatrix4<T> M;
			M.LoadRotateX(Angle);

			*this = M * *this;
		}

		//
		void RotateY(T Angle)
		{
			TMatrix4<T> M;
			M.LoadRotateY(Angle);

			*this = M * *this;
		}

		//
		void RotateZ(T Angle)
		{
			TMatrix4<T> M;
			M.LoadRotateZ(Angle);

			*this = M * *this;
		}

		//
		TMatrix4 GetTranspose() const
		{
			TMatrix4 Result;

			for (int i = 0; i < 4; i++)
				for (int j = 0; j < 4; j++)
					Result.k[i][j] = k[j][i];

			return Result;
		}

		T*			GetPointer()						{ return &k[0][0]; }
		const T*	GetPointer()				const	{ return &k[0][0]; }
		TVector3<T> GetRow(int i)				const	{ return TVector3<T>(k[i][0], k[i][1], k[i][2]);	}
		TVector3<T> GetColumn(int i)			const	{ return TVector3<T>(k[0][i], k[1][i], k[2][i]);	}

		static TMatrix4 Identity;

		T k[4][4];
	};

	template <typename T> TMatrix4<T> TMatrix4<T>::Identity(1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);
}

// GLSL Compatibility
typedef NMath::TMatrix4<fp32>	mat4;

#endif
