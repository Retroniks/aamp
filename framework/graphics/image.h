// ----------------------------------------------------------------
// File: image.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_IMAGE
#define FRAMEWORK_IMAGE

#include <framework/base/base.h>

namespace NFramework
{
	class CInputStream;

	// Graphical Image
	class CImage
	{
	public:
		// 3x3 Kernel Filter
		class CFilter
		{
		public:
			CFilter();
			CFilter(fp32);

			fp32* operator [] (int32 y) { return m_aFilter[y]; }
			const fp32* operator [] (int32 y) const { return m_aFilter[y]; }

			void 	SetWrap(bool Wrap); 
			void 	SetScale(fp32 Scale);
			void 	SetOffset(fp32 Offset);

			bool 	Wrap()		const { return m_Wrap;   }
			fp32 	Scale()	const { return m_Scale;	 }
			fp32 	Offset()	const { return m_Offset; }

		private:
			bool 	m_Wrap;
			fp32 	m_aFilter[3][3];	// YxX
			fp32 	m_Scale;			// Sum / Scale
			fp32 	m_Offset;
		};

		enum
		{
			FORMAT_I8,		// 8-bit
			FORMAT_R5G6B5,	// 16-bit
			FORMAT_RGB8,	// 24-bit
			FORMAT_RGBA8	// 32-bit
		};

	public:
		CImage();
		~CImage();

		void	Fill(int Color);
		bool	Load(CInputStream &);

		void	ApplyFilter(const CFilter &Filter);
		void	ApplyFilter(const CFilter &Filter, CImage &rOutput);

		void	GenerateNormalMap(fp32 Slope = 255.0f);
		void	GenerateNormalMap(CImage &rOutput, fp32 Slope = 255.0f);

	private:
		int16	m_Width;
		int16	m_Height;
		uint8*	m_pData;
	};
}

#endif
