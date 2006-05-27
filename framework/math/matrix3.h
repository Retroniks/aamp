// ----------------------------------------------------------------
// File: matrix3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MATH_MATRIX3
#define FRAMEWORK_MATH_MATRIX3

#include <foo/base/base.h>
#include <foo/base/math.h>
#include "vector3.h"

namespace NMath
{
	//
	// 3x3 Matrix
	//
	template <typename T>
	class TMatrix3
	{
	public:
		TMatrix3()
		{
		}

		//
		TMatrix3(T k00, T k01, T k02, T k10, T k11, T k12, T k20, T k21, T k22)
		{
			k[0][0] = k00; k[0][1] = k01; k[0][2] = k02;
			k[1][0] = k10; k[1][1] = k11; k[1][2] = k12;
			k[2][0] = k20; k[2][1] = k21; k[2][2] = k22;
		}

		//
		TMatrix3(const TVector3<T> &Col0, const TVector3<T> &Col1, const TVector3<T> &Col2)
		{
			k[0][0] = Col0.x; k[0][1] = Col0.y; k[0][2] = Col0.z;
			k[1][0] = Col1.x; k[1][1] = Col1.y; k[1][2] = Col1.z;
			k[2][0] = Col2.x; k[2][1] = Col2.y; k[2][2] = Col2.z;
		}

		//
		TMatrix3(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			LoadEuler(AngleX, AngleY, AngleZ);
		}

		//
		TVector3<T> operator *(const TVector3<T> &v) const
		{
			return TVector3<T>(	v.x*k[0][0] + v.y*k[0][1] + v.z*k[0][2],
								v.x*k[1][0] + v.y*k[1][1] + v.z*k[1][2],
								v.x*k[2][0] + v.y*k[2][1] + v.z*k[2][2]);
		}

		//
		friend TVector3<T> operator *(const TVector3<T> &v, const TMatrix3<T> &m)
		{
			return TVector3<T>(	v.x*m.k[0][0] + v.y*m.k[1][0] + v.z*m.k[2][0],
								v.x*m.k[0][1] + v.y*m.k[1][1] + v.z*m.k[2][1],
								v.x*m.k[0][2] + v.y*m.k[1][2] + v.z*m.k[2][2]);
		}

		//
		TMatrix3 operator *(const TMatrix3 &Matrix) const
		{
			TMatrix3 Result;

			for (int32 i = 0; i < 3; i++)
				for (int32 j = 0; j < 3; j++)
				{
					Result.k[i][j] = 0;

					for (int32 a = 0; a < 3; a++)
						Result.k[i][j] += k[a][j] * Matrix.k[i][a];
				}

			return Result;
		}

		//
		T* operator [](int32 i)
		{
			return k[i];
		}

		//
		const T* operator [](int32 i) const
		{
			return k[i];
		}

		//
		void LoadIdentity()
		{
			k[0][1] = k[0][2] = 0;
			k[1][0] = k[1][2] = 0;
			k[2][0] = k[2][1] = 0;
			k[0][0] = k[1][1] = k[2][2] = 1;
		}

		//
		void LoadEuler(fp32 AngleX, fp32 AngleY, fp32 AngleZ)
		{
			LoadRotateX(AngleX);
			RotateY(AngleY);
			RotateZ(AngleZ);
		}

		//
		void LoadRotateX(fp32 Angle)
		{
			T sina = (T)NFoo::sin(Angle);
			T cosa = (T)NFoo::cos(Angle);

			k[0][1] = k[0][2] = k[1][0] = k[2][0] = 0;
			k[0][0] = 1;

			k[1][1] = cosa; k[2][1] =-sina;
			k[1][2] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateY(fp32 Angle)
		{
			T sina = (T)NFoo::sin(Angle);
			T cosa = (T)NFoo::cos(Angle);

			k[0][1] = k[1][0] = k[1][2] = k[2][1] = 0;
			k[1][1] = 1;

			k[0][0] = cosa; k[2][0] =-sina;
			k[0][2] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateZ(fp32 Angle)
		{
			T sina = (T)NFoo::sin(Angle);
			T cosa = (T)NFoo::cos(Angle);

			k[0][2] = k[1][2] = k[2][0] = k[2][1] = 0;
			k[2][2] = 1;

			k[0][0] = cosa; k[1][0] =-sina;
			k[0][1] = sina; k[1][1] = cosa;
		}

		//
		void RotateX(fp32 Angle)
		{
			TMatrix3<T> M;
			M.LoadRotateX(Angle);

			*this = M * *this;
		}

		//
		void RotateY(fp32 Angle)
		{
			TMatrix3<T> M;
			M.LoadRotateY(Angle);

			*this = M * *this;
		}

		//
		void RotateZ(fp32 Angle)
		{
			TMatrix3<T> M;
			M.LoadRotateZ(Angle);

			*this = M * *this;
		}

		//
		TMatrix3 Transposed() const
		{
			TMatrix3 Result;

			for (int i = 0; i < 3; i++)
				for (int j = 0; j < 3; j++)
					Result.k[i][j] = k[j][i];

			return Result;
		}

		T*			GetPointer()																		{ return &k[0][0]; }
		const T*	GetPointer()																const	{ return &k[0][0]; }
		TVector3<T> GetRow(int i)																const	{ return TVector3<T>(k[i][0], k[i][1], k[i][2]);	}
		TVector3<T> GetColumn(int i)															const	{ return TVector3<T>(k[0][i], k[1][i], k[2][i]);	}

		static TMatrix3 Identity;

		T k[3][3];
	};

	template <typename T> TMatrix3<T> TMatrix3<T>::Identity(1,0,0, 0,1,0, 0,0,1);
}

// GLSL Compatibility
typedef NMath::TMatrix3<fp32>	mat3;

#endif
