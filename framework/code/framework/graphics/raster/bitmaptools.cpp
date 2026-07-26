// ----------------------------------------------------------------
// File: bitmaptools.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/array.h>
#include <framework/base/cpu/v128.h>
#include <framework/base/math/math.h>
#include <framework/base/memory/memory.h>
#include <framework/base/types/color.h>
#include "bitmaptools.h"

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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Struct:		LSRGBDecodeLUT
// Description:	Exact sRGB decode table
// ----------------------------------------------------------------
struct LSRGBDecodeLUT
{
	LSRGBDecodeLUT()
	{
		for (int i = 0; i < 256; i++)
		{
			const fp32 Value = fp32(i) / 255.0f;
			m_aTable[i] = Value <= 0.04045f ? Value / 12.92f : FMath::Pow((Value + 0.055f) / 1.055f, 2.4f);
		}
	}

	fp32 m_aTable[256];
};

// ----------------------------------------------------------------
// Struct:		LWeight
// Description:	Single weighted source sample
// ----------------------------------------------------------------
struct LWeight
{
	int iSample;
	fp32 Weight;
};

// ----------------------------------------------------------------
// Function:	GetSRGBDecodeLUT
// Description:	Returns the shared sRGB decode table
// ----------------------------------------------------------------
static const fp32* GetSRGBDecodeLUT()
{
	static const LSRGBDecodeLUT LUT;
	return LUT.m_aTable;
}

// ----------------------------------------------------------------
// Function:	IsFilterSupportedFormat
// Description:	N/A
// ----------------------------------------------------------------
static bool IsFilterSupportedFormat(FBitmap::LFormat Format)
{
	return Format != FBitmap::FMT_PALETTE8 && Format != FBitmap::FMT_UNASSIGNED;
}

// ----------------------------------------------------------------
// Function:	DecodeForFiltering
// Description:	Converts source pixel to filter space
// ----------------------------------------------------------------
static FColor128f DecodeForFiltering(const FBitmap& Bitmap, int x, int y, FBitmapTools::LMipColorSpace ColorSpace)
{
	FColor128f Color = Bitmap.GetPixelF(x, y);

	if (ColorSpace == FBitmapTools::LMipColorSpace::SRGB && !FBitmapTools::Impl::IsFloatFormat(Bitmap.GetFormat()))
	{
		const fp32* pSRGBDecodeLUT = GetSRGBDecodeLUT();
		Color.SetRedF32(pSRGBDecodeLUT[Color.GetRedI8()]);
		Color.SetGreenF32(pSRGBDecodeLUT[Color.GetGreenI8()]);
		Color.SetBlueF32(pSRGBDecodeLUT[Color.GetBlueI8()]);
	}

	return Color;
}

// ----------------------------------------------------------------
// Function:	EncodeSRGB
// Description:	Encodes a linear RGB component to sRGB
// ----------------------------------------------------------------
static fp32 EncodeSRGB(fp32 Value)
{
	Value = FClamp01(Value);
	return Value <= 0.0031308f ? Value * 12.92f : 1.055f * FMath::Pow(Value, 1.0f / 2.4f) - 0.055f;
}

// ----------------------------------------------------------------
// Function:	EncodeFromFiltering
// Description:	Converts filter-space color to destination format
// ----------------------------------------------------------------
static void EncodeFromFiltering(FBitmap& rBitmap, int x, int y, FColor128f Color, FBitmapTools::LMipColorSpace ColorSpace)
{
	if (ColorSpace == FBitmapTools::LMipColorSpace::SRGB && !FBitmapTools::Impl::IsFloatFormat(rBitmap.GetFormat()))
	{
		Color.SetRedF32(EncodeSRGB(Color.GetRedF32()));
		Color.SetGreenF32(EncodeSRGB(Color.GetGreenF32()));
		Color.SetBlueF32(EncodeSRGB(Color.GetBlueF32()));
		Color.SetAlphaF32(FClamp01(Color.GetAlphaF32()));
	}

	rBitmap.SetPixelF(x, y, Color);
}

// ----------------------------------------------------------------
// Function:	Sinc
// Description:	Normalized sinc with Sinc(0) equal to 1
// ----------------------------------------------------------------
static fp32 Sinc(fp32 x)
{
	if (FMath::Abs(x) < 1e-6f)
		return 1.0f;

	const fp32 PiX = FMath::Numbers<fp32>::PI * x;
	return FMath::Sin(PiX) / PiX;
}

// ----------------------------------------------------------------
// Function:	BesselI0
// Description:	Zeroth-order modified Bessel approximation
// ----------------------------------------------------------------
static fp32 BesselI0(fp32 x)
{
	const fp32 Ax = FMath::Abs(x);

	if (Ax < 3.75f)
	{
		const fp32 t = Ax / 3.75f;
		const fp32 t2 = t * t;
		return 1.0f + t2*(3.5156229f + t2*(3.0899424f + t2*(1.2067492f + t2*(0.2659732f + t2*(0.0360768f + t2*0.0045813f)))));
	}

	const fp32 t = 3.75f / Ax;
	const fp32 Poly = 0.39894228f + t*(0.01328592f + t*(0.00225319f + t*(-0.00157565f + t*(0.00916281f + t*(-0.02057706f + t*(0.02635537f + t*(-0.01647633f + t*0.00392377f)))))));
	return (FMath::Exp(Ax) / FMath::Sqrt(Ax)) * Poly;
}

// ----------------------------------------------------------------
// Function:	KaiserWindow
// Description:	Kaiser window
// ----------------------------------------------------------------
static fp32 KaiserWindow(fp32 x, fp32 Radius, fp32 Alpha, fp32 InvBesselAlpha)
{
	const fp32 t = x / Radius;

	if (t <= -1.0f || t >= 1.0f)
		return 0.0f;

	return BesselI0(Alpha * FMath::Sqrt(1.0f - t*t)) * InvBesselAlpha;
}

// ----------------------------------------------------------------
// Function:	AddWeight
// Description:	Adds or merges a source sample weight
// ----------------------------------------------------------------
static void AddWeight(FArray<LWeight>& rWeights, int iSample, fp32 Weight)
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

	LWeight NewWeight;
	NewWeight.iSample = iSample;
	NewWeight.Weight = Weight;
	rWeights.PushBack(NewWeight);
}

// ----------------------------------------------------------------
// Function:	BuildResampleWeights
// Description:	Builds normalized weights for one destination coordinate
// ----------------------------------------------------------------
static void BuildResampleWeights(FArray<LWeight>& rWeights, int SrcSize, int DstSize, int iDst, FBitmapTools::LMipFilter Filter, fp32 KaiserAlpha, fp32 InvBesselAlpha)
{
	rWeights.Clear();

	const fp32 Scale = fp32(SrcSize) / fp32(DstSize);
	const fp32 Center = (fp32(iDst) + 0.5f) * Scale - 0.5f;
	const fp32 Radius = Filter == FBitmapTools::LMipFilter::TRIANGLE ? FMax(1.0f, Scale) : FMax(1.0f, Scale * 3.0f);
	const int iMin = int(FMath::Floor(Center - Radius));
	const int iMax = int(FMath::Ceil(Center + Radius));

	fp32 Sum = 0.0f;
	for (int i = iMin; i <= iMax; i++)
	{
		const fp32 d = fp32(i) - Center;
		fp32 Weight = 0.0f;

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
		const fp32 InvSum = 1.0f / Sum;
		for (int i = 0; i < rWeights.GetNum(); i++)
			rWeights[i].Weight *= InvSum;
	}
}

// ----------------------------------------------------------------
// Function:	GenerateMipmapBox
// Description:	Generates mipmap using area box filtering
// ----------------------------------------------------------------
static void GenerateMipmapBox(const FBitmap& Src, FBitmap& rDest, int DstWidth, int DstHeight, FBitmapTools::LMipColorSpace ColorSpace)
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
			FColor128f Sum(0.0f);
			int nSamples = 0;

			for (int sy = y0; sy < y1; sy++)
			{
				for (int sx = x0; sx < x1; sx++)
				{
					Sum += DecodeForFiltering(Src, sx, sy, ColorSpace);
					nSamples++;
				}
			}

			EncodeFromFiltering(rDest, x, y, Sum / fp32(nSamples), ColorSpace);
		}
	}
}

// ----------------------------------------------------------------
// Function:	GenerateMipmapWeighted
// Description:	Generates mipmap using separable weighted filtering
// ----------------------------------------------------------------
static void GenerateMipmapWeighted(const FBitmap& Src, FBitmap& rDest, int DstWidth, int DstHeight, FBitmapTools::LMipFilter Filter, FBitmapTools::LMipColorSpace ColorSpace)
{
	const int SrcWidth = Src.GetWidth();
	const int SrcHeight = Src.GetHeight();
	const fp32 KaiserAlpha = 4.0f;
	const fp32 InvBesselAlpha = Filter == FBitmapTools::LMipFilter::KAISER ? 1.0f / BesselI0(KaiserAlpha) : 0.0f;
	FArray<FArray<LWeight>> XWeights;
	FArray<FArray<LWeight>> YWeights;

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
			const FArray<LWeight>& WeightsX = XWeights[x];
			const FArray<LWeight>& WeightsY = YWeights[y];
			FColor128f Sum(0.0f);

			for (int iy = 0; iy < WeightsY.GetNum(); iy++)
			{
				for (int ix = 0; ix < WeightsX.GetNum(); ix++)
				{
					const fp32 Weight = WeightsX[ix].Weight * WeightsY[iy].Weight;
					Sum += DecodeForFiltering(Src, WeightsX[ix].iSample, WeightsY[iy].iSample, ColorSpace) * Weight;
				}
			}

			EncodeFromFiltering(rDest, x, y, Sum, ColorSpace);
		}
	}
}

// ----------------------------------------------------------------
// Function:	GetHeightSample
// Description:	Reads the red channel as a byte-scale height
// ----------------------------------------------------------------
static fp32 GetHeightSample(const FBitmap& Bitmap, int x, int y)
{
	return Bitmap.GetPixelF(x, y).GetRedF32() * 255.0f;
}

// ----------------------------------------------------------------
// Function:	WriteNormal
// Description:	Writes an encoded normal map pixel
// ----------------------------------------------------------------
static void WriteNormal(FBitmap& rDest, int x, int y, fp32 gx, fp32 gy, fp32 Slope)
{
	vec3 Normal(gx, gy, Slope);
	Normal = vec3::Normalize(Normal);
	Normal += vec3(1.0f);
	Normal *= 0.5f;

	rDest.SetPixel(x, y, FColor32(Normal[0], Normal[1], Normal[2], 0.0f));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	GenerateMipmap
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTools::GenerateMipmap(const FBitmap& Src, FBitmap& rDest, int MipLevel, LMipFilter Filter, LMipColorSpace ColorSpace)
{
	F_ASSERT(Src.IsValid());
	F_ASSERT(MipLevel >= 0);

	if (!IsFilterSupportedFormat(Src.GetFormat()))
	{
		F_ASSERT_MSG(false, "Bitmap format does not support mipmap filtering");
		rDest.Destroy();
		return;
	}

	const int Width = Src.GetWidth();
	const int Height = Src.GetHeight();

	if (Width <= 1 && Height <= 1)
	{
		rDest = Src;
		return;
	}

	const int MipWidth = FMax(1, Width >> MipLevel);
	const int MipHeight = FMax(1, Height >> MipLevel);
	rDest.Create(Src.GetFormat(), MipWidth, MipHeight);

	if (Filter == LMipFilter::BOX)
		GenerateMipmapBox(Src, rDest, MipWidth, MipHeight, ColorSpace);
	else
		GenerateMipmapWeighted(Src, rDest, MipWidth, MipHeight, Filter, ColorSpace);
}

// ----------------------------------------------------------------
// Function:	GenerateNormalMap
// Description:	N/A
// ----------------------------------------------------------------
void FBitmapTools::GenerateNormalMap(const FBitmap& Src, FBitmap& rDest, fp32 Slope)
{
	F_ASSERT(Src.IsValid());
	F_ASSERT(Src.GetFormat() != FBitmap::FMT_PALETTE8);

	const int Width = Src.GetWidth();
	const int Height = Src.GetHeight();
	rDest.Create(FBitmap::FMT_RGBA8, Width, Height);

	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
		{
			const int x0 = FBitmapTools::Impl::WrapPosition(x - 1, Width);
			const int x1 = FBitmapTools::Impl::WrapPosition(x + 1, Width);
			const int y0 = FBitmapTools::Impl::WrapPosition(y - 1, Height);
			const int y1 = FBitmapTools::Impl::WrapPosition(y + 1, Height);

			const fp32 tl = GetHeightSample(Src, x0, y0);
			const fp32 tc = GetHeightSample(Src, x, y0);
			const fp32 tr = GetHeightSample(Src, x1, y0);
			const fp32 ml = GetHeightSample(Src, x0, y);
			const fp32 mr = GetHeightSample(Src, x1, y);
			const fp32 bl = GetHeightSample(Src, x0, y1);
			const fp32 bc = GetHeightSample(Src, x, y1);
			const fp32 br = GetHeightSample(Src, x1, y1);

			const fp32 gx = tr + 2.0f*mr + br - tl - 2.0f*ml - bl;
			const fp32 gy = bl + 2.0f*bc + br - tl - 2.0f*tc - tr;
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
	F_ASSERT(rBitmap.GetFormat() == FBitmap::FMT_RGBA8);

	if (Thickness <= 0)
		return;

	const int Width = rBitmap.GetWidth();
	const int Height = rBitmap.GetHeight();

	FArray<uint8> Alpha;
	Alpha.SetNum(Width * Height);

	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
			Alpha[y * Width + x] = rBitmap.GetPixel(x, y).GetAlphaI8();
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
	const fp32 InvScale = 1.0f / Filter.GetScale();
	rDest.Create(Src.GetFormat(), Width, Height);

	for (int y = 0; y < Height; y++)
	{
		for (int x = 0; x < Width; x++)
		{
			FColor128f Sum(0.0f);

			for (int j = 0; j < 3; j++)
			{
				for (int i = 0; i < 3; i++)
				{
					const fp32 Weight = Filter[j][i];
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

					Sum += Src.GetPixelF(nx, ny) * Weight;
				}
			}

			Sum *= InvScale;
			Sum += FColor128f(Filter.GetOffset());
			rDest.SetPixelF(x, y, Sum);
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
