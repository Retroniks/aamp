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

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 matrix represented by four v128 vectors.
	//				Can be used for both row-major and column-major matrices.
	//				For row-major: input vectors are rows, output vectors are rows of transposed matrix.
	//				For column-major: input vectors are columns, output vectors are columns of transposed matrix.
	// ----------------------------------------------------------------
	F_INLINE void Transpose(const v128 Mat0, const v128 Mat1, const v128 Mat2, const v128 Mat3, v128& rTransposed0, v128& rTransposed1, v128& rTransposed2, v128& rTransposed3)
	{
		const v128 Tmp0 = v128::MergeHigh(Mat0, Mat2);
		const v128 Tmp2 = v128::MergeHigh(Mat1, Mat3);
		const v128 Tmp1 = v128::MergeLow(Mat0, Mat2);
		const v128 Tmp3 = v128::MergeLow(Mat1, Mat3);

		rTransposed0 = v128::MergeLow(Tmp1, Tmp3);
		rTransposed1 = v128::MergeHigh(Tmp1, Tmp3);
		rTransposed2 = v128::MergeLow(Tmp0, Tmp2);
		rTransposed3 = v128::MergeHigh(Tmp0, Tmp2);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 matrix in-place.
	// ----------------------------------------------------------------
	F_INLINE void Transpose(v128& rMat0, v128& rMat1, v128& rMat2, v128& rMat3)
	{
		Transpose(rMat0, rMat1, rMat2, rMat3, rMat0, rMat1, rMat2, rMat3);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 matrix from an array of four v128 vectors.
	// ----------------------------------------------------------------
	F_INLINE void Transpose(const v128 aMat[4], v128& rTransposed0, v128& rTransposed1, v128& rTransposed2, v128& rTransposed3)
	{
		Transpose(aMat[0], aMat[1], aMat[2], aMat[3], rTransposed0, rTransposed1, rTransposed2, rTransposed3);
	}

	// ----------------------------------------------------------------
	// Namespace:	ColumnMajor
	// Description:	Column-major specific functions
	// ----------------------------------------------------------------
	namespace ColumnMajor
	{
		// ----------------------------------------------------------------
		// Function:	Transform
		// Description:	Multiplies a column-major matrix by a vector (M*v).
		//				The matrix is represented by its columns.
		// ----------------------------------------------------------------
		F_INLINE v128 Transform(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3, const v128 v)
		{
			v128 Transformed = v128::Mul(v128::Splat(v, 0), MatCol0);
			Transformed = v128::MulAdd(v128::Splat(v, 1), MatCol1, Transformed);
			Transformed = v128::MulAdd(v128::Splat(v, 2), MatCol2, Transformed);
			Transformed = v128::MulAdd(v128::Splat(v, 3), MatCol3, Transformed);
			return Transformed;
		}

		// ----------------------------------------------------------------
		// Function:	TransformTransposed
		// Description:	Multiplies a transposed column-major matrix by a vector (M^T*v).
		//				The matrix is represented by its columns, computes v*M.
		// ----------------------------------------------------------------
		F_INLINE v128 TransformTransposed(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3, const v128 v)
		{
			v128 aTransposedCols[4];
			Transpose(MatCol0, MatCol1, MatCol2, MatCol3, aTransposedCols[0], aTransposedCols[1], aTransposedCols[2], aTransposedCols[3]);
			return Transform(aTransposedCols[0], aTransposedCols[1], aTransposedCols[2], aTransposedCols[3], v);
		}

		// ----------------------------------------------------------------
		// Function:	MatrixMultiply
		// Description:	Multiplies two 4x4 matrices (M0 * M1). Input matrices are
		//				represented by their columns (column-major storage).
		// ----------------------------------------------------------------
		F_INLINE void MatrixMultiply(const v128 Mat0Col0, const v128 Mat0Col1, const v128 Mat0Col2, const v128 Mat0Col3,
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
		// Function:	MatrixDeterminant
		// Description:	Calculates the determinant of a 4x4 column-major matrix.
		//				Uses block matrix decomposition for efficient computation.
		//				Reference: https://lxjk.github.io/2017/09/03/Fast-4x4-Matrix-Inverse-with-SSE-SIMD-Explained.html
		// ----------------------------------------------------------------
		F_INLINE v128 MatrixDeterminant(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3)
		{
			// Calculate determinants of 2x2 sub-matrices: (|A|, |C|, |B|, |D|)
			// where the matrix is decomposed into 2x2 blocks:
			// M = | A  B |
			//     | C  D |

			// Helper lambda for 2x2 adjugate multiplication
			const auto Mat2AdjMul = [](v128 Vec1, v128 Vec2) -> v128
			{
				return v128::Sub(
					v128::Mul(v128::Shuffle1(Vec1, 3, 0, 3, 0), Vec2),
					v128::Mul(v128::Shuffle1(Vec1, 2, 1, 2, 1), v128::Shuffle1(Vec2, 1, 0, 3, 2))
				);
			};

			// Calculate determinants of 2x2 sub-matrices: (|A|, |C|, |B|, |D|)
			const v128 DetSub = v128::Sub(
				v128::Mul(
					v128::Shuffle2(MatCol0, MatCol2, 0, 2, 0, 2),
					v128::Shuffle2(MatCol1, MatCol3, 1, 3, 1, 3)
				),
				v128::Mul(
					v128::Shuffle2(MatCol0, MatCol2, 1, 3, 1, 3),
					v128::Shuffle2(MatCol1, MatCol3, 0, 2, 0, 2)
				)
			);

			const v128 DetA = v128::Splat(DetSub, 0);
			const v128 DetC = v128::Splat(DetSub, 1);
			const v128 DetB = v128::Splat(DetSub, 2);
			const v128 DetD = v128::Splat(DetSub, 3);

			// Extract 2x2 sub-matrices from columns
			const v128 SubA = v128::MuxLow(MatCol0, MatCol1);
			const v128 SubC = v128::MuxHigh(MatCol0, MatCol1);
			const v128 SubB = v128::MuxLow(MatCol2, MatCol3);
			const v128 SubD = v128::MuxHigh(MatCol2, MatCol3);

			// Compute intermediate products: D#C and A#B (adjugate multiplications)
			const v128 DC = Mat2AdjMul(SubD, SubC);
			const v128 AB = Mat2AdjMul(SubA, SubB);

			// Compute trace: tr((A#B)(D#C))
			v128 Trace = v128::Mul(AB, v128::Shuffle1(DC, 0, 2, 1, 3));
			Trace = v128::Add(Trace, v128::RotateL(Trace));
			Trace = v128::Add(Trace, v128::RotateL2(Trace));

			// Calculate determinant: |M| = |A|*|D| + |B|*|C| - tr((A#B)(D#C))
			const v128 Det = v128::Sub(v128::Add(v128::Mul(DetA, DetD), v128::Mul(DetB, DetC)), Trace);

			return Det;
		}

		// ----------------------------------------------------------------
		// Function:	MatrixInverse
		// Description:	Inverts a 4x4 column-major matrix using block matrix method.
		//				Returns true if successful, false if matrix is singular.
		//				Reference: https://lxjk.github.io/2017/09/03/Fast-4x4-Matrix-Inverse-with-SSE-SIMD-Explained.html
		// ----------------------------------------------------------------
		F_INLINE bool MatrixInverse(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3,
			v128& rInvCol0, v128& rInvCol1, v128& rInvCol2, v128& rInvCol3, v128 Epsilon)
		{
			// Block matrix method for computing 4x4 matrix inverse
			// Matrix decomposition: M = | A  B |  where A, B, C, D are 2x2 sub-matrices
			//                           | C  D |

			// Helper lambda for 2x2 multiplication
			const auto Mat2Mul = [](v128 Vec1, v128 Vec2) -> v128
			{
				return v128::Add(
					v128::Mul(Vec1, v128::Shuffle1(Vec2, 0, 0, 3, 3)),
					v128::Mul(v128::Shuffle1(Vec1, 2, 3, 0, 1), v128::Shuffle1(Vec2, 1, 1, 2, 2))
				);
			};

			// Helper lambda for 2x2 adjugate multiplication
			const auto Mat2AdjMul = [](v128 Vec1, v128 Vec2) -> v128
			{
				return v128::Sub(
					v128::Mul(v128::Shuffle1(Vec1, 3, 0, 3, 0), Vec2),
					v128::Mul(v128::Shuffle1(Vec1, 2, 1, 2, 1), v128::Shuffle1(Vec2, 1, 0, 3, 2))
				);
			};

			// Helper lambda for 2x2 multiplication with adjugate of second matrix
			const auto Mat2MulAdj = [](v128 Vec1, v128 Vec2) -> v128
			{
				return v128::Sub(
					v128::Mul(Vec1, v128::Shuffle1(Vec2, 3, 3, 0, 0)),
					v128::Mul(v128::Shuffle1(Vec1, 2, 3, 0, 1), v128::Shuffle1(Vec2, 1, 1, 2, 2))
				);
			};

			// Calculate determinants of 2x2 sub-matrices: (|A|, |C|, |B|, |D|)
			const v128 DetSub = v128::Sub(
				v128::Mul(
					v128::Shuffle2(MatCol0, MatCol2, 0, 2, 0, 2),
					v128::Shuffle2(MatCol1, MatCol3, 1, 3, 1, 3)
				),
				v128::Mul(
					v128::Shuffle2(MatCol0, MatCol2, 1, 3, 1, 3),
					v128::Shuffle2(MatCol1, MatCol3, 0, 2, 0, 2)
				)
			);

			const v128 DetA = v128::Splat(DetSub, 0);
			const v128 DetC = v128::Splat(DetSub, 1);
			const v128 DetB = v128::Splat(DetSub, 2);
			const v128 DetD = v128::Splat(DetSub, 3);

			// Extract 2x2 sub-matrices from columns
			const v128 SubA = v128::MuxLow(MatCol0, MatCol1);
			const v128 SubC = v128::MuxHigh(MatCol0, MatCol1);
			const v128 SubB = v128::MuxLow(MatCol2, MatCol3);
			const v128 SubD = v128::MuxHigh(MatCol2, MatCol3);

			// Compute intermediate products: D#C and A#B (adjugate multiplications)
			const v128 DC = Mat2AdjMul(SubD, SubC);
			const v128 AB = Mat2AdjMul(SubA, SubB);

			// Compute trace: tr((A#B)(D#C))
			v128 Trace = v128::Mul(AB, v128::Shuffle1(DC, 0, 2, 1, 3));
			Trace = v128::Add(Trace, v128::RotateL(Trace));
			Trace = v128::Add(Trace, v128::RotateL2(Trace));

			// Calculate determinant: |M| = |A|*|D| + |B|*|C| - tr((A#B)(D#C))
			const v128 Det = v128::Sub(v128::Add(v128::Mul(DetA, DetD), v128::Mul(DetB, DetC)), Trace);

			// Check if matrix is invertible (determinant not near zero)
			if (v128::Extract_i32(v128::CompareL(v128::Abs(Det), Epsilon), 0) != 0)
				return false;

			// Apply adjugate sign pattern and reciprocal determinant
			const v128 AdjSignMask = v128::Load(1.f, -1.f, -1.f, 1.f);
			const v128 DetRcp = v128::Div(AdjSignMask, Det);

			// Compute inverse sub-matrices
			const v128 X = v128::Mul(v128::Sub(v128::Mul(DetD, SubA), Mat2Mul(SubB, DC)), DetRcp);
			const v128 Y = v128::Mul(v128::Sub(v128::Mul(DetB, SubC), Mat2MulAdj(SubD, AB)), DetRcp);
			const v128 Z = v128::Mul(v128::Sub(v128::Mul(DetC, SubB), Mat2MulAdj(SubA, DC)), DetRcp);
			const v128 W = v128::Mul(v128::Sub(v128::Mul(DetA, SubD), Mat2Mul(SubC, AB)), DetRcp);

			// Store result with adjugate shuffle combined
			rInvCol0 = v128::Shuffle2(X, Z, 3, 1, 3, 1);
			rInvCol1 = v128::Shuffle2(X, Z, 2, 0, 2, 0);
			rInvCol2 = v128::Shuffle2(Y, W, 3, 1, 3, 1);
			rInvCol3 = v128::Shuffle2(Y, W, 2, 0, 2, 0);

			return true;
		}
	}

	// ----------------------------------------------------------------
	// Namespace:	RowMajor
	// Description:	Row-major specific functions
	// ----------------------------------------------------------------
	namespace RowMajor
	{
		// ----------------------------------------------------------------
		// Function:	TransformTransposed
		// Description:	Multiplies a vector by a transposed row-major matrix (vector * matrix^T).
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
		// Description:	Multiplies a vector by a row-major matrix (vector * matrix).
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
		//				represented by their rows (row-major storage).
		// ----------------------------------------------------------------
		F_INLINE void MatrixMultiply(const v128 Mat0Row0, const v128 Mat0Row1, const v128 Mat0Row2, const v128 Mat0Row3,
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
	}
}
