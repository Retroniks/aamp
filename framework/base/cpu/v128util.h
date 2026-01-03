// ----------------------------------------------------------------
// File: v128util.h
//
// Original implementation by Joel de Vahl and Marcus Ålind in 2009
// https://github.com/joeldevahl/simd
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "v128.h"

namespace v128util
{
	// ----------------------------------------------------------------
	// Function:	Cross3
	// Description:	Computes the cross product (vector product) of the first
	//				3 elements of two vectors. The w component is carried from v1.
	// ----------------------------------------------------------------
	F_INLINE v128 Cross3(const v128 v1, const v128 v2)
	{
		const v128 v1_yzxw = v128::Shuffle1(v1, 1, 2, 0, 3);
		const v128 v2_zxyw = v128::Shuffle1(v2, 2, 0, 1, 3);
		const v128 Product1 = v128::Mul(v1_yzxw, v2_zxyw);
		const v128 v1_zxyw = v128::Shuffle1(v1, 2, 0, 1, 3);
		const v128 v2_yzxw = v128::Shuffle1(v2, 1, 2, 0, 3);
		const v128 Product2 = v128::Mul(v1_zxyw, v2_yzxw);
		const v128 Cross = v128::Sub(Product1, Product2);
		return v128::ReplaceW(Cross, v1);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 Mat represented by four v128 vectors.
	//				Input vectors are rows of the source matrix, output vectors
	//				are rows of the transposed matrix.
	// ----------------------------------------------------------------
	F_INLINE void Transpose(const v128 MatRow0, const v128 MatRow1, const v128 MatRow2, const v128 MatRow3, v128& rTransposedRow0, v128& rTransposedRow1, v128& rTransposedRow2, v128& rTransposedRow3)
	{
		const v128 Tmp0 = v128::MergeHigh(MatRow0, MatRow2);
		const v128 Tmp2 = v128::MergeHigh(MatRow1, MatRow3);
		const v128 Tmp1 = v128::MergeLow(MatRow0, MatRow2);
		const v128 Tmp3 = v128::MergeLow(MatRow1, MatRow3);

		rTransposedRow0 = v128::MergeLow(Tmp1, Tmp3);
		rTransposedRow1 = v128::MergeHigh(Tmp1, Tmp3);
		rTransposedRow2 = v128::MergeLow(Tmp0, Tmp2);
		rTransposedRow3 = v128::MergeHigh(Tmp0, Tmp2);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 matrix in-place. The four input vectors
	//				are both source and destination (rows of the matrix).
	// ----------------------------------------------------------------
	F_INLINE void Transpose(v128& rMatRow0, v128& rMatRow1, v128& rMatRow2, v128& rMatRow3)
	{
		Transpose(rMatRow0, rMatRow1, rMatRow2, rMatRow3, rMatRow0, rMatRow1, rMatRow2, rMatRow3);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 matrix from an array of four v128 vectors.
	//				Input array contains rows of the source matrix, output
	//				vectors are rows of the transposed matrix.
	// ----------------------------------------------------------------
	F_INLINE void Transpose(const v128 aMatRows[4], v128& rTransposedRow0, v128& rTransposedRow1, v128& rTransposedRow2, v128& rTransposedRow3)
	{
		Transpose(aMatRows[0], aMatRows[1], aMatRows[2], aMatRows[3], rTransposedRow0, rTransposedRow1, rTransposedRow2, rTransposedRow3);
	}

	// ----------------------------------------------------------------
	// Function:	TransformTransposed
	// Description:	Multiplies a vector by a transposed 4x4 matrix (vector * matrix^T).
	//				The matrix is represented by its rows.
	// ----------------------------------------------------------------
	F_INLINE v128 TransformTransposed(const v128 MatRow0, const v128 MatRow1, const v128 MatRow2, const v128 MatRow3, const v128 v)
	{
		v128 Transformed = v128::Mul(v128::Splat(v, 0), MatRow0);
		Transformed = v128::MulAdd(v128::Splat(v, 1), MatRow1, Transformed);
		Transformed = v128::MulAdd(v128::Splat(v, 2), MatRow2, Transformed);
		Transformed = v128::MulAdd(v128::Splat(v, 3), MatRow3, Transformed);
		return Transformed;
	}

	// ----------------------------------------------------------------
	// Function:	Transform
	// Description:	Multiplies a vector by a 4x4 matrix (vector * matrix).
	//				The matrix is represented by its rows.
	// ----------------------------------------------------------------
	F_INLINE v128 Transform(const v128 MatRow0, const v128 MatRow1, const v128 MatRow2, const v128 MatRow3, const v128 v)
	{
		v128 aTransposedRows[4];
		Transpose(MatRow0, MatRow1, MatRow2, MatRow3, aTransposedRows[0], aTransposedRows[1], aTransposedRows[2], aTransposedRows[3]);
		return TransformTransposed(aTransposedRows[0], aTransposedRows[1], aTransposedRows[2], aTransposedRows[3], v);
	}

	// ----------------------------------------------------------------
	// Function:	MatrixMultiply
	// Description:	Multiplies two 4x4 matrices (M1 * M2). Input matrices are
	//				represented by their rows.
	// ----------------------------------------------------------------
	F_INLINE void MatrixMultiply(	const v128 Mat0Row0, const v128 Mat0Row1, const v128 Mat0Row2, const v128 Mat0Row3,
									const v128 Mat1Row0, const v128 Mat1Row1, const v128 Mat1Row2, const v128 Mat1Row3,
									v128& rResultRow0, v128& rResultRow1, v128& rResultRow2, v128& rResultRow3)
	{
		rResultRow0 = v128::MulAdd(v128::Splat(Mat0Row0, 0), Mat1Row0, v128::Zero());
		rResultRow1 = v128::MulAdd(v128::Splat(Mat0Row1, 0), Mat1Row0, v128::Zero());
		rResultRow2 = v128::MulAdd(v128::Splat(Mat0Row2, 0), Mat1Row0, v128::Zero());
		rResultRow3 = v128::MulAdd(v128::Splat(Mat0Row3, 0), Mat1Row0, v128::Zero());

		rResultRow0 = v128::MulAdd(v128::Splat(Mat0Row0, 1), Mat1Row1, rResultRow0);
		rResultRow1 = v128::MulAdd(v128::Splat(Mat0Row1, 1), Mat1Row1, rResultRow1);
		rResultRow2 = v128::MulAdd(v128::Splat(Mat0Row2, 1), Mat1Row1, rResultRow2);
		rResultRow3 = v128::MulAdd(v128::Splat(Mat0Row3, 1), Mat1Row1, rResultRow3);

		rResultRow0 = v128::MulAdd(v128::Splat(Mat0Row0, 2), Mat1Row2, rResultRow0);
		rResultRow1 = v128::MulAdd(v128::Splat(Mat0Row1, 2), Mat1Row2, rResultRow1);
		rResultRow2 = v128::MulAdd(v128::Splat(Mat0Row2, 2), Mat1Row2, rResultRow2);
		rResultRow3 = v128::MulAdd(v128::Splat(Mat0Row3, 2), Mat1Row2, rResultRow3);

		rResultRow0 = v128::MulAdd(v128::Splat(Mat0Row0, 3), Mat1Row3, rResultRow0);
		rResultRow1 = v128::MulAdd(v128::Splat(Mat0Row1, 3), Mat1Row3, rResultRow1);
		rResultRow2 = v128::MulAdd(v128::Splat(Mat0Row2, 3), Mat1Row3, rResultRow2);
		rResultRow3 = v128::MulAdd(v128::Splat(Mat0Row3, 3), Mat1Row3, rResultRow3);
	}

	// ----------------------------------------------------------------
	// Function:	MatrixMultiplyColumns
	// Description:	Multiplies two 4x4 matrices (M1 * M2). Input matrices are
	//				represented by their columns (column-major storage).
	// ----------------------------------------------------------------
	F_INLINE void MatrixMultiplyColumns(const v128 Mat0Col0, const v128 Mat0Col1, const v128 Mat0Col2, const v128 Mat0Col3,
										const v128 Mat1Col0, const v128 Mat1Col1, const v128 Mat1Col2, const v128 Mat1Col3,
										v128& rResultCol0, v128& rResultCol1, v128& rResultCol2, v128& rResultCol3)
	{
		// For column-major: Result[i] = Mat0 * Mat1[i]
		// Each result column is a linear combination of Mat0's columns weighted by Mat1's column elements
		rResultCol0 = v128::Mul(v128::Splat(Mat1Col0, 0), Mat0Col0);
		rResultCol0 = v128::MulAdd(v128::Splat(Mat1Col0, 1), Mat0Col1, rResultCol0);
		rResultCol0 = v128::MulAdd(v128::Splat(Mat1Col0, 2), Mat0Col2, rResultCol0);
		rResultCol0 = v128::MulAdd(v128::Splat(Mat1Col0, 3), Mat0Col3, rResultCol0);

		rResultCol1 = v128::Mul(v128::Splat(Mat1Col1, 0), Mat0Col0);
		rResultCol1 = v128::MulAdd(v128::Splat(Mat1Col1, 1), Mat0Col1, rResultCol1);
		rResultCol1 = v128::MulAdd(v128::Splat(Mat1Col1, 2), Mat0Col2, rResultCol1);
		rResultCol1 = v128::MulAdd(v128::Splat(Mat1Col1, 3), Mat0Col3, rResultCol1);

		rResultCol2 = v128::Mul(v128::Splat(Mat1Col2, 0), Mat0Col0);
		rResultCol2 = v128::MulAdd(v128::Splat(Mat1Col2, 1), Mat0Col1, rResultCol2);
		rResultCol2 = v128::MulAdd(v128::Splat(Mat1Col2, 2), Mat0Col2, rResultCol2);
		rResultCol2 = v128::MulAdd(v128::Splat(Mat1Col2, 3), Mat0Col3, rResultCol2);

		rResultCol3 = v128::Mul(v128::Splat(Mat1Col3, 0), Mat0Col0);
		rResultCol3 = v128::MulAdd(v128::Splat(Mat1Col3, 1), Mat0Col1, rResultCol3);
		rResultCol3 = v128::MulAdd(v128::Splat(Mat1Col3, 2), Mat0Col2, rResultCol3);
		rResultCol3 = v128::MulAdd(v128::Splat(Mat1Col3, 3), Mat0Col3, rResultCol3);
	}

	// ----------------------------------------------------------------
	// Function:	HorizontalSum
	// Description:	Performs a horizontal add of all 4 components of a vector.
	//				Returns a vector with all components set to (x + y + z + w).
	// ----------------------------------------------------------------
	F_INLINE v128 HorizontalSum(const v128 v)
	{
		const v128 v0 = v128::Splat(v, 0);
		const v128 v1 = v128::Splat(v, 1);
		const v128 v2 = v128::Splat(v, 2);
		const v128 v3 = v128::Splat(v, 3);
		return v128::Add(v128::Add(v0, v1), v128::Add(v2, v3));
	}

	// ----------------------------------------------------------------
	// Function:	HorizontalSum3
	// Description:	Performs a horizontal add of the first 3 components of a vector.
	//				Returns a vector with all components set to (x + y + z).
	// ----------------------------------------------------------------
	F_INLINE v128 HorizontalSum3(const v128 v)
	{
		const v128 v0 = v128::Splat(v, 0);
		const v128 v1 = v128::Splat(v, 1);
		const v128 v2 = v128::Splat(v, 2);
		return v128::Add(v128::Add(v0, v1), v2);
	}

	// ----------------------------------------------------------------
	// Function:	Normalize
	// Description:	Normalizes a 4-component vector to unit length.
	//				Returns the normalized vector (v / |v|).
	// ----------------------------------------------------------------
	F_INLINE v128 Normalize(const v128 v)
	{
		const v128 vLen2 = HorizontalSum(v128::Mul(v, v));
		const v128 vLenRcp = v128::RcpSqrt(vLen2);
		return v128::Mul(vLenRcp, v);
	}

	// ----------------------------------------------------------------
	// Function:	Normalize3
	// Description:	Normalizes the first 3 components of a vector to unit length.
	//				The w component is preserved from the input vector.
	// ----------------------------------------------------------------
	F_INLINE v128 Normalize3(const v128 v)
	{
		const v128 vLen2 = HorizontalSum3(v128::Mul(v, v));
		const v128 vLenRcp = v128::RcpSqrt(vLen2);
		return v128::ReplaceW(v128::Mul(vLenRcp, v), v);
	}

	// ----------------------------------------------------------------
	// Function:	NormalizeW
	// Description:	Performs perspective division by dividing all components by
	//				the w component. Returns (x/w, y/w, z/w, w/w).
	// ----------------------------------------------------------------
	F_INLINE v128 NormalizeW(const v128 v)
	{
		const v128 WRcp = v128::Rcp(v128::Splat(v, 3));
		return v128::Mul(WRcp, v);
	}
}
