// ----------------------------------------------------------------
// File: bitmapfont.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BITMAPFONT
#define FRAMEWORK_BITMAPFONT

#include <foo/base/base.h>
#include <foo/base/string.h>
#include <framework/func/string.h>
#include <framework/opengl/texture.h>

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

		void			Clear();
		bool			Load(const char *pFilename, int CharWidth, int CharHeight, int Spacing, int YOffset = 0);

		void			Bind()														const;
		void			Print(int, int, const CString &)							const;
		void			Print(int, int, const char *, ...)							const;

		int				GetStringWidth(const CString &)								const;
		int				GetCharWidth()												const	{ return m_CharWidth; }
		int				GetCharHeight()												const	{ return m_CharHeight; }
		int				GetSpacing()												const	{ return m_Spacing;	}

	private:
		bool			m_Ready;

		int				m_CharWidth;
		int				m_CharHeight;
		int				m_Spacing;

		CTexture		m_FontSet;
		uint32			m_FontList;
	};

}

#endif
