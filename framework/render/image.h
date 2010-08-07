// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: image.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_IMAGE
#define FRAMEWORK_IMAGE

#include <framework/base/base.h>
#include <framework/math/vec2.h>

class FColor;
class FInputStream;
class FOutputStream;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPalette
// Description: 256 color palette
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FPalette
{
	F_FORCEINLINE uint32 operator [] (int i) const { return m_Data[i]; }
	F_FORCEINLINE uint32& operator [] (int i) { return m_Data[i]; }

	uint32 m_Data[256];
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FImage
// Description: Graphical image representation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FImage
{
public:
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		LFilter
	// Description: 3x3 kernel filter
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class LFilter
	{
	public:
		LFilter();
		~LFilter() { }

		fp32* operator [] (int32 y) { return m_pKernel[y]; }
		const fp32* operator [] (int32 y) const { return m_pKernel[y]; }

		void 	SetScale(fp32 Scale)		{ m_Scale = Scale; }
		void 	SetOffset(fp32 Offset)		{ m_Offset = Offset; }
		void 	SetRepeat(bool bRepeat)		{ m_bRepeat = bRepeat; }

	private:
		bool 	m_bRepeat;
		fp32 	m_Scale;			// Sum / Scale
		fp32 	m_Offset;
		fp32 	m_pKernel[3][3];	// YxX
	};

	enum EFormat
	{
		FMT_UNASSIGNED,
		FMT_GREY8,			// 8-bit
		FMT_RGB8,			// 24-bit
		FMT_RGBA8,			// 32-bit
		MAX_FORMATS
	};

public:
	FImage();
	FImage(const FImage&);
	~FImage();

	bool			Create(EFormat Format, int Width, int Height, void* pData = 0x0);
	void			Destroy();

	bool			Load(FInputStream&);
	bool			Load(const FString& Filename);
	bool			Save(const FString& Filename) const;

	void			ClearToBlack();
	void			ClearToColor(const FColor& Color);

	void			Blit(FImage& rDstImage, const ivec2& SrcPos, const ivec2& DstPos, const ivec2& Size);
	void			BlitSafe(FImage& rDstImage, const ivec2& SrcPos, const ivec2& DstPos, const ivec2& Size);

	void			SetRawData(uint8* pData);
	void			SetPixel(int x, int y, const FColor& Color);
	void			SetPixelSafe(int x, int y, const FColor& Color);
	void			SetPixel8(int x, int y, uint8 Color);
	void			SetPixel8Safe(int x, int y, uint8 Color);
	FColor			GetPixel(int x, int y) const;
	uint8			GetPixel8(int x, int y) const;
	FColor			GetPixelSafe(int x, int y) const;
	FColor			MakeColor(int r, int g, int b, int a = 255);

	void			ApplyFilter(const LFilter& Filter);
	void			ApplyFilter(const LFilter& Filter, FImage& rOutput);

	void			GenerateMipMap(FImage& rDest, int MipLevel);
	void			GenerateNormalMap(FImage& rDest, fp32 Slope = 255.0f);

	bool			IsValid()			const;
	int				GetWidth()			const	{ return m_Width; }
	int				GetHeight()			const	{ return m_Height; }
	ivec2			GetDimensions()		const	{ return ivec2(m_Width, m_Height); }
	int				GetBitsPerPixel()	const	{ return m_BytesPerPixel << 3; }
	int				GetBytesPerPixel()	const	{ return m_BytesPerPixel; }
	int				GetDataSize()		const	{ return m_Width * m_Height * m_BytesPerPixel; }
	EFormat			GetFormat()			const	{ return m_Format; }
	const uint8*	GetDataPtr()		const	{ return m_pData; }
	uint8*			GetDataPtr()				{ return m_pData; }

	void operator = (const FImage&);

private:
	void			RepeatPosition(int& rX, int& rY);

	EFormat			m_Format : 8;
	int8			m_BytesPerPixel;
	int16			m_Width;
	int16			m_Height;
	uint8*			m_pData;
};

#endif
