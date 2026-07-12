// ----------------------------------------------------------------
// File: unittest_color.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/memorystream.h>
#include <framework/base/types/color.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FColor128fAlmostEqual
// Description:	Compare colors with an epsilon
// ----------------------------------------------------------------
static bool FColor128fAlmostEqual(const FColor128f& A, const FColor128f& B, fp32 Epsilon = 0.0001f)
{
	return FMath::Abs(A.GetRedF32() - B.GetRedF32()) <= Epsilon
		&& FMath::Abs(A.GetGreenF32() - B.GetGreenF32()) <= Epsilon
		&& FMath::Abs(A.GetBlueF32() - B.GetBlueF32()) <= Epsilon
		&& FMath::Abs(A.GetAlphaF32() - B.GetAlphaF32()) <= Epsilon;
}

// ----------------------------------------------------------------
// Function:	TestColor32_Constructors
// Description:	Test FColor32 construction
// ----------------------------------------------------------------
static int TestColor32_Constructors()
{
	const FColor32 Default;
	if (Default != FColor32(uint8(0), uint8(0), uint8(0), uint8(0)))
		return __LINE__;

	const FColor32 Grey(uint8(128));
	if (Grey != FColor32(uint8(128), uint8(128), uint8(128), uint8(128)))
		return __LINE__;

	const FColor32 Packed(0x12345678u);
	if (Packed != FColor32(uint8(0x12), uint8(0x34), uint8(0x56), uint8(0x78)))
		return __LINE__;

	const FColor32 Bytes(uint8(10), uint8(20), uint8(30), uint8(40));
	if (Bytes.GetRedI8() != 10 || Bytes.GetGreenI8() != 20 || Bytes.GetBlueI8() != 30 || Bytes.GetAlphaI8() != 40)
		return __LINE__;

	const FColor32 Ints(10, 20, 30, 40);
	if (Ints != Bytes)
		return __LINE__;

	const FColor32 Floats(0.0f, 0.5f, 1.0f, 0.25f);
	if (Floats != FColor32(uint8(0), uint8(127), uint8(255), uint8(63)))
		return __LINE__;

	const FColor32 FloatGrey(0.5f);
	if (FloatGrey != FColor32(uint8(127), uint8(127), uint8(127), uint8(127)))
		return __LINE__;

	const FColor32 Vec3(vec3(1.5f, -0.25f, 0.5f));
	if (Vec3 != FColor32(uint8(255), uint8(0), uint8(127), uint8(255)))
		return __LINE__;

	const FColor32 Vec4(vec4(1.5f, -0.25f, 0.5f, 1.0f));
	if (Vec4 != FColor32(uint8(255), uint8(0), uint8(127), uint8(255)))
		return __LINE__;

	const FColor32 IVec3(ivec3(1, 2, 3));
	if (IVec3 != FColor32(uint8(1), uint8(2), uint8(3), uint8(255)))
		return __LINE__;

	const FColor32 IVec4(ivec4(1, 2, 3, 4));
	if (IVec4 != FColor32(uint8(1), uint8(2), uint8(3), uint8(4)))
		return __LINE__;

	const FColor32 NewAlphaFloat(Bytes, 0.5f);
	if (NewAlphaFloat != FColor32(uint8(10), uint8(20), uint8(30), uint8(127)))
		return __LINE__;

	const FColor32 NewAlphaByte(Bytes, uint8(99));
	if (NewAlphaByte != FColor32(uint8(10), uint8(20), uint8(30), uint8(99)))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestColor128f_Constructors
// Description:	Test FColor128f construction
// ----------------------------------------------------------------
static int TestColor128f_Constructors()
{
	const fp32 Epsilon = 0.0001f;

	const FColor128f Default;
	if (Default != FColor128f(0.0f, 0.0f, 0.0f, 0.0f))
		return __LINE__;

	const FColor128f Grey(0.5f);
	if (Grey != FColor128f(0.5f, 0.5f, 0.5f, 0.5f))
		return __LINE__;

	const FColor128f Floats(0.1f, 0.2f, 0.3f, 0.4f);
	if (Floats.GetRedF32() != 0.1f || Floats.GetGreenF32() != 0.2f || Floats.GetBlueF32() != 0.3f || Floats.GetAlphaF32() != 0.4f)
		return __LINE__;

	const FColor128f Bytes(uint8(128), uint8(64), uint8(255), uint8(0));
	if (FMath::Abs(Bytes.GetRedF32() - 128.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(Bytes.GetGreenF32() - 64.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (Bytes.GetBlueF32() != 1.0f || Bytes.GetAlphaF32() != 0.0f)
		return __LINE__;

	const FColor128f Packed(0x8040FF00u);
	if (FMath::Abs(Packed.GetRedF32() - 128.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(Packed.GetGreenF32() - 64.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (Packed.GetBlueF32() != 1.0f || Packed.GetAlphaF32() != 0.0f)
		return __LINE__;

	const FColor128f Ints(128, 64, 255, 0);
	if (FMath::Abs(Ints.GetRedF32() - 128.0f / 255.0f) > Epsilon)
		return __LINE__;

	const FColor128f From32(FColor32(uint8(10), uint8(20), uint8(30), uint8(40)));
	if (FMath::Abs(From32.GetRedF32() - 10.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(From32.GetAlphaF32() - 40.0f / 255.0f) > Epsilon)
		return __LINE__;

	const FColor128f Vec3(vec3(0.1f, 0.2f, 0.3f));
	if (Vec3 != FColor128f(0.1f, 0.2f, 0.3f, 1.0f))
		return __LINE__;

	const FColor128f Vec4(vec4(0.1f, 0.2f, 0.3f, 0.4f));
	if (Vec4 != FColor128f(0.1f, 0.2f, 0.3f, 0.4f))
		return __LINE__;

	const FColor128f IVec3(ivec3(128, 64, 255));
	if (FMath::Abs(IVec3.GetRedF32() - 128.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (IVec3.GetAlphaF32() != 1.0f)
		return __LINE__;

	const FColor128f IVec4(ivec4(128, 64, 255, 0));
	if (FMath::Abs(IVec4.GetGreenF32() - 64.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (IVec4.GetAlphaF32() != 0.0f)
		return __LINE__;

	const FColor128f NewAlphaFloat(Vec4, 0.9f);
	if (NewAlphaFloat != FColor128f(0.1f, 0.2f, 0.3f, 0.9f))
		return __LINE__;

	const FColor128f NewAlphaByte(Vec4, uint32(128));
	if (FMath::Abs(NewAlphaByte.GetAlphaF32() - 128.0f / 255.0f) > Epsilon)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestColor_Conversions
// Description:	Test color conversion behavior
// ----------------------------------------------------------------
static int TestColor_Conversions()
{
	const fp32 Epsilon = 0.0001f;

	FColor32 Color32(uint8(0), uint8(127), uint8(128), uint8(255));
	if (Color32.GetRedF32() != 0.0f)
		return __LINE__;
	if (FMath::Abs(Color32.GetGreenF32() - 127.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(Color32.GetBlueF32() - 128.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (Color32.GetAlphaF32() != 1.0f)
		return __LINE__;

	Color32.SetRedF32(0.5f);
	Color32.SetGreenF32(0.25f);
	Color32.SetBlueF32(1.0f);
	Color32.SetAlphaF32(0.0f);
	if (Color32 != FColor32(uint8(127), uint8(63), uint8(255), uint8(0)))
		return __LINE__;

	const FColor128f Saturating128(-0.25f, 0.5f, 1.0f, 1.5f);
	const FColor32 Saturated(Saturating128);
	if (Saturated != FColor32(uint8(0), uint8(127), uint8(255), uint8(255)))
		return __LINE__;

	const FColor32 CastSaturated = Saturating128.operator FColor32();
	if (CastSaturated != Saturated)
		return __LINE__;

	const FColor128f Valid128(0.0f, 0.5f, 1.0f, 0.25f);
	if (Valid128.GetRedI8() != 0 || Valid128.GetGreenI8() != 127 || Valid128.GetBlueI8() != 255 || Valid128.GetAlphaI8() != 63)
		return __LINE__;

	const vec4 V4 = Color32;
	if (FMath::Abs(V4.x - 127.0f / 255.0f) > Epsilon)
		return __LINE__;
	if (FMath::Abs(V4.y - 63.0f / 255.0f) > Epsilon || V4.z != 1.0f || V4.w != 0.0f)
		return __LINE__;

	const vec3 V3 = Valid128;
	if (V3.x != 0.0f || V3.y != 0.5f || V3.z != 1.0f)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestColor_Packing
// Description:	Test packed integer conversion
// ----------------------------------------------------------------
static int TestColor_Packing()
{
	const FColor32 Color32(uint8(0x12), uint8(0x34), uint8(0x56), uint8(0x78));
	if (Color32.GetRGBA32() != 0x12345678u)
		return __LINE__;
	if (Color32.GetBGRA32() != 0x56341278u)
		return __LINE__;
	if (Color32.GetARGB32() != 0x78123456u)
		return __LINE__;
	if (Color32.GetABGR32() != 0x78563412u)
		return __LINE__;

	const FColor128f Color128(0x12345678u);
	if (Color128.GetRGBA32() != 0x12345678u)
		return __LINE__;
	if (Color128.GetBGRA32() != 0x56341278u)
		return __LINE__;
	if (Color128.GetARGB32() != 0x78123456u)
		return __LINE__;
	if (Color128.GetABGR32() != 0x78563412u)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestColor_SettersAndConstants
// Description:	Test setters and constants
// ----------------------------------------------------------------
static int TestColor_SettersAndConstants()
{
	FColor32 Color32;
	Color32.SetWhite();
	if (Color32 != FColor32(uint8(255), uint8(255), uint8(255), uint8(255)))
		return __LINE__;
	Color32.SetBlack();
	if (Color32 != FColor32(uint8(0), uint8(0), uint8(0), uint8(255)))
		return __LINE__;
	Color32.SetRedI8(1);
	Color32.SetGreenI8(2);
	Color32.SetBlueI8(3);
	Color32.SetAlphaI8(4);
	if (Color32 != FColor32(uint8(1), uint8(2), uint8(3), uint8(4)))
		return __LINE__;

	FColor128f Color128;
	Color128.SetWhite();
	if (Color128 != FColor128f(1.0f, 1.0f, 1.0f, 1.0f))
		return __LINE__;
	Color128.SetBlack();
	if (Color128 != FColor128f(0.0f, 0.0f, 0.0f, 0.0f))
		return __LINE__;
	Color128.SetRedF32(0.1f);
	Color128.SetGreenF32(0.2f);
	Color128.SetBlueF32(0.3f);
	Color128.SetAlphaF32(0.4f);
	if (Color128 != FColor128f(0.1f, 0.2f, 0.3f, 0.4f))
		return __LINE__;

	if (F_COLOR_BLACK != FColor32(uint8(0), uint8(0), uint8(0), uint8(255)))
		return __LINE__;
	if (F_COLOR_GREY != FColor32(uint8(128), uint8(128), uint8(128), uint8(255)))
		return __LINE__;
	if (F_COLOR_WHITE != FColor32(uint8(255), uint8(255), uint8(255), uint8(255)))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestColor_Operators
// Description:	Test color operators
// ----------------------------------------------------------------
static int TestColor_Operators()
{
	const FColor32 A(uint8(250), uint8(100), uint8(50), uint8(255));
	const FColor32 B(uint8(10), uint8(200), uint8(100), uint8(128));
	if (A + B != FColor32(uint8(255), uint8(255), uint8(150), uint8(255)))
		return __LINE__;
	if (A - B != FColor32(uint8(240), uint8(0), uint8(0), uint8(127)))
		return __LINE__;
	if (FColor32(uint8(128), uint8(64), uint8(255), uint8(0)) * FColor32(uint8(128), uint8(128), uint8(128), uint8(255)) != FColor32(uint8(64), uint8(32), uint8(128), uint8(0)))
		return __LINE__;
	if (A == B || !(A != B))
		return __LINE__;

	FColor32 C(uint8(0), uint8(10), uint8(20), uint8(30));
	C += FColor32(uint8(10), uint8(10), uint8(10), uint8(10));
	if (C != FColor32(uint8(10), uint8(20), uint8(30), uint8(40)))
		return __LINE__;
	C -= FColor32(uint8(5), uint8(10), uint8(15), uint8(20));
	if (C != FColor32(uint8(5), uint8(10), uint8(15), uint8(20)))
		return __LINE__;
	C *= FColor32(uint8(255), uint8(128), uint8(0), uint8(255));
	if (C != FColor32(uint8(5), uint8(5), uint8(0), uint8(20)))
		return __LINE__;

	const FColor128f D(0.1f, 0.2f, 0.3f, 0.4f);
	const FColor128f E(0.5f, 0.4f, 0.3f, 0.2f);
	if (!FColor128fAlmostEqual(D + E, FColor128f(0.6f, 0.6f, 0.6f, 0.6f)))
		return __LINE__;
	if (!FColor128fAlmostEqual(E - D, FColor128f(0.4f, 0.2f, 0.0f, -0.2f)))
		return __LINE__;
	if (!FColor128fAlmostEqual(D * E, FColor128f(0.05f, 0.08f, 0.09f, 0.08f)))
		return __LINE__;
	if (!FColor128fAlmostEqual(D * 2.0f, FColor128f(0.2f, 0.4f, 0.6f, 0.8f)))
		return __LINE__;
	if (!FColor128fAlmostEqual(D / 2.0f, FColor128f(0.05f, 0.1f, 0.15f, 0.2f)))
		return __LINE__;

	FColor128f F(1.0f, 2.0f, 3.0f, 4.0f);
	F *= 2.0f;
	if (F != FColor128f(2.0f, 4.0f, 6.0f, 8.0f))
		return __LINE__;
	F /= 2.0f;
	if (F != FColor128f(1.0f, 2.0f, 3.0f, 4.0f))
		return __LINE__;
	F *= FColor128f(1.0f, 0.5f, 0.25f, 0.125f);
	if (!FColor128fAlmostEqual(F, FColor128f(1.0f, 1.0f, 0.75f, 0.5f)))
		return __LINE__;
	F += FColor128f(1.0f, 1.0f, 1.0f, 1.0f);
	if (!FColor128fAlmostEqual(F, FColor128f(2.0f, 2.0f, 1.75f, 1.5f)))
		return __LINE__;
	F -= FColor128f(1.0f, 1.0f, 0.75f, 0.5f);
	if (!FColor128fAlmostEqual(F, FColor128f(1.0f, 1.0f, 1.0f, 1.0f)))
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestColor_Methods
// Description:	Test utility methods
// ----------------------------------------------------------------
static int TestColor_Methods()
{
	const fp32 Epsilon = 0.0001f;

	FColor32 Lerp(uint8(0), uint8(10), uint8(20), uint8(30));
	Lerp.LerpTo(FColor32(uint8(255), uint8(110), uint8(120), uint8(130)), 0.5f);
	if (Lerp != FColor32(uint8(128), uint8(60), uint8(70), uint8(80)))
		return __LINE__;

	FColor128f Saturate(-1.0f, 0.25f, 1.5f, 2.0f);
	Saturate.Saturate();
	if (Saturate != FColor128f(0.0f, 0.25f, 1.0f, 1.0f))
		return __LINE__;

	const FColor128f Original(-1.0f, 0.25f, 1.5f, 2.0f);
	const FColor128f Saturated = Original.GetSaturated();
	if (Saturated != FColor128f(0.0f, 0.25f, 1.0f, 1.0f))
		return __LINE__;
	if (Original != FColor128f(-1.0f, 0.25f, 1.5f, 2.0f))
		return __LINE__;

	FColor128f Gamma(0.25f, 1.0f, 0.0f, 0.81f);
	Gamma.GammaCorrection(0.5f);
	if (FMath::Abs(Gamma.GetRedF32() - 0.5f) > Epsilon)
		return __LINE__;
	if (Gamma.GetGreenF32() != 1.0f || Gamma.GetBlueF32() != 0.0f)
		return __LINE__;
	if (FMath::Abs(Gamma.GetAlphaF32() - 0.9f) > Epsilon)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestColor_Serialization
// Description:	Test serialization round trips
// ----------------------------------------------------------------
static int TestColor_Serialization()
{
	const FColor32 Color32(uint8(1), uint8(2), uint8(3), uint8(4));
	FMemoryWriter Writer32;
	Writer32 << Color32;

	FMemoryReader Reader32(Writer32, "");
	FColor32 Color32Result;
	Reader32 >> Color32Result;
	if (Color32Result != Color32)
		return __LINE__;

	const FColor128f Color128(0.1f, 0.2f, 0.3f, 0.4f);
	FMemoryWriter Writer128;
	Writer128 << Color128;

	FMemoryReader Reader128(Writer128, "");
	FColor128f Color128Result;
	Reader128 >> Color128Result;
	if (Color128Result != Color128)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_Color
// Description:	Main color unit test runner
// ----------------------------------------------------------------
static int FUnitTest_Color()
{
	int Result = 0;

	Result = TestColor32_Constructors();
	if (Result != 0)
		return Result;

	Result = TestColor128f_Constructors();
	if (Result != 0)
		return Result;

	Result = TestColor_Conversions();
	if (Result != 0)
		return Result;

	Result = TestColor_Packing();
	if (Result != 0)
		return Result;

	Result = TestColor_SettersAndConstants();
	if (Result != 0)
		return Result;

	Result = TestColor_Operators();
	if (Result != 0)
		return Result;

	Result = TestColor_Methods();
	if (Result != 0)
		return Result;

	Result = TestColor_Serialization();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FColor", nullptr, FUnitTest_Color);
