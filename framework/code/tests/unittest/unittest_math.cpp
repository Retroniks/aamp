// ----------------------------------------------------------------
// File: unittest_math.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <bit>
#include <framework/base/math/math.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	TestFMath_Abs
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_Abs()
{
	// Integer abs
	if (FMath::Abs(-5) != 5)
		return __LINE__;
	if (FMath::Abs(5) != 5)
		return __LINE__;
	if (FMath::Abs(0) != 0)
		return __LINE__;

	// Float32 abs
	if (FMath::Abs(-3.5f) != 3.5f)
		return __LINE__;
	if (FMath::Abs(3.5f) != 3.5f)
		return __LINE__;
	if (FMath::Abs(0.0f) != 0.0f)
		return __LINE__;

	// Float64 abs
	if (FMath::Abs(-3.5) != 3.5)
		return __LINE__;
	if (FMath::Abs(3.5) != 3.5)
		return __LINE__;
	if (FMath::Abs(0.0) != 0.0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_Sign
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_Sign()
{
	// Integer sign
	if (FMath::Sign(5) != 1)
		return __LINE__;
	if (FMath::Sign(-5) != -1)
		return __LINE__;
	if (FMath::Sign(0) != 1)
		return __LINE__;

	// Float32 sign
	if (FMath::Sign(3.5f) != 1.0f)
		return __LINE__;
	if (FMath::Sign(-3.5f) != -1.0f)
		return __LINE__;
	if (FMath::Sign(0.0f) != 1.0f)
		return __LINE__;

	// Float64 sign
	if (FMath::Sign(3.5) != 1.0)
		return __LINE__;
	if (FMath::Sign(-3.5) != -1.0)
		return __LINE__;
	if (FMath::Sign(0.0) != 1.0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_SignBit
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_SignBit()
{
	// Float32
	if (FMath::SignBit(3.5f))
		return __LINE__;
	if (!FMath::SignBit(-3.5f))
		return __LINE__;
	if (FMath::SignBit(0.0f))
		return __LINE__;

	// Float64
	if (FMath::SignBit(3.5))
		return __LINE__;
	if (!FMath::SignBit(-3.5))
		return __LINE__;
	if (FMath::SignBit(0.0))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_CopySign
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_CopySign()
{
	// Float32
	if (FMath::CopySign(5.0f, -1.0f) != -5.0f)
		return __LINE__;
	if (FMath::CopySign(-5.0f, 1.0f) != 5.0f)
		return __LINE__;
	if (FMath::CopySign(5.0f, 1.0f) != 5.0f)
		return __LINE__;

	// Float64
	if (FMath::CopySign(5.0, -1.0) != -5.0)
		return __LINE__;
	if (FMath::CopySign(-5.0, 1.0) != 5.0)
		return __LINE__;
	if (FMath::CopySign(5.0, 1.0) != 5.0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_FloorCeilRound
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_FloorCeilRound()
{
	// Floor
	if (FMath::Floor(3.7f) != 3.0f)
		return __LINE__;
	if (FMath::Floor(-3.7f) != -4.0f)
		return __LINE__;
	if (FMath::Floor(3.7) != 3.0)
		return __LINE__;

	// Ceil
	if (FMath::Ceil(3.2f) != 4.0f)
		return __LINE__;
	if (FMath::Ceil(-3.2f) != -3.0f)
		return __LINE__;
	if (FMath::Ceil(3.2) != 4.0)
		return __LINE__;

	// Round
	if (FMath::Round(3.4f) != 3.0f)
		return __LINE__;
	if (FMath::Round(3.5f) != 4.0f)
		return __LINE__;
	if (FMath::Round(-3.5f) != -4.0f)
		return __LINE__;

	// RoundToInt32
	if (FMath::RoundToInt32(3.4f) != 3)
		return __LINE__;
	if (FMath::RoundToInt32(3.5f) != 4)
		return __LINE__;
	if (FMath::RoundToInt32(-3.5) != -4)
		return __LINE__;

	// RoundToInt64
	if (FMath::RoundToInt64(3.4f) != 3)
		return __LINE__;
	if (FMath::RoundToInt64(3.5) != 4)
		return __LINE__;
	if (FMath::RoundToInt64(-3.5) != -4)
		return __LINE__;

	// DivideRound
	if (FMath::DivideRound(0, 10) != 0 || FMath::DivideRound(14, 10) != 1 || FMath::DivideRound(15, 10) != 2 || FMath::DivideRound(25, 10) != 3)
		return __LINE__;
	if (FMath::DivideRound(10, 7) != 1 || FMath::DivideRound(11, 7) != 2 || FMath::DivideRound(5u, 1u) != 5u)
		return __LINE__;
	F_ASSERT_STATIC(FMath::DivideRound(15, 10) == 2);

	// DivideCeil
	if (FMath::DivideCeil(0, 10) != 0 || FMath::DivideCeil(1, 10) != 1 || FMath::DivideCeil(10, 10) != 1 || FMath::DivideCeil(11, 10) != 2)
		return __LINE__;
	if (FMath::DivideCeil(7u, 1u) != 7u || FMath::DivideCeil(uint64(1) << 40, uint64(3)) != 366503875926)
		return __LINE__;
	F_ASSERT_STATIC(FMath::DivideCeil(11, 10) == 2);

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_TruncFrac
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_TruncFrac()
{
	// Trunc
	if (FMath::Trunc(3.7f) != 3.0f)
		return __LINE__;
	if (FMath::Trunc(-3.7f) != -3.0f)
		return __LINE__;
	if (FMath::Trunc(3.7) != 3.0)
		return __LINE__;

	// Frac
	if (FMath::Abs(FMath::Frac(3.7f) - 0.7f) > 0.0001f)
		return __LINE__;
	if (FMath::Abs(FMath::Frac(-3.7f) - (-0.7f)) > 0.0001f)
		return __LINE__;
	if (FMath::Abs(FMath::Frac(3.7) - 0.7) > 0.0001)
		return __LINE__;

	// FracReverse
	if (FMath::Abs(FMath::FracReverse(3.7f) - 0.3f) > 0.0001f)
		return __LINE__;
	if (FMath::Abs(FMath::FracReverse(0.25) - 0.75) > 0.0001)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_PowerOfTwo
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_PowerOfTwo()
{
	// IsPowerOfTwo
	if (!FMath::IsPowerOfTwo(1))
		return __LINE__;
	if (!FMath::IsPowerOfTwo(2))
		return __LINE__;
	if (!FMath::IsPowerOfTwo(4))
		return __LINE__;
	if (!FMath::IsPowerOfTwo(128))
		return __LINE__;
	if (FMath::IsPowerOfTwo(3))
		return __LINE__;
	if (FMath::IsPowerOfTwo(6))
		return __LINE__;
	if (FMath::IsPowerOfTwo(0))
		return __LINE__;

	// CeilPowerOfTwo
	if (FMath::CeilPowerOfTwo(5u) != 8u)
		return __LINE__;
	if (FMath::CeilPowerOfTwo(8u) != 8u)
		return __LINE__;
	if (FMath::CeilPowerOfTwo(9u) != 16u)
		return __LINE__;

	// FloorPowerOfTwo
	if (FMath::FloorPowerOfTwo(5u) != 4u)
		return __LINE__;
	if (FMath::FloorPowerOfTwo(8u) != 8u)
		return __LINE__;
	if (FMath::FloorPowerOfTwo(15u) != 8u)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_Comparison
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_Comparison()
{
	// IsAlmostZero
	if (!FMath::IsAlmostZero(0.0f))
		return __LINE__;
	if (!FMath::IsAlmostZero(FNumericLimits<float32>::GetEpsilon()))
		return __LINE__;
	if (FMath::IsAlmostZero(1.0f))
		return __LINE__;

	// IsAlmostEqual
	if (!FMath::IsAlmostEqual(1.0f, 1.0f))
		return __LINE__;
	if (!FMath::IsAlmostEqual(1.0f, 1.0f + FNumericLimits<float32>::GetEpsilon()))
		return __LINE__;
	if (FMath::IsAlmostEqual(1.0f, 2.0f))
		return __LINE__;

	// With Epsilon
	if (!FMath::IsAlmostEqual(1.0f, 1.1f, 0.2f))
		return __LINE__;
	if (FMath::IsAlmostEqual(1.0f, 1.3f, 0.2f))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_FloatingPointClassification
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static int TestFMath_FloatingPointClassification(T Infinity, T NaN)
{
	if (!FMath::IsFinite(T(-1)) || !FMath::IsFinite(T(0)) || !FMath::IsFinite(T(1)))
		return __LINE__;
	if (FMath::IsNaN(T(0)) || FMath::IsInf(T(0)))
		return __LINE__;

	if (FMath::IsFinite(Infinity) || !FMath::IsInf(Infinity) || FMath::IsNaN(Infinity))
		return __LINE__;
	if (FMath::IsFinite(-Infinity) || !FMath::IsInf(-Infinity) || FMath::IsNaN(-Infinity))
		return __LINE__;

	if (FMath::IsFinite(NaN) || FMath::IsInf(NaN) || !FMath::IsNaN(NaN))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Arithmetic Tests
// ----------------------------------------------------------------

// ----------------------------------------------------------------
// Function:	TestFMath_Arithmetic
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_Arithmetic()
{
	const float32 Epsilon = 0.0001f;

	// Exp
	if (FMath::Abs(FMath::Exp(1.0f) - 2.71828f) > 0.001f)
		return __LINE__;
	if (FMath::Abs(FMath::Exp(0.0) - 1.0) > 0.0001)
		return __LINE__;

	// Exp2
	if (FMath::Abs(FMath::Exp2(3.0f) - 8.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Exp2(4.0) - 16.0) > 0.0001)
		return __LINE__;

	// Pow
	if (FMath::Abs(FMath::Pow(2.0f, 3.0f) - 8.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Pow(3.0, 2.0) - 9.0) > 0.0001)
		return __LINE__;

	// Sqrt
	if (FMath::Abs(FMath::Sqrt(9.0f) - 3.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Sqrt(16.0) - 4.0) > 0.0001)
		return __LINE__;

	// SqrtRcp
	if (FMath::Abs(FMath::SqrtRcp(4.0f) - 0.5f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::SqrtRcp(9.0) - 0.333333) > 0.001)
		return __LINE__;

	// Log
	if (FMath::Abs(FMath::Log(FMath::Exp(2.0f)) - 2.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Log(FMath::Exp(3.0)) - 3.0) > 0.0001)
		return __LINE__;

	// Log2
	if (FMath::Abs(FMath::Log2(8.0f) - 3.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Log2(16.0) - 4.0) > 0.0001)
		return __LINE__;
	if (FMath::Log2(8u) != 3)
		return __LINE__;

	// Log10
	if (FMath::Abs(FMath::Log10(100.0f) - 2.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Log10(1000.0) - 3.0) > 0.0001)
		return __LINE__;
	if (FMath::Log10(100u) != 2)
		return __LINE__;

	// Modulo
	if (FMath::Abs(FMath::Modulo(7.5f, 2.0f) - 1.5f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Modulo(10.0, 3.0) - 1.0) > 0.0001)
		return __LINE__;

	// Rcp
	if (FMath::Abs(FMath::Rcp(4.0f) - 0.25f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Rcp(2.0) - 0.5) > 0.0001)
		return __LINE__;

	// Square
	if (FMath::Square(5) != 25)
		return __LINE__;
	if (FMath::Abs(FMath::Square(3.5f) - 12.25f) > Epsilon)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_Trigonometry
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_Trigonometry()
{
	const float32 Epsilon = 0.0001f;
	const float32 PI = FMath::Numbers<float32>::PI;
	const float32 PIHalf = FMath::Numbers<float32>::PI_HALF;

	// Sin
	if (FMath::Abs(FMath::Sin(0.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Sin(PIHalf) - 1.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Sin(PI)) > Epsilon)
		return __LINE__;

	// Cos
	if (FMath::Abs(FMath::Cos(0.0f) - 1.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Cos(PIHalf)) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Cos(PI) - (-1.0f)) > Epsilon)
		return __LINE__;

	// Tan
	if (FMath::Abs(FMath::Tan(0.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Tan(PI / 4.0f) - 1.0f) > Epsilon)
		return __LINE__;

	// Cot
	if (FMath::Abs(FMath::Cot(PIHalf) - 0.0f) > Epsilon)
		return __LINE__;

	// SinCos
	float32 SinVal, CosVal;
	FMath::SinCos(PIHalf, SinVal, CosVal);
	if (FMath::Abs(SinVal - 1.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(CosVal) > Epsilon)
		return __LINE__;

	float64 SinVal64, CosVal64;
	FMath::SinCos(FMath::Numbers<float64>::PI_HALF, SinVal64, CosVal64);
	if (FMath::Abs(SinVal64 - 1.0) > 0.0001)
		return __LINE__;
	if (FMath::Abs(CosVal64) > 0.0001)
		return __LINE__;

	// ASin
	if (FMath::Abs(FMath::ASin(0.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::ASin(1.0f) - PIHalf) > Epsilon)
		return __LINE__;

	// ACos
	if (FMath::Abs(FMath::ACos(1.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::ACos(0.0f) - PIHalf) > Epsilon)
		return __LINE__;

	// ATan
	if (FMath::Abs(FMath::ATan(0.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::ATan(1.0f) - PI / 4.0f) > Epsilon)
		return __LINE__;

	// ATan2
	if (FMath::Abs(FMath::ATan2(1.0f, 1.0f) - PI / 4.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::ATan2(0.0f, 1.0f) - PIHalf) > Epsilon)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_AngleConversion
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_AngleConversion()
{
	const float32 Epsilon = 0.0001f;

	// DegToRad
	if (FMath::Abs(FMath::DegToRad(0.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::DegToRad(180.0f) - FMath::Numbers<float32>::PI) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::DegToRad(90.0) - FMath::Numbers<float64>::PI_HALF) > 0.0001)
		return __LINE__;

	// RadToDeg
	if (FMath::Abs(FMath::RadToDeg(0.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::RadToDeg(FMath::Numbers<float32>::PI) - 180.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::RadToDeg(FMath::Numbers<float64>::PI_HALF) - 90.0) > 0.001)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_Interpolation
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_Interpolation()
{
	const float32 Epsilon = 0.0001f;

	// Lerp
	if (FMath::Abs(FMath::Lerp(0.0f, 10.0f, 0.0f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Lerp(0.0f, 10.0f, 1.0f) - 10.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Lerp(0.0f, 10.0f, 0.5f) - 5.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Lerp(5.0, 15.0, 0.25) - 7.5) > 0.0001)
		return __LINE__;

	// Step
	if (FMath::Step(5.0f, 3.0f) != 0.0f)
		return __LINE__;
	if (FMath::Step(5.0f, 5.0f) != 1.0f)
		return __LINE__;
	if (FMath::Step(5.0f, 7.0f) != 1.0f)
		return __LINE__;

	// SmoothStep
	if (FMath::Abs(FMath::SmoothStep(0.0f, 1.0f, -0.5f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::SmoothStep(0.0f, 1.0f, 1.5f) - 1.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::SmoothStep(0.0f, 1.0f, 0.5f) - 0.5f) > Epsilon)
		return __LINE__;
	const volatile float32 SmoothMid = FMath::SmoothStep(0.0f, 1.0f, 0.5f);
	if (SmoothMid < 0.4f || SmoothMid > 0.6f)
		return __LINE__;

	// SmootherStep
	if (FMath::Abs(FMath::SmootherStep(0.0f, 1.0f, -0.5f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::SmootherStep(0.0f, 1.0f, 1.5f) - 1.0f) > Epsilon)
		return __LINE__;
	const volatile float32 SmootherMid = FMath::SmootherStep(0.0f, 1.0f, 0.5f);
	if (SmootherMid < 0.4f || SmootherMid > 0.6f)
		return __LINE__;

	// SinStep
	if (FMath::Abs(FMath::SinStep(0.0f, 1.0f, -0.5f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::SinStep(0.0f, 1.0f, 1.5f) - 1.0f) > Epsilon)
		return __LINE__;
	const volatile float32 SinMid = FMath::SinStep(0.0f, 1.0f, 0.5f);
	if (SinMid < 0.6f || SinMid > 0.8f)
		return __LINE__;

	// EaseStep
	if (FMath::Abs(FMath::EaseStep(0.0f, 1.0f, -0.5f, 0.2f, 0.2f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::EaseStep(0.0f, 1.0f, 1.5f, 0.2f, 0.2f) - 1.0f) > Epsilon)
		return __LINE__;
	const volatile float32 EaseMid = FMath::EaseStep(0.0f, 1.0f, 0.5f, 0.2f, 0.2f);
	if (EaseMid < 0.3f || EaseMid > 0.7f)
		return __LINE__;

	// EaserStep
	if (FMath::Abs(FMath::EaserStep(0.0f, 1.0f, -0.5f, 0.2f, 0.2f) - 0.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::EaserStep(0.0f, 1.0f, 1.5f, 0.2f, 0.2f) - 1.0f) > Epsilon)
		return __LINE__;
	const volatile float32 EaserMid = FMath::EaserStep(0.0f, 1.0f, 0.5f, 0.2f, 0.2f);
	if (EaserMid < 0.3f || EaserMid > 0.7f)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestFMath_Constants
// Description:	N/A
// ----------------------------------------------------------------
static int TestFMath_Constants()
{
	const float32 Epsilon = 0.0001f;

	// PI
	if (FMath::Abs(FMath::Numbers<float32>::PI - 3.14159f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Numbers<float64>::PI - 3.14159265358979) > 0.0001)
		return __LINE__;

	// PI_TWO
	if (FMath::Abs(FMath::Numbers<float32>::PI_TWO - 6.28318f) > Epsilon)
		return __LINE__;

	// PI_HALF
	if (FMath::Abs(FMath::Numbers<float32>::PI_HALF - 1.5708f) > Epsilon)
		return __LINE__;

	// PI_RCP
	if (FMath::Abs(FMath::Numbers<float32>::PI_RCP - 0.31831f) > Epsilon)
		return __LINE__;

	// Verify relationships
	if (FMath::Abs(FMath::Numbers<float32>::PI_TWO - 2.0f * FMath::Numbers<float32>::PI) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Numbers<float32>::PI_HALF - 0.5f * FMath::Numbers<float32>::PI) > Epsilon)
		return __LINE__;
	if (FMath::Abs(FMath::Numbers<float32>::PI_RCP - 1.0f / FMath::Numbers<float32>::PI) > Epsilon)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FMath
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FMath()
{
	int Result = 0;

	Result = TestFMath_Abs();
	if (Result != 0)
		return Result;

	Result = TestFMath_Sign();
	if (Result != 0)
		return Result;

	Result = TestFMath_SignBit();
	if (Result != 0)
		return Result;

	Result = TestFMath_CopySign();
	if (Result != 0)
		return Result;

	Result = TestFMath_FloorCeilRound();
	if (Result != 0)
		return Result;

	Result = TestFMath_TruncFrac();
	if (Result != 0)
		return Result;

	Result = TestFMath_PowerOfTwo();
	if (Result != 0)
		return Result;

	Result = TestFMath_Comparison();
	if (Result != 0)
		return Result;

	Result = TestFMath_FloatingPointClassification(FNumericLimits<float32>::GetInf(), std::bit_cast<float32>(uint32{ 0x7FC00000 }));
	if (Result != 0)
		return Result;

	Result = TestFMath_FloatingPointClassification(FNumericLimits<float64>::GetInf(), std::bit_cast<float64>(uint64{ 0x7FF8000000000000 }));
	if (Result != 0)
		return Result;

	Result = TestFMath_Arithmetic();
	if (Result != 0)
		return Result;

	Result = TestFMath_Trigonometry();
	if (Result != 0)
		return Result;

	Result = TestFMath_AngleConversion();
	if (Result != 0)
		return Result;

	Result = TestFMath_Interpolation();
	if (Result != 0)
		return Result;

	Result = TestFMath_Constants();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FMath", nullptr, FUnitTest_FMath);
