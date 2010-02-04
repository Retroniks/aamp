// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: image.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_IMAGE
#define FRAMEWORK_IMAGE

#include <framework/base/base.h>
#include <framework/math/vec2.h>

namespace NFramework
{
	class CColor;
	class CInputStream;
	class COutputStream;

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CImage
	// Description: Graphical image representation
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CImage
	{
	public:
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CFilter
		// Description: 3x3 kernel filter
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CFilter
		{
		public:
			CFilter();
			~CFilter() { }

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
		CImage();
		CImage(const CImage &);
		~CImage();

		bool			Create(EFormat Format, int Width, int Height, void *pData = 0x0);
		void			Destroy();

		bool			Load(CInputStream &);
		bool			Load(const char *pFilename);
		bool			Save(const char *pFilename) const;

		void			ClearToBlack();
		void			ClearToColor(const CColor &Color);

		void			Blit(CImage &rDstImage, const ivec2 &SrcPos, const ivec2 &DstPos, const ivec2 &Size);
		void			BlitSafe(CImage &rDstImage, const ivec2 &SrcPos, const ivec2 &DstPos, const ivec2 &Size);

		void			SetRawData(uint8 *pData);
		void			SetPixel(int x, int y, const CColor &Color);
		void			SetPixelSafe(int x, int y, const CColor &Color);
		CColor			GetPixel(int x, int y) const;
		CColor			GetPixelSafe(int x, int y) const;
		CColor			MakeColor(int r, int g, int b, int a = 255);

		void			ApplyFilter(const CFilter &Filter);
		void			ApplyFilter(const CFilter &Filter, CImage &rOutput);

		void			GenerateMipMap(CImage &rDest, int MipLevel);
		void			GenerateNormalMap(CImage &rDest, fp32 Slope = 255.0f);

		bool			IsValid()			const;
		int				GetWidth()			const	{ return m_Width; }
		int				GetHeight()			const	{ return m_Height; }
		int				GetBitsPerPixel()	const	{ return m_BytesPerPixel << 3; }
		int				GetBytesPerPixel()	const	{ return m_BytesPerPixel; }
		int				GetDataSize()		const	{ return m_Width * m_Height * m_BytesPerPixel; }
		EFormat			GetFormat()			const	{ return m_Format; }
		const uint8*	GetDataPtr()		const	{ return m_pData; }
		uint8*			GetDataPtr()				{ return m_pData; }

		void operator = (const CImage &);

	private:
		void			RepeatPosition(int &rX, int &rY);

		EFormat			m_Format : 8;
		int8			m_BytesPerPixel;
		int16			m_Width;
		int16			m_Height;
		uint8*			m_pData;
	};
}

#endif
