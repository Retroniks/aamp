// ----------------------------------------------------------------
// File: bitmapfont.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BITMAPFONT
#define FRAMEWORK_BITMAPFONT

#include <framework/base/base.h>
#include <framework/base/string.h>
#include "texture.h"

namespace NFramework
{

	//
	// Bitmap Font
	//
	class CBitmapFont
	{
	public:
		CBitmapFont();
		~CBitmapFont();

		void				Clear();
		bool				Load(const CString &Filename);

		void				Bind()									const;
		int					GetStringWidth(const char *)			const;
		int					GetStringWidth(const CString &)			const;
		int					GetCharWidth()							const	{ return m_CharWidth; }
		int					GetCharHeight()							const	{ return m_CharHeight; }
		int					GetSpacing()							const	{ return m_Spacing;	}
		const CTextureSPtr&	GetTexture()							const	{ return m_Texture; }
		const ivec2&		GetOffset()								const	{ return m_Offset; }
		void				GetCharUv(uint8, int &u, int &v)		const;

	private:
		bool				m_Ready;

		int					m_CharWidth;
		int					m_CharHeight;
		int					m_CharCountX;
		int					m_CharCountY;
		int					m_Spacing;
		ivec2				m_Offset;

		CTextureSPtr		m_Texture;
	};

}

#endif
