// ----------------------------------------------------------------
// File: bitmaptools.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/container/stringtools.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/cpu/v128.h>
#include <framework/base/math/math.h>
#include <framework/base/memory/memory.h>
#include <framework/base/types/color.h>
#include "bitmaptools.h"

constexpr int MAX_COLOR_LOOKUP_SIZE = 64;

// ----------------------------------------------------------------
// Struct:		FResampleWeight
// Description:	Single weighted source sample
// ----------------------------------------------------------------
struct FResampleWeight
{
	int iSample;
	float32 Weight;
};

// ----------------------------------------------------------------
// Struct:		FColorAdjustment
// Description:	Hue, saturation and tint adjustment
// ----------------------------------------------------------------
struct FColorAdjustment
{
	vec4 TintHSL;
	float32 Hue;
	float32 Saturation;
	float32 TintStrength;
};

// ----------------------------------------------------------------
// Function:	RGBToHSL
// Description:	Converts normalized sRGB to hue, saturation and lightness
// ----------------------------------------------------------------
static F_INLINE vec4 RGBToHSL(v128 Color)
{
	const vec4 RGB(Color);
	const float32 Low = FMin3(RGB.x, RGB.y, RGB.z);
	const float32 High = FMax3(RGB.x, RGB.y, RGB.z);
	const float32 Lightness = 0.5f * (High + Low);
	const float32 Chroma = High - Low;
	if (Chroma == 0.0f)
		return vec4(0.0f, 0.0f, Lightness, 0.0f);

	float32 Sector;
	if (High == RGB.x)
		Sector = (RGB.y - RGB.z) / Chroma;
	else if (High == RGB.y)
		Sector = (RGB.z - RGB.x) / Chroma + 2.0f;
	else
		Sector = (RGB.x - RGB.y) / Chroma + 4.0f;

	const float32 Hue = Sector / 6.0f;
	const float32 Saturation = Chroma / FMin(High + Low, 2.0f - High - Low);
	return vec4(Hue - FMath::Floor(Hue), Saturation, Lightness, 0.0f);
}

// ----------------------------------------------------------------
// Function:	HSLToRGB
// Description:	Converts hue, saturation and lightness to normalized sRGB
// ----------------------------------------------------------------
static F_INLINE v128 HSLToRGB(const vec4& HSL)
{
	const float32 Chroma = (1.0f - FMath::Abs(2.0f * HSL.z - 1.0f)) * HSL.y;
	const v128 Offsets = v128::Load(0.0f, 2.0f / 3.0f, 1.0f / 3.0f, 0.0f);
	const v128 Phase = v128::Add(v128::Scalar(HSL.x), Offsets);
	const v128 Fraction = v128::Sub(Phase, v128::Floor(Phase));
	const v128 Peaks = v128::Abs(v128::Sub(v128::Mul(v128::Scalar(6.0f), Fraction), v128::Scalar(3.0f)));
	const v128 Ramp = v128::Clamp(v128::Sub(Peaks, v128::Scalar(1.0f)), v128::Zero(), v128::Scalar(1.0f));
	const v128 Offset = v128::Mul(v128::Scalar(Chroma), v128::Sub(Ramp, v128::Scalar(0.5f)));

	return v128::Add(v128::Scalar(HSL.z), Offset);
}

// ----------------------------------------------------------------
// Function:	ApplyColorAdjustment
// Description:	Applies the adjustment to one normalized sRGB color
// ----------------------------------------------------------------
static F_INLINE v128 ApplyColorAdjustment(const FColorAdjustment& Adjustment, v128 Color)
{
	vec4 HSL = RGBToHSL(Color);
	HSL.x += Adjustment.Hue;
	HSL.y = FClamp01(HSL.y * Adjustment.Saturation);

	const v128 Adjusted = HSLToRGB(HSL);
	const v128 Tinted = HSLToRGB(vec4(Adjustment.TintHSL.x, Adjustment.TintHSL.y, HSL.z, 0.0f));
	const v128 Blend = v128::Mul(v128::Scalar(Adjustment.TintStrength), v128::Sub(Tinted, Adjusted));
	return v128::Add(Adjusted, Blend);
}

// ----------------------------------------------------------------
// Function:	ApplyColorAdjustment
// Description:	Samples the lookup table for one normalized sRGB color
// ----------------------------------------------------------------
static F_INLINE v128 ApplyColorAdjustment(const FBitmapTools::LColorLookupTable& Table, v128 Color)
{
	return Table.Sample(Color);
}

// ----------------------------------------------------------------
// Function:	TransformSRGBPixels
// Description:	Transforms RGB pixels in place and preserves alpha
// ----------------------------------------------------------------
template <typename TTransform>
static void TransformSRGBPixels(FBitmap& rBitmap, const TTransform& Transform, float32 RoundingBias)
{
	F_ASSERT(rBitmap.GetFormat() == FBitmap::FMT_RGB8_SRGB || rBitmap.GetFormat() == FBitmap::FMT_RGBA8_SRGB);

	const int BytesPerPixel = rBitmap.GetBytesPerPixel();

	for (int y = 0; y < rBitmap.GetHeight(); y++)
	{
		uint8* pPixel = static_cast<uint8*>(rBitmap.GetDataPtr()) + y * rBitmap.GetPitch();

		for (int x = 0; x < rBitmap.GetWidth(); x++, pPixel += BytesPerPixel)
		{
			const v128 Channels = BytesPerPixel == 4 ? v128::Load_u8_f32(pPixel) : v128::Load(float32(pPixel[0]), float32(pPixel[1]), float32(pPixel[2]), 0.0f);
			const v128 Color = v128::Mul(Channels, v128::Scalar(1.0f / 255.0f));
			const v128 Result = ApplyColorAdjustment(Transform, Color);
			const v128 Clamped = v128::Clamp(Result, v128::Zero(), v128::Scalar(1.0f));
			const v128 Bytes = v128::Add(v128::Mul(Clamped, v128::Scalar(255.0f)), v128::Scalar(RoundingBias));
			const uint32 Packed = v128::Pack_uint8(Bytes);

			pPixel[0] = uint8(Packed);
			pPixel[1] = uint8(Packed >> 8);
			pPixel[2] = uint8(Packed >> 16);
		}
	}
}

// ----------------------------------------------------------------
// Function:	IsFilterSupportedFormat
// Description:	N/A
// ----------------------------------------------------------------
static bool IsFilterSupportedFormat(FBitmap::LFormat Format)
{
	return Format != FBitmap::FMT_PALETTE8_SRGB && Format != FBitmap::FMT_UNASSIGNED;
}

// ----------------------------------------------------------------
// Function:	GetWorkingFormat
// Description:	Returns the floating-point format used while filtering
// ----------------------------------------------------------------
static FBitmap::LFormat GetWorkingFormat(FBitmap::LFormat Format)
{
	switch (Format)
	{
		case FBitmap::FMT_R8_LINEAR:
		case FBitmap::FMT_R32F_LINEAR:
			return FBitmap::FMT_R32F_LINEAR;
		case FBitmap::FMT_RGB8_LINEAR:
		case FBitmap::FMT_RGB8_SRGB:
		case FBitmap::FMT_RGB32F_LINEAR:
			return FBitmap::FMT_RGB32F_LINEAR;
		case FBitmap::FMT_RGBA8_LINEAR:
		case FBitmap::FMT_RGBA8_SRGB:
		case FBitmap::FMT_RGBA32F_LINEAR:
			return FBitmap::FMT_RGBA32F_LINEAR;
		default:
			return FBitmap::FMT_UNASSIGNED;
	}
}

// ----------------------------------------------------------------
// Function:	ReadFilterPixel
// Description:	Reads a pixel in exact linear color space
// ----------------------------------------------------------------
static FColor128Linear ReadFilterPixel(const FBitmap& Bitmap, int x, int y)
{
	if (FBitmap::IsSRGBFormat(Bitmap.GetFormat()))
		return FColorTransfer::ToLinear(Bitmap.GetPixel(x, y));

	return Bitmap.GetPixel<FColor128Linear>(x, y);
}

// ----------------------------------------------------------------
// Function:	WriteFilterPixel
// Description:	Writes a linear filter result using the destination color space
// ----------------------------------------------------------------
static void WriteFilterPixel(FBitmap& rBitmap, int x, int y, const FColor128Linear& Color)
{
	if (FBitmap::IsSRGBFormat(rBitmap.GetFormat()))
		rBitmap.SetPixel(x, y, FColorTransfer::ToSRGB8(Color));
	else
		rBitmap.SetPixel(x, y, Color);
}

// ----------------------------------------------------------------
// Function:	Sinc
// Description:	Normalized sinc with Sinc(0) equal to 1
// ----------------------------------------------------------------
static float32 Sinc(float32 x)
{
	if (FMath::Abs(x) < 1e-6f)
		return 1.0f;

	const float32 PiX = FMath::Numbers<float32>::PI * x;
	return FMath::Sin(PiX) / PiX;
}

// ----------------------------------------------------------------
// Function:	BesselI0
// Description:	Zeroth-order modified Bessel approximation
// ----------------------------------------------------------------
static float32 BesselI0(float32 x)
{
	const float32 Ax = FMath::Abs(x);

	if (Ax < 3.75f)
	{
		const float32 t = Ax / 3.75f;
		const float32 t2 = t * t;
		return 1.0f + t2*(3.5156229f + t2*(3.0899424f + t2*(1.2067492f + t2*(0.2659732f + t2*(0.0360768f + t2*0.0045813f)))));
	}

	const float32 t = 3.75f / Ax;
	const float32 Poly = 0.39894228f + t*(0.01328592f + t*(0.00225319f + t*(-0.00157565f + t*(0.00916281f + t*(-0.02057706f + t*(0.02635537f + t*(-0.01647633f + t*0.00392377f)))))));
	return (FMath::Exp(Ax) / FMath::Sqrt(Ax)) * Poly;
}

// ----------------------------------------------------------------
// Function:	KaiserWindow
// Description:	Kaiser window
// ----------------------------------------------------------------
static float32 KaiserWindow(float32 x, float32 Radius, float32 Alpha, float32 InvBesselAlpha)
{
	const float32 t = x / Radius;

	if (t <= -1.0f || t >= 1.0f)
		return 0.0f;

	return BesselI0(Alpha * FMath::Sqrt(1.0f - t*t)) * InvBesselAlpha;
}

// ----------------------------------------------------------------
// Function:	AddWeight
// Description:	Adds or merges a source sample weight
// ----------------------------------------------------------------
static void AddWeight(FArray<FResampleWeight>& rWeights, int iSample, float32 Weight)
{
	if (Weight == 0.0f)
		return;

	for (int i = 0; i < rWeights.GetNum(); i++)
	{
		if (rWeights[i].iSample == iSample)
		{
			rWeights[i].Weight += Weight;
			return;
		}
	}

	FResampleWeight NewWeight;
	NewWeight.iSample = iSample;
	NewWeight.Weight = Weight;
	rWeights.PushBack(NewWeight);
}

// ----------------------------------------------------------------
// Function:	BuildResampleWeights
// Description:	Builds normalized weights for one destination coordinate
// ----------------------------------------------------------------
static void BuildResampleWeights(FArray<FResampleWeight>& rWeights, int SrcSize, int DstSize, int iDst, FBitmapTools::LMipFilter Filter, float32 KaiserAlpha, float32 InvBesselAlpha)
{
	rWeights.Clear();

	const float32 Scale = float32(SrcSize) / float32(DstSize);
	const float32 Center = (float32(iDst) + 0.5f) * Scale - 0.5f;
	const float32 Radius = Filter == FBitmapTools::LMipFilter::TRIANGLE ? FMax(1.0f, Scale) : FMax(1.0f, Scale * 3.0f);
	const int iMin = int(FMath::Floor(Center - Radius));
	const int iMax = int(FMath::Ceil(Center + Radius));

	float32 Sum = 0.0f;
	for (int i = iMin; i <= iMax; i++)
	{
		const float32 d = float32(i) - Center;
		float32 Weight = 0.0f;

		if (Filter == FBitmapTools::LMipFilter::TRIANGLE)
			Weight = FMax(0.0f, 1.0f - FMath::Abs(d) / Radius);
		else
			Weight = Sinc(d / Scale) * KaiserWindow(d, Radius, KaiserAlpha, InvBesselAlpha);

		const int iSample = FClamp(i, 0, SrcSize - 1);
		AddWeight(rWeights, iSample, Weight);
		Sum += Weight;
	}

	if (Sum != 0.0f)
	{
		const float32 InvSum = 1.0f / Sum;
		for (int i = 0; i < rWeights.GetNum(); i++)
			rWeights[i].Weight *= InvSum;
	}
}

// ----------------------------------------------------------------
// Function:	GenerateMipmapBox
// Description:	Generates mipmap using area box filtering
// ----------------------------------------------------------------
static void GenerateMipmapBox(const FBitmap& Src, FBitmap& rDest, int DstWidth, int DstHeight)
{
	const int SrcWidth = Src.GetWidth();
	const int SrcHeight = Src.GetHeight();

	for (int y = 0; y < DstHeight; y++)
	{
		const int y0 = y * SrcHeight / DstHeight;
		const int y1 = FMax(y0 + 1, (y + 1) * SrcHeight / DstHeight);

		for (int x = 0; x < DstWidth; x++)
		{
			const int x0 = x * SrcWidth / DstWidth;
			const int x1 = FMax(x0 + 1, (x + 1) * SrcWidth / DstWidth);
			FColor128Linear Sum(0.0f);
			int nSamples = 0;

			for (int sy = y0; sy < y1; sy++)
			{
				for (int sx = x0; sx < x1; sx++)
				{
					Sum += ReadFilterPixel(Src, sx, sy);
					nSamples++;
				}
			}

			WriteFilterPixel(rDest, x, y, Sum / float32(nSamples));
		}
	}
}

// ----------------------------------------------------------------
// Function:	GenerateMipmapWeighted
// Description:	Generates mipmap using separable weighted filtering
// ----------------------------------------------------------------
static void GenerateMipmapWeighted(const FBitmap& Src, FBitmap& rDest, int DstWidth, int DstHeight, FBitmapTools::LMipFilter Filter)
{
	const int SrcWidth = Src.GetWidth();
	const int SrcHeight = Src.GetHeight();
	const float32 KaiserAlpha = 4.0f;
	const float32 InvBesselAlpha = Filter == FBitmapTools::LMipFilter::KAISER ? 1.0f / BesselI0(KaiserAlpha) : 0.0f;
	FArray<FArray<FResampleWeight>> XWeights;
	FArray<FArray<FResampleWeight>> YWeights;

	XWeights.SetNum(DstWidth);
	YWeights.SetNum(DstHeight);

	for (int x = 0; x < DstWidth; x++)
		BuildResampleWeights(XWeights[x], SrcWidth, DstWidth, x, Filter, KaiserAlpha, InvBesselAlpha);

	for (int y = 0; y < DstHeight; y++)
		BuildResampleWeights(YWeights[y], SrcHeight, DstHeight, y, Filter, KaiserAlpha, InvBesselAlpha);

	for (int y = 0; y < DstHeight; y++)
	{
		for (int x = 0; x < DstWidth; x++)
		{
			const FArray<FResampleWeight>& WeightsX = XWeights[x];
			const FArray<FResampleWeight>& WeightsY = YWeights[y];
			FColor128Linear Sum(0.0f);

			for (int iy = 0; iy < WeightsY.GetNum(); iy++)
			{
				for (int ix = 0; ix < WeightsX.GetNum(); ix++)
				{
					const float32 Weight = WeightsX[ix].Weight * WeightsY[iy].Weight;
					Sum += ReadFilterPixel(Src, WeightsX[ix].iSample, WeightsY[iy].iSample) * Weight;
				}
			}

			WriteFilterPixel(rDest, x, y, Sum);
		}
	}
}

// ----------------------------------------------------------------
// Function:	GetHeightSample
// Description:	Reads the red channel as a byte-scale height
// ----------------------------------------------------------------
static float32 GetHeightSample(const FBitmap& Bitmap, int x, int y)
{
	F_ASSERT(FBitmap::IsLinearFormat(Bitmap.GetFormat()));

	return Bitmap.GetPixel<FColor128Linear>(x, y).GetRedF32() * 255.0f;
}

// ----------------------------------------------------------------
// Function:	WriteNormal
// Description:	Writes an encoded normal map pixel
// ----------------------------------------------------------------
static void WriteNormal(FBitmap& rDest, int x, int y, float32 gx, float32 gy, float32 Slope)
{
	vec3 Normal(gx, gy, Slope);
	Normal = vec3::Normalize(Normal);
	Normal += vec3(1.0f);
	Normal *= 0.5f;

	rDest.SetPixel(x, y, FColor32Linear(Normal[0], Normal[1], Normal[2], 0.0f));
}

// ----------------------------------------------------------------
// Function:	AddAlphaOutlineImpl
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
static void AddAlphaOutlineImpl(FBitmap& rBitmap, const T& Color, int Thickness)
{
	if (Thickness <= 0)
		return;

	const int Width = rBitmap.GetWidth();
	const int Height = rBitmap.GetHeight();

	FArray<uint8> Alpha;
	Alpha.SetNum(Width * Height);

	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
		{
			if constexpr (std::is_same_v<T, FColor32>)
				Alpha[y * Width + x] = rBitmap.GetPixel(x, y).GetAlphaI8();
			else
				Alpha[y * Width + x] = rBitmap.GetPixel<FColor32Linear>(x, y).GetAlphaI8();
		}
	}

	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
		{
			if (Alpha[y * Width + x] != 0)
				continue;

			const int x0 = FMax(0, x - Thickness);
			const int x1 = FMin(Width - 1, x + Thickness);
			const int y0 = FMax(0, y - Thickness);
			const int y1 = FMin(Height - 1, y + Thickness);
			bool bOutline = false;

			for (int sy = y0; sy <= y1 && !bOutline; sy++)
			{
				for (int sx = x0; sx <= x1; sx++)
				{
					if (Alpha[sy * Width + sx] != 0)
					{
						bOutline = true;
						break;
					}
				}
			}

			if (bOutline)
				rBitmap.SetPixel(x, y, Color);
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	LFilter
// Description:	N/A
// ----------------------------------------------------------------
FBitmapTools::LFilter::LFilter()
{
	FMemory::Zero(m_pKernel, sizeof(m_pKernel));

	m_Scale = 1.0f;
	m_Offset = 0.0f;
	m_bRepeat = true;
}

// ----------------------------------------------------------------
// Function:	Read
// Description:	Reads a normalized 3D .cube lookup table
// ----------------------------------------------------------------
bool FBitmapTools::LColorLookupTable::Read(FReader& rReader)
{
	if (rReader.GetSize() > 16 * 1024 * 1024)
		return false;

	FString Line;
	int Size = 0;
	int Count = 0;
	FArray<v128> Colors;
	while (FStreamUtil::ReadLine(rReader, Line))
	{
		const char* pText = FStringTools::SkipWhitespace(Line.GetPtr());
		if (*pText == '\0' || *pText == '#')
			continue;

		if (FStringTools::Compare(pText, "TITLE ", 6) == 0 && Colors.IsEmpty())
			continue;

		if (FStringTools::Compare(pText, "LUT_3D_SIZE ", 12) == 0)
		{
			const char* pEnd;
			if (Size != 0 || !FStringTools::ParseInt32Prefix(pText + 12, Size, pEnd) ||
				Size < 2 || Size > MAX_COLOR_LOOKUP_SIZE)
				return false;
			pEnd = FStringTools::SkipWhitespace(pEnd);
			if (*pEnd != '\0' && *pEnd != '#')
				return false;
			Count = Size * Size * Size;
			Colors.Reserve(Count);
			continue;
		}

		// Lookup tables use the unit sRGB domain
		const bool bMin = FStringTools::Compare(pText, "DOMAIN_MIN ", 11) == 0;
		const bool bMax = FStringTools::Compare(pText, "DOMAIN_MAX ", 11) == 0;
		if (bMin || bMax)
		{
			if (!Colors.IsEmpty())
				return false;
			pText += 11;
		}

		vec4 Value;
		for (int i = 0; i < 3; i++)
		{
			if (!FStringTools::ParseFloat32Prefix(pText, Value[i], pText) ||
				Value[i] < 0.0f || Value[i] > 1.0f)
				return false;
		}
		pText = FStringTools::SkipWhitespace(pText);
		if (*pText != '\0' && *pText != '#')
			return false;

		if (bMin || bMax)
		{
			const float32 Boundary = bMin ? 0.0f : 1.0f;
			if (Value != vec4(Boundary, Boundary, Boundary, 0.0f))
				return false;
		}
		else
		{
			if (Colors.GetNum() >= Count)
				return false;
			Colors.PushBack(v128::Load(Value.x, Value.y, Value.z, 0.0f));
		}
	}

	if (Count == 0 || Colors.GetNum() != Count)
		return false;

	m_Size = Size;
	m_Colors = FMove(Colors);

	return true;
}

// ----------------------------------------------------------------
// Function:	Sample
// Description:	Interpolates a color from the lookup table
// ----------------------------------------------------------------
v128 FBitmapTools::LColorLookupTable::Sample(v128 Color) const
{
	const int Last = m_Size - 1;
	const v128 Coords = v128::Mul(Color, v128::Scalar(float32(Last)));
	const v128 Position = v128::Cast_i32(Coords);
	alignas(16) int32 aPosition[4];
	alignas(16) float32 aFraction[4];
	v128::Store_i32(Position, aPosition);
	v128::Store(v128::Sub(Coords, v128::Cast_f32(Position)), aFraction);

	// Tetrahedral interpolation visits vertices in descending fractional coordinate order
	int aAxes[] = { 0, 1, 2 };
	if (aFraction[aAxes[0]] < aFraction[aAxes[1]])
		FSwap(aAxes[0], aAxes[1]);
	if (aFraction[aAxes[1]] < aFraction[aAxes[2]])
		FSwap(aAxes[1], aAxes[2]);
	if (aFraction[aAxes[0]] < aFraction[aAxes[1]])
		FSwap(aAxes[0], aAxes[1]);

	const int aStrides[] = { 1, m_Size, m_Size * m_Size };
	int iColor = (aPosition[2] * m_Size + aPosition[1]) * m_Size + aPosition[0];
	float32 Previous = 1.0f;
	v128 Result = v128::Zero();
	for (int Axis : aAxes)
	{
		const v128 Weight = v128::Scalar(Previous - aFraction[Axis]);
		Result = v128::Add(Result, v128::Mul(m_Colors[iColor], Weight));
		Previous = aFraction[Axis];
		if (aPosition[Axis] < Last)
			iColor += aStrides[Axis];
	}

	return v128::Add(Result, v128::Mul(m_Colors[iColor], v128::Scalar(Previous)));
}

// ----------------------------------------------------------------
// Function:	GenerateMipmapChain
// Description:	Generates mip levels 1 through 1x1 using unquantized linear intermediates
// ----------------------------------------------------------------
bool FBitmapTools::GenerateMipmapChain(const FBitmap& Src, FArray<FBitmap>& rMips, LMipFilter Filter)
{
	F_ASSERT(Src.IsValid());
	rMips.Clear();

	if (!Src.IsValid() || !IsFilterSupportedFormat(Src.GetFormat()) || GetWorkingFormat(Src.GetFormat()) == FBitmap::FMT_UNASSIGNED)
	{
		F_ASSERT_MSG(false, "Bitmap format does not support mipmap filtering");
		return false;
	}
	if (Filter != LMipFilter::BOX && Filter != LMipFilter::TRIANGLE && Filter != LMipFilter::KAISER)
		return false;

	if (Src.GetWidth() <= 1 && Src.GetHeight() <= 1)
		return true;

	const FBitmap::LFormat WorkingFormat = GetWorkingFormat(Src.GetFormat());
	FBitmap Current;
	if (Filter == LMipFilter::BOX)
	{
		const int Width = FMax(1, Src.GetWidth() >> 1);
		const int Height = FMax(1, Src.GetHeight() >> 1);
		if (!Current.Create(WorkingFormat, Width, Height))
			return false;
		GenerateMipmapBox(Src, Current, Width, Height);
	}
	else
	{
		if (!Src.Convert(WorkingFormat, Current))
			return false;

		FBitmap FirstMip;
		const int Width = FMax(1, Current.GetWidth() >> 1);
		const int Height = FMax(1, Current.GetHeight() >> 1);
		if (!FirstMip.Create(WorkingFormat, Width, Height))
			return false;
		GenerateMipmapWeighted(Current, FirstMip, Width, Height, Filter);
		Current = FMove(FirstMip);
	}

	while (true)
	{
		FBitmap Encoded;
		if (!Current.Convert(Src.GetFormat(), Encoded))
		{
			rMips.Clear();
			return false;
		}
		rMips.PushBack(FMove(Encoded));

		if (Current.GetWidth() <= 1 && Current.GetHeight() <= 1)
			return true;

		const int Width = FMax(1, Current.GetWidth() >> 1);
		const int Height = FMax(1, Current.GetHeight() >> 1);
		FBitmap Next;
		if (!Next.Create(WorkingFormat, Width, Height))
		{
			rMips.Clear();
			return false;
		}
		if (Filter == LMipFilter::BOX)
			GenerateMipmapBox(Current, Next, Width, Height);
		else
			GenerateMipmapWeighted(Current, Next, Width, Height, Filter);
		Current = FMove(Next);
	}
}

// ----------------------------------------------------------------
// Function:	GenerateNormalMap
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTools::GenerateNormalMap(const FBitmap& Src, FBitmap& rDest, float32 Slope)
{
	F_ASSERT(Src.IsValid());
	F_ASSERT(FBitmap::IsLinearFormat(Src.GetFormat()));

	const int Width = Src.GetWidth();
	const int Height = Src.GetHeight();
	rDest.Create(FBitmap::FMT_RGBA8_LINEAR, Width, Height);

	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
		{
			const int x0 = FBitmapTools::Impl::WrapPosition(x - 1, Width);
			const int x1 = FBitmapTools::Impl::WrapPosition(x + 1, Width);
			const int y0 = FBitmapTools::Impl::WrapPosition(y - 1, Height);
			const int y1 = FBitmapTools::Impl::WrapPosition(y + 1, Height);

			const float32 tl = GetHeightSample(Src, x0, y0);
			const float32 tc = GetHeightSample(Src, x, y0);
			const float32 tr = GetHeightSample(Src, x1, y0);
			const float32 ml = GetHeightSample(Src, x0, y);
			const float32 mr = GetHeightSample(Src, x1, y);
			const float32 bl = GetHeightSample(Src, x0, y1);
			const float32 bc = GetHeightSample(Src, x, y1);
			const float32 br = GetHeightSample(Src, x1, y1);

			const float32 gx = tr + 2.0f*mr + br - tl - 2.0f*ml - bl;
			const float32 gy = bl + 2.0f*bc + br - tl - 2.0f*tc - tr;
			WriteNormal(rDest, x, y, gx, gy, Slope);
		}
	}
}

// ----------------------------------------------------------------
// Function:	AddAlphaOutline
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTools::AddAlphaOutline(FBitmap& rBitmap, const FColor32& Color, int Thickness)
{
	F_ASSERT(rBitmap.IsValid());
	F_ASSERT(rBitmap.GetFormat() == FBitmap::FMT_RGBA8_SRGB);

	AddAlphaOutlineImpl(rBitmap, Color, Thickness);
}

// ----------------------------------------------------------------
// Function:	AddAlphaOutline
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTools::AddAlphaOutline(FBitmap& rBitmap, const FColor32Linear& Color, int Thickness)
{
	F_ASSERT(rBitmap.IsValid());
	F_ASSERT(rBitmap.GetFormat() == FBitmap::FMT_RGBA8_LINEAR);

	AddAlphaOutlineImpl(rBitmap, Color, Thickness);
}

// ----------------------------------------------------------------
// Function:	ApplyFilter
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTools::ApplyFilter(const FBitmap& Src, const LFilter& Filter, FBitmap& rDest)
{
	F_ASSERT(Src.IsValid());

	if (!IsFilterSupportedFormat(Src.GetFormat()))
	{
		F_ASSERT_MSG(false, "Bitmap format does not support 3x3 filtering");
		rDest.Destroy();
		return;
	}

	const int Width = Src.GetWidth();
	const int Height = Src.GetHeight();
	const float32 InvScale = 1.0f / Filter.GetScale();
	rDest.Create(Src.GetFormat(), Width, Height);

	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
		{
			FColor128Linear Sum(0.0f);

			for (int j = 0; j < 3; j++)
			{
				for (int i = 0; i < 3; i++)
				{
					const float32 Weight = Filter[j][i];
					if (Weight == 0.0f)
						continue;

					int nx = x + i - 1;
					int ny = y + j - 1;

					if (Filter.IsRepeat())
					{
						nx = FBitmapTools::Impl::WrapPosition(nx, Width);
						ny = FBitmapTools::Impl::WrapPosition(ny, Height);
					}
					else
					{
						nx = FClamp(nx, 0, Width - 1);
						ny = FClamp(ny, 0, Height - 1);
					}

					Sum += ReadFilterPixel(Src, nx, ny) * Weight;
				}
			}

			Sum *= InvScale;
			Sum += FColor128Linear(Filter.GetOffset());
			WriteFilterPixel(rDest, x, y, Sum);
		}
	}
}

// ----------------------------------------------------------------
// Function:	ApplyFilter
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTools::ApplyFilter(FBitmap& rBitmap, const LFilter& Filter)
{
	if (!IsFilterSupportedFormat(rBitmap.GetFormat()))
	{
		F_ASSERT_MSG(false, "Bitmap format does not support 3x3 filtering");
		return;
	}

	FBitmap Temp;
	ApplyFilter(rBitmap, Filter, Temp);
	rBitmap = FMove(Temp);
}

// ----------------------------------------------------------------
// Function:	ApplyColorTransform
// Description:	Recolors pixels using the lookup table
// ----------------------------------------------------------------
void FBitmapTools::ApplyColorTransform(FBitmap& rBitmap, const LColorLookupTable& Table)
{
	if (!Table.IsValid())
		return;

	// Truncation matches the 8-bit conversion of FFmpeg lut3d
	TransformSRGBPixels(rBitmap, Table, 0.0f);
}

// ----------------------------------------------------------------
// Function:	ApplyColorTransform
// Description:	Adjusts hue, saturation and tint
// ----------------------------------------------------------------
void FBitmapTools::ApplyColorTransform(FBitmap& rBitmap, float32 HueDegrees, float32 Saturation, const vec4& Tint)
{
	const float32 Hue = FMath::Modulo(HueDegrees, 360.0f) / 360.0f;
	if (Hue == 0.0f && Saturation == 1.0f && Tint.w == 0.0f)
		return;

	const v128 TintRGB = v128::Mul(v128::Load(Tint.x, Tint.y, Tint.z, 0.0f), v128::Scalar(1.0f / 255.0f));
	const vec4 TintHSL = RGBToHSL(TintRGB);
	const FColorAdjustment Adjustment{ TintHSL, Hue, Saturation, Tint.w / 255.0f };

	TransformSRGBPixels(rBitmap, Adjustment, 0.5f);
}
