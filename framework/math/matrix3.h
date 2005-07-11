// ----------------------------------------------------------------
// File: matrix3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef _MATH_MATRIX3_
#define _MATH_MATRIX3_

#include <foo/base/base.h>
#include <foo/base/math.h>
#include "vector3.h"

namespace NMath
{

	//
	// 3x3 Matrix
	//
	template <class T>
	class TMatrix3
	{
	public:
		TMatrix3<T>()
		{
			k[0][3] = k[1][3] = k[2][3] = k[3][0] = k[3][1] = k[3][2] = 0;
			k[3][3] = 1;
		}

		//
		TMatrix3<T>(T k00, T k01, T k02, T k10, T k11, T k12, T k20, T k21, T k22)
		{
			k[0][3] = k[1][3] = k[2][3] = k[3][0] = k[3][1] = k[3][2] = 0;
			k[3][3] = 1;

			k[0][0] = k00; k[0][1] = k01; k[0][2] = k02;
			k[1][0] = k10; k[1][1] = k11; k[1][2] = k12;
			k[2][0] = k20; k[2][1] = k21; k[2][2] = k22;
		}

		//
		TMatrix3<T>(const TVector3<T> &_Col0,const TVector3<T> &_Col1,const TVector3<T> &_Col2)
		{
			k[0][3] = k[1][3] = k[2][3] = k[3][0] = k[3][1] = k[3][2] = 0;
			k[3][3] = 1;

			k[0][0] = _Col0.x; k[0][1] = _Col0.y; k[0][2] = _Col0.z;
			k[1][0] = _Col1.x; k[1][1] = _Col1.y; k[1][2] = _Col1.z;
			k[2][0] = _Col2.x; k[2][1] = _Col2.y; k[2][2] = _Col2.z;
		}

		//
		TVector3<T> operator *(const TVector3<T> &_Vector) const
		{
			return TVector3<T>(	_Vector.x*k[0][0] + _Vector.y*k[1][0] + _Vector.z*k[2][0],
								_Vector.x*k[0][1] + _Vector.y*k[1][1] + _Vector.z*k[2][1],
								_Vector.x*k[0][2] + _Vector.y*k[1][2] + _Vector.z*k[2][2]);
		}

		//
		friend TVector3<T> operator *(const TVector3<T> &_Vector,const TMatrix3<T> &_Matrix)
		{
			return TVector3<T>(	_Vector.x*_Matrix.k[0][0] + _Vector.y*_Matrix.k[0][1] + _Vector.z*_Matrix.k[0][2],
								_Vector.x*_Matrix.k[1][0] + _Vector.y*_Matrix.k[1][1] + _Vector.z*_Matrix.k[1][2],
								_Vector.x*_Matrix.k[2][0] + _Vector.y*_Matrix.k[2][1] + _Vector.z*_Matrix.k[2][2]);
		}

		//
		TMatrix3 operator *(const TMatrix3 &_Matrix) const
		{
			TMatrix3 Result;

			for (int32 i = 0; i < 3; i++)
				for (int32 j = 0; j < 3; j++)
				{
					Result.k[i][j] = 0;

					for (int32 a = 0; a < 3; a++)
						Result.k[i][j] += k[a][j] * _Matrix.k[i][a];
				}

			return Result;
		}

		//
		T* operator [](int32 _i)
		{
			return k[_i];
		}

		//
		const T* operator [](int32 _i) const
		{
			return k[_i];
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
		void LoadRotateX(T _Angle)
		{
			T sina = (T)NFoo::sin(_Angle);
			T cosa = (T)NFoo::cos(_Angle);

			k[0][1] = k[0][2] = k[1][0] = k[2][0] = 0;
			k[0][0] = 1;

			k[1][1] = cosa; k[2][1] =-sina;
			k[1][2] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateY(T _Angle)
		{
			T sina = (T)NFoo::sin(_Angle);
			T cosa = (T)NFoo::cos(_Angle);

			k[0][1] = k[1][0] = k[1][2] = k[2][1] = 0;
			k[1][1] = 1;

			k[0][0] = cosa; k[2][0] =-sina;
			k[0][2] = sina; k[2][2] = cosa;
		}

		//
		void LoadRotateZ(T _Angle)
		{
			T sina = (T)NFoo::sin(_Angle);
			T cosa = (T)NFoo::cos(_Angle);

			k[0][2] = k[1][2] = k[2][0] = k[2][1] = 0;
			k[2][2] = 1;

			k[0][0] = cosa; k[1][0] =-sina;
			k[0][1] = sina; k[1][1] = cosa;
		}

		//
		void RotateX(T _Angle)
		{
			TMatrix3<T> M;
			M.LoadRotateX(_Angle);

			*this = M * *this;
		}

		//
		void RotateY(T _Angle)
		{
			TMatrix3<T> M;
			M.LoadRotateY(_Angle);

			*this = M * *this;
		}

		//
		void RotateZ(T _Angle)
		{
			TMatrix3<T> M;
			M.LoadRotateZ(_Angle);

			*this = M * *this;
		}

		//
		TMatrix3 Transposed()
		{
			TMatrix3 Result;

			for (int i = 0; i < 3; i++)
				for (int j = 0; j < 3; j++)
					Result.k[i][j] = k[j][i];

			return Result;
		}

		T*			LinearAddress()																		{ return &k[0][0]; }
		const T*	LinearAddress()																const	{ return &k[0][0]; }
		TVector3<T> GetRow(int _Index)															const	{ return TVector3<T>(k[_Index][0], k[_Index][1], k[_Index][2]);	}
		TVector3<T> GetColumn(int _Index)														const	{ return TVector3<T>(k[0][_Index], k[1][_Index], k[2][_Index]);	}
		TVector3<T> GetDirection()																const	{ return GetRow(0); }

		static TMatrix3 Identity;

		T k[4][4];		
	};

	template <typename T> TMatrix3<T> TMatrix3<T>::Identity(1,0,0, 0,1,0, 0,0,1);

}

// GLSL Compatibility
typedef NMath::TMatrix3<fp32>	mat3;

#endif
