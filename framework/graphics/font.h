// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_FONT
#define FRAMEWORK_FONT

#include <framework/base/base.h>
#include <framework/base/string.h>
#include "texture.h"

namespace NFramework
{

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CFont
	// Description: Basic bitmap font
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CFont
	{
	public:
		CFont();
		~CFont();

		void				Clear();
		bool				Load(const CString &Filename);

		void				Bind()									const;
		int					GetTextWidth(const char *)				const;
		int					GetTextWidth(const CString &)			const;
		int					GetCharWidth()							const	{ return m_CharWidth; }
		int					GetCharHeight()							const	{ return m_CharHeight; }
		int					GetSpacing()							const	{ return m_Spacing;	}
		const ivec2&		GetOffset()								const	{ return m_Offset; }
		const CTextureSP&	GetTexture()							const	{ return m_Texture; }
		void				GetCharUv(uint8, int &u, int &v)		const;

	private:
		bool				m_Ready;

		int					m_CharWidth;
		int					m_CharHeight;
		int					m_CharCountX;
		int					m_CharCountY;
		int					m_Spacing;
		ivec2				m_Offset;

		CTextureSP			m_Texture;
	};

}

#endif
