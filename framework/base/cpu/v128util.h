// ----------------------------------------------------------------
// File: v128util.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "v128.h"

namespace v128Util
{
	// ----------------------------------------------------------------
	// Function:	HSum3
	// Description:	Performs a horizontal add of the first 3 components of a vector
	//				Returns a vector with all components set to (x + y + z)
	// ----------------------------------------------------------------
	F_INLINE v128 HSum3(const v128 v)
	{
		return v128::HSum(v128::ReplaceW(v, v128::Zero()));
	}

	// ----------------------------------------------------------------
	// Function:	Normalize
	// Description:	Normalizes a 4-component vector to unit length
	//				Returns the normalized vector (v / |v|)
	// ----------------------------------------------------------------
	F_INLINE v128 Normalize(const v128 v)
	{
		return v128::Mul(v128::SqrtRcp(v128::HSum(v128::Mul(v, v))), v);
	}

	// ----------------------------------------------------------------
	// Function:	Normalize3
	// Description:	Normalizes the first 3 components of a vector to unit length
	//				The w component is preserved from the input vector
	// ----------------------------------------------------------------
	F_INLINE v128 Normalize3(const v128 v)
	{
		return v128::ReplaceW(v128::Mul(v128::SqrtRcp(HSum3(v128::Mul(v, v))), v), v);
	}

	// ----------------------------------------------------------------
	// Function:	NormalizeW
	// Description:	Performs perspective division by dividing all components by
	//				the w component. Returns (x/w, y/w, z/w, w/w)
	// ----------------------------------------------------------------
	F_INLINE v128 NormalizeW(const v128 v)
	{
		return v128::Mul(v128::Rcp(v128::Splat<3>(v)), v);
	}

	// ----------------------------------------------------------------
	// Function:	Cross3
	// Description:	Computes the cross product (vector product) of the first
	//				3 elements of two vectors. The w component is zeroed
	// ----------------------------------------------------------------
	F_INLINE v128 Cross3(const v128 v0, const v128 v1)
	{
		const v128 v1_yzxw = v128::Shuffle1<1, 2, 0, 3>(v0);
		const v128 v2_zxyw = v128::Shuffle1<2, 0, 1, 3>(v1);
		const v128 v1_zxyw = v128::Shuffle1<2, 0, 1, 3>(v0);
		const v128 v2_yzxw = v128::Shuffle1<1, 2, 0, 3>(v1);
		return v128::Sub(v128::Mul(v1_yzxw, v2_zxyw), v128::Mul(v1_zxyw, v2_yzxw));
	}

	// ----------------------------------------------------------------
	// Function:	ExpEst
	// Description:	Polynomial estimate of exp(x) (cephes-based, ~3 terms,
	//				single precision). Valid for x in [-88.37, +88.37],
	//				clamped outside this range
	// ----------------------------------------------------------------
	F_INLINE v128 ExpEst(v128 x)
	{
		const v128 ExpHi    = v128::Scalar(88.3762626647949f);
		const v128 ExpLo    = v128::Scalar(-88.3762626647949f);
		const v128 Log2E    = v128::Scalar(1.44269504088896341f);
		const v128 ExpC1    = v128::Scalar(0.693359375f);
		const v128 ExpC2    = v128::Scalar(-2.12194440e-4f);
		const v128 Half     = v128::Scalar(0.5f);
		const v128 One      = v128::Scalar(1.0f);
		const v128 P0       = v128::Scalar(1.9875691500E-4f);
		const v128 P4       = v128::Scalar(1.6666665459E-1f);
		const v128 P5       = v128::Scalar(5.0000001201E-1f);
		const v128 Bias     = v128::Scalar_i32(0x7f);

		x = v128::Clamp(x, ExpLo, ExpHi);

		// Express exp(x) as exp(g + n*log(2))
		v128 Fx = v128::MulAdd(x, Log2E, Half);

		// Floor via truncate + compare
		v128 Tmp = v128::Cast_f32(v128::Cast_i32(Fx));
		v128 Mask = v128::CompareG(Tmp, Fx);
		Mask = v128::And(Mask, One);
		Fx = v128::Sub(Tmp, Mask);

		// Extended precision subtraction of n*log(2)
		x = v128::Sub(x, v128::Mul(Fx, ExpC1));
		x = v128::Sub(x, v128::Mul(Fx, ExpC2));

		const v128 Z = v128::Mul(x, x);

		// Evaluate polynomial (reduced 3-term)
		v128 Y = v128::MulAdd(P0, x, P4);
		Y = v128::MulAdd(Y, x, P5);
		Y = v128::MulAdd(Y, Z, x);
		Y = v128::Add(Y, One);

		// Build 2^n by shifting integer exponent into float format
		const v128 Pow2n = v128::ShiftLeft_i32<23>(v128::Add_i32(v128::Cast_i32(Fx), Bias));
		return v128::Mul(Y, Pow2n);
	}

	// ----------------------------------------------------------------
	// Function:	LogEst
	// Description:	Polynomial estimate of log(x) (cephes-based, ~3 terms,
	//				single precision). Returns NaN for x <= 0
	// ----------------------------------------------------------------
	F_INLINE v128 LogEst(v128 x)
	{
		const v128 One        = v128::Scalar(1.0f);
		const v128 Half       = v128::Scalar(0.5f);
		const v128 SqrtHalf   = v128::Scalar(0.707106781186547524f);
		const v128 LogP0      = v128::Scalar(7.0376836292E-2f);
		const v128 LogP7      = v128::Scalar(-2.4999993993E-1f);
		const v128 LogP8      = v128::Scalar(3.3333331174E-1f);
		const v128 LogQ1      = v128::Scalar(-2.12194440e-4f);
		const v128 LogQ2      = v128::Scalar(0.693359375f);
		const v128 MinNormPos = v128::Scalar_i32(0x00800000);
		const v128 InvMantMsk = v128::Scalar_i32(~0x7f800000);
		const v128 Bias       = v128::Scalar_i32(0x7f);

		const v128 InvalidMask = v128::CompareLE(x, v128::Zero());

		// Cut off denormals
		x = v128::Max(x, MinNormPos);

		// Extract exponent
		v128 E = v128::Cast_f32(v128::Sub_i32(v128::ShiftRight_i32<23>(x), Bias));
		E = v128::Add(E, One);

		// Keep only the fractional part, set exponent to 0 -> range [0.5, 1)
		x = v128::Or(v128::And(x, InvMantMsk), Half);

		// If x < sqrt(0.5), adjust
		const v128 Mask = v128::CompareL(x, SqrtHalf);
		const v128 Tmp = v128::And(x, Mask);
		x = v128::Sub(x, One);
		E = v128::Sub(E, v128::And(One, Mask));
		x = v128::Add(x, Tmp);

		const v128 Z = v128::Mul(x, x);

		// Evaluate polynomial (reduced 3-term)
		v128 Y = v128::MulAdd(LogP0, x, LogP7);
		Y = v128::MulAdd(Y, x, LogP8);
		Y = v128::Mul(Y, x);
		Y = v128::Mul(Y, Z);

		Y = v128::MulAdd(E, LogQ1, Y);
		Y = v128::Sub(Y, v128::Mul(Z, Half));

		x = v128::Add(x, Y);
		x = v128::MulAdd(E, LogQ2, x);

		// Negative arg -> NaN (set all bits)
		return v128::Or(x, InvalidMask);
	}

	// ----------------------------------------------------------------
	// Function:	Exp2Est
	// Description:	Polynomial estimate of exp2(x) = 2^x
	// ----------------------------------------------------------------
	F_INLINE v128 Exp2Est(const v128 x)
	{
		const v128 Log2 = v128::Scalar(0.6931471805599f); // log(2)
		return ExpEst(v128::Mul(x, Log2));
	}

	// ----------------------------------------------------------------
	// Function:	Log2Est
	// Description:	Polynomial estimate of log2(x)
	// ----------------------------------------------------------------
	F_INLINE v128 Log2Est(const v128 x)
	{
		const v128 Log2E = v128::Scalar(1.44269504088896341f); // 1/log(2)
		return v128::Mul(LogEst(x), Log2E);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 matrix represented by four v128 vectors
	//				Can be used for both row-major and column-major matrices
	// ----------------------------------------------------------------
	F_INLINE void Transpose(const v128 Mat0, const v128 Mat1, const v128 Mat2, const v128 Mat3, v128& rTransposed0, v128& rTransposed1, v128& rTransposed2, v128& rTransposed3)
	{
		const v128 Tmp0 = v128::InterleaveHigh(Mat0, Mat2);
		const v128 Tmp2 = v128::InterleaveHigh(Mat1, Mat3);
		const v128 Tmp1 = v128::InterleaveLow(Mat0, Mat2);
		const v128 Tmp3 = v128::InterleaveLow(Mat1, Mat3);

		rTransposed0 = v128::InterleaveLow(Tmp1, Tmp3);
		rTransposed1 = v128::InterleaveHigh(Tmp1, Tmp3);
		rTransposed2 = v128::InterleaveLow(Tmp0, Tmp2);
		rTransposed3 = v128::InterleaveHigh(Tmp0, Tmp2);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose
	// Description:	Transposes a 4x4 matrix in-place
	// ----------------------------------------------------------------
	F_INLINE void Transpose(v128& rMat0, v128& rMat1, v128& rMat2, v128& rMat3)
	{
		Transpose(rMat0, rMat1, rMat2, rMat3, rMat0, rMat1, rMat2, rMat3);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose3x3
	// Description:	Transposes a 3x3 matrix represented by three v128 vectors
	//				The w components of the result vectors are set to 0
	// ----------------------------------------------------------------
	F_INLINE void Transpose3x3(const v128 Mat0, const v128 Mat1, const v128 Mat2, v128& rTransposed0, v128& rTransposed1, v128& rTransposed2)
	{
		const v128 Zero = v128::Zero();
		const v128 Tmp0 = v128::InterleaveHigh(Mat0, Mat2);
		const v128 Tmp2 = v128::InterleaveHigh(Mat1, Zero);
		const v128 Tmp1 = v128::InterleaveLow(Mat0, Mat2);
		const v128 Tmp3 = v128::InterleaveLow(Mat1, Zero);

		rTransposed0 = v128::InterleaveLow(Tmp1, Tmp3);
		rTransposed1 = v128::InterleaveHigh(Tmp1, Tmp3);
		rTransposed2 = v128::InterleaveLow(Tmp0, Tmp2);
	}

	// ----------------------------------------------------------------
	// Function:	Transpose3x3
	// Description:	Transposes a 3x3 matrix in-place
	// ----------------------------------------------------------------
	F_INLINE void Transpose3x3(v128& rMat0, v128& rMat1, v128& rMat2)
	{
		Transpose3x3(rMat0, rMat1, rMat2, rMat0, rMat1, rMat2);
	}

	// ----------------------------------------------------------------
	// Namespace:	ColumnMajor
	// Description:	Column-major specific functions
	// ----------------------------------------------------------------
	namespace ColumnMajor
	{
		// ----------------------------------------------------------------
		// Function:	Transform
		// Description:	Multiplies a column-major matrix by a vector (M*v)
		//				The matrix is represented by its columns
		// ----------------------------------------------------------------
		F_INLINE v128 Transform(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3, const v128 v)
		{
			v128 Transformed = v128::Mul(v128::Splat<0>(v), MatCol0);
			Transformed = v128::MulAdd(v128::Splat<1>(v), MatCol1, Transformed);
			Transformed = v128::MulAdd(v128::Splat<2>(v), MatCol2, Transformed);
			Transformed = v128::MulAdd(v128::Splat<3>(v), MatCol3, Transformed);
			return Transformed;
		}

		// ----------------------------------------------------------------
		// Function:	Transform3x3
		// Description:	Multiplies a column-major 3x3 matrix by a vector (M*v)
		//				The matrix is represented by its columns
		//				The w component is not preserved
		// ----------------------------------------------------------------
		F_INLINE v128 Transform3x3(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 v)
		{
			v128 Transformed = v128::Mul(v128::Splat<0>(v), MatCol0);
			Transformed = v128::MulAdd(v128::Splat<1>(v), MatCol1, Transformed);
			Transformed = v128::MulAdd(v128::Splat<2>(v), MatCol2, Transformed);
			return v128::ReplaceW(Transformed, v);
		}

		// ----------------------------------------------------------------
		// Function:	TransformTransposed
		// Description:	Multiplies a transposed column-major matrix by a vector (M^T*v)
		//				The matrix is represented by its columns, computes v*M
		// ----------------------------------------------------------------
		F_INLINE v128 TransformTransposed(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3, const v128 v)
		{
			const v128 Dot0 = v128::Dot4(MatCol0, v);
			const v128 Dot1 = v128::Dot4(MatCol1, v);
			const v128 Dot2 = v128::Dot4(MatCol2, v);
			const v128 Dot3 = v128::Dot4(MatCol3, v);
			return v128::ConcatLow(v128::InterleaveLow(Dot0, Dot1), v128::InterleaveLow(Dot2, Dot3));
		}

		// ----------------------------------------------------------------
		// Function:	TransformTransposed3x3
		// Description:	Multiplies a transposed column-major 3x3 matrix by a vector (M^T*v)
		//				The matrix is represented by its columns, computes v*M
		//				The w component is preserved from the input vector
		// ----------------------------------------------------------------
		F_INLINE v128 TransformTransposed3x3(const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 v)
		{
			const v128 Dot0 = v128::Dot3(MatCol0, v);
			const v128 Dot1 = v128::Dot3(MatCol1, v);
			const v128 Dot2 = v128::Dot3(MatCol2, v);
			return v128::ReplaceW(v128::ConcatLow(v128::InterleaveLow(Dot0, Dot1), Dot2), v);
		}

		// ----------------------------------------------------------------
		// Function:	MatrixMultiply
		// Description:	Multiplies two 4x4 matrices (M0 * M1). Input matrices are
		//				represented by their columns (column-major storage)
		// ----------------------------------------------------------------
		F_INLINE void MatrixMultiply(
			const v128 Mat0Col0, const v128 Mat0Col1, const v128 Mat0Col2, const v128 Mat0Col3,
			const v128 Mat1Col0, const v128 Mat1Col1, const v128 Mat1Col2, const v128 Mat1Col3,
			v128& rResultCol0, v128& rResultCol1, v128& rResultCol2, v128& rResultCol3)
		{
			// For column-major: Result[i] = Mat0 * Mat1[i]
			// Each result column is a linear combination of Mat0's columns weighted by Mat1's column elements
			rResultCol0 = v128::Mul(v128::Splat<0>(Mat1Col0), Mat0Col0);
			rResultCol0 = v128::MulAdd(v128::Splat<1>(Mat1Col0), Mat0Col1, rResultCol0);
			rResultCol0 = v128::MulAdd(v128::Splat<2>(Mat1Col0), Mat0Col2, rResultCol0);
			rResultCol0 = v128::MulAdd(v128::Splat<3>(Mat1Col0), Mat0Col3, rResultCol0);

			rResultCol1 = v128::Mul(v128::Splat<0>(Mat1Col1), Mat0Col0);
			rResultCol1 = v128::MulAdd(v128::Splat<1>(Mat1Col1), Mat0Col1, rResultCol1);
			rResultCol1 = v128::MulAdd(v128::Splat<2>(Mat1Col1), Mat0Col2, rResultCol1);
			rResultCol1 = v128::MulAdd(v128::Splat<3>(Mat1Col1), Mat0Col3, rResultCol1);

			rResultCol2 = v128::Mul(v128::Splat<0>(Mat1Col2), Mat0Col0);
			rResultCol2 = v128::MulAdd(v128::Splat<1>(Mat1Col2), Mat0Col1, rResultCol2);
			rResultCol2 = v128::MulAdd(v128::Splat<2>(Mat1Col2), Mat0Col2, rResultCol2);
			rResultCol2 = v128::MulAdd(v128::Splat<3>(Mat1Col2), Mat0Col3, rResultCol2);

			rResultCol3 = v128::Mul(v128::Splat<0>(Mat1Col3), Mat0Col0);
			rResultCol3 = v128::MulAdd(v128::Splat<1>(Mat1Col3), Mat0Col1, rResultCol3);
			rResultCol3 = v128::MulAdd(v128::Splat<2>(Mat1Col3), Mat0Col2, rResultCol3);
			rResultCol3 = v128::MulAdd(v128::Splat<3>(Mat1Col3), Mat0Col3, rResultCol3);
		}

		// ----------------------------------------------------------------
		// Function:	MatrixDeterminant
		// Description:	Calculates the determinant of a 4x4 column-major matrix
		//				Uses block matrix decomposition for efficient computation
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
					v128::Mul(v128::Shuffle1<3, 0, 3, 0>(Vec1), Vec2),
					v128::Mul(v128::Shuffle1<2, 1, 2, 1>(Vec1), v128::Shuffle1<1, 0, 3, 2>(Vec2))
				);
			};

			// Calculate determinants of 2x2 sub-matrices: (|A|, |C|, |B|, |D|)
			const v128 DetSub = v128::Sub(
				v128::Mul(
					v128::Shuffle2<0, 2, 0, 2>(MatCol0, MatCol2),
					v128::Shuffle2<1, 3, 1, 3>(MatCol1, MatCol3)
				),
				v128::Mul(
					v128::Shuffle2<1, 3, 1, 3>(MatCol0, MatCol2),
					v128::Shuffle2<0, 2, 0, 2>(MatCol1, MatCol3)
				)
			);

			const v128 DetA = v128::Splat<0>(DetSub);
			const v128 DetC = v128::Splat<1>(DetSub);
			const v128 DetB = v128::Splat<2>(DetSub);
			const v128 DetD = v128::Splat<3>(DetSub);

			// Extract 2x2 sub-matrices from columns
			const v128 SubA = v128::ConcatLow(MatCol0, MatCol1);
			const v128 SubC = v128::ConcatHigh(MatCol0, MatCol1);
			const v128 SubB = v128::ConcatLow(MatCol2, MatCol3);
			const v128 SubD = v128::ConcatHigh(MatCol2, MatCol3);

			// Compute intermediate products: D#C and A#B (adjugate multiplications)
			const v128 DC = Mat2AdjMul(SubD, SubC);
			const v128 AB = Mat2AdjMul(SubA, SubB);

			// Compute trace: tr((A#B)(D#C))
			const v128 Trace = v128::HSum(v128::Mul(AB, v128::Shuffle1<0, 2, 1, 3>(DC)));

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
		F_INLINE bool MatrixInverse(
			const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3,
			v128& rInvCol0, v128& rInvCol1, v128& rInvCol2, v128& rInvCol3, v128 Epsilon)
		{
			// Block matrix method for computing 4x4 matrix inverse
			// Matrix decomposition: M = | A  B |  where A, B, C, D are 2x2 sub-matrices
			//                           | C  D |

			// Helper lambda for 2x2 multiplication
			const auto Mat2Mul = [](v128 Vec1, v128 Vec2) -> v128
			{
				return v128::Add(
					v128::Mul(Vec1, v128::Shuffle1<0, 0, 3, 3>(Vec2)),
					v128::Mul(v128::Shuffle1<2, 3, 0, 1>(Vec1), v128::Shuffle1<1, 1, 2, 2>(Vec2))
				);
			};

			// Helper lambda for 2x2 adjugate multiplication
			const auto Mat2AdjMul = [](v128 Vec1, v128 Vec2) -> v128
			{
				return v128::Sub(
					v128::Mul(v128::Shuffle1<3, 0, 3, 0>(Vec1), Vec2),
					v128::Mul(v128::Shuffle1<2, 1, 2, 1>(Vec1), v128::Shuffle1<1, 0, 3, 2>(Vec2))
				);
			};

			// Helper lambda for 2x2 multiplication with adjugate of second matrix
			const auto Mat2MulAdj = [](v128 Vec1, v128 Vec2) -> v128
			{
				return v128::Sub(
					v128::Mul(Vec1, v128::Shuffle1<3, 3, 0, 0>(Vec2)),
					v128::Mul(v128::Shuffle1<2, 3, 0, 1>(Vec1), v128::Shuffle1<1, 1, 2, 2>(Vec2))
				);
			};

			// Calculate determinants of 2x2 sub-matrices: (|A|, |C|, |B|, |D|)
			const v128 DetSub = v128::Sub(
				v128::Mul(
					v128::Shuffle2<0, 2, 0, 2>(MatCol0, MatCol2),
					v128::Shuffle2<1, 3, 1, 3>(MatCol1, MatCol3)
				),
				v128::Mul(
					v128::Shuffle2<1, 3, 1, 3>(MatCol0, MatCol2),
					v128::Shuffle2<0, 2, 0, 2>(MatCol1, MatCol3)
				)
			);

			const v128 DetA = v128::Splat<0>(DetSub);
			const v128 DetC = v128::Splat<1>(DetSub);
			const v128 DetB = v128::Splat<2>(DetSub);
			const v128 DetD = v128::Splat<3>(DetSub);

			// Extract 2x2 sub-matrices from columns
			const v128 SubA = v128::ConcatLow(MatCol0, MatCol1);
			const v128 SubC = v128::ConcatHigh(MatCol0, MatCol1);
			const v128 SubB = v128::ConcatLow(MatCol2, MatCol3);
			const v128 SubD = v128::ConcatHigh(MatCol2, MatCol3);

			// Compute intermediate products: D#C and A#B (adjugate multiplications)
			const v128 DC = Mat2AdjMul(SubD, SubC);
			const v128 AB = Mat2AdjMul(SubA, SubB);

			// Compute trace: tr((A#B)(D#C))
			const v128 Trace = v128::HSum(v128::Mul(AB, v128::Shuffle1<0, 2, 1, 3>(DC)));

			// Calculate determinant: |M| = |A|*|D| + |B|*|C| - tr((A#B)(D#C))
			const v128 Det = v128::Sub(v128::Add(v128::Mul(DetA, DetD), v128::Mul(DetB, DetC)), Trace);

			// Check if matrix is invertible (determinant not near zero)
			if (v128::Extract_i32<0>(v128::CompareL(v128::Abs(Det), Epsilon)) != 0)
				return false;

			// Apply adjugate sign pattern and reciprocal determinant
			const v128 AdjSignMask = v128::Load(1.0f, -1.0f, -1.0f, 1.0f);
			const v128 DetRcp = v128::Div(AdjSignMask, Det);

			// Compute inverse sub-matrices
			const v128 X = v128::Mul(v128::Sub(v128::Mul(DetD, SubA), Mat2Mul(SubB, DC)), DetRcp);
			const v128 Y = v128::Mul(v128::Sub(v128::Mul(DetB, SubC), Mat2MulAdj(SubD, AB)), DetRcp);
			const v128 Z = v128::Mul(v128::Sub(v128::Mul(DetC, SubB), Mat2MulAdj(SubA, DC)), DetRcp);
			const v128 W = v128::Mul(v128::Sub(v128::Mul(DetA, SubD), Mat2Mul(SubC, AB)), DetRcp);

			// Store result with adjugate shuffle combined
			rInvCol0 = v128::Shuffle2<3, 1, 3, 1>(X, Z);
			rInvCol1 = v128::Shuffle2<2, 0, 2, 0>(X, Z);
			rInvCol2 = v128::Shuffle2<3, 1, 3, 1>(Y, W);
			rInvCol3 = v128::Shuffle2<2, 0, 2, 0>(Y, W);

			return true;
		}

		// ----------------------------------------------------------------
		// Function:	MatrixInverseOrthogonal
		// Description:	Inverts a 4x4 column-major matrix assuming it contains an
		//				orthogonal 3x3 rotation and a translation
		// ----------------------------------------------------------------
		F_INLINE void MatrixInverseOrthogonal(
			const v128 MatCol0, const v128 MatCol1, const v128 MatCol2, const v128 MatCol3,
			v128& rInvCol0, v128& rInvCol1, v128& rInvCol2, v128& rInvCol3)
		{
			Transpose3x3(MatCol0, MatCol1, MatCol2, rInvCol0, rInvCol1, rInvCol2);

			// Compute new translation: -R^T * t
			const v128 NegDot0 = v128::Negate(v128::Dot3(MatCol3, MatCol0));
			const v128 NegDot1 = v128::Negate(v128::Dot3(MatCol3, MatCol1));
			const v128 NegDot2 = v128::Negate(v128::Dot3(MatCol3, MatCol2));

			// Combine into translation column: [NegDot0.x, NegDot1.x, NegDot2.x, 1]
			const v128 TransXY = v128::InterleaveLow(NegDot0, NegDot1);
			const v128 TransZW = v128::InterleaveLow(NegDot2, v128::Scalar(1.0f));
			rInvCol3 = v128::ConcatLow(TransXY, TransZW);
		}
	}
}
