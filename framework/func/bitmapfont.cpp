// ----------------------------------------------------------------
// File: bitmapfont.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/string.h>
#include <framework/func/string.h>
#include <framework/opengl/glew/glew.h>
#include <framework/opengl/opengl.h>
#include <framework/opengl/texture.h>
#include "bitmapfont.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CBitmapFont::CBitmapFont()
{
	m_CharWidth = m_CharHeight = 0;
	m_Ready = false;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CBitmapFont::~CBitmapFont()
{
//	Clear();
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CBitmapFont::Load(const char *pFilename, int CharWidth, int CharHeight, int Spacing, int YOffset)
{
	if (m_Ready)
		Clear();

	m_FontSet.SetTarget(CTexture::TARGET_TEXTURE_RECT);

	NGraphics::CheckError();

	if (!m_FontSet.Create(pFilename))
		return false;

	if (m_FontSet.GetWidth() % CharWidth || m_FontSet.GetHeight() % CharHeight)
		return false;

	m_Spacing		= Spacing;
	m_CharWidth		= CharWidth;
	m_CharHeight	= CharHeight;
	m_FontList		= glGenLists(256);

	int CharCountX = m_FontSet.GetWidth() / CharWidth;
	int CharCountY = m_FontSet.GetHeight() / CharHeight;

	glPushMatrix();

	for (int i = 0, y = 0; y < CharCountX; y++)
		for (int x = 0; x < CharCountY; x++)
		{
			int u = x * m_CharWidth;
			int v = y * m_CharHeight;

			glNewList(m_FontList + i++, GL_COMPILE);

			glBegin(GL_QUADS);
				glTexCoord2i(u, v);
				glVertex2i(0, YOffset);

				glTexCoord2i(u, v + CharHeight);
				glVertex2i(0, YOffset + CharHeight);

				glTexCoord2i(u + CharWidth, v + CharHeight);
				glVertex2i(CharWidth, YOffset + CharHeight);

				glTexCoord2i(u + CharWidth, v);
				glVertex2i(CharWidth, YOffset);
			glEnd();

			glTranslatef((fp32)m_Spacing, 0, 0);
			glEndList();
		}

	glPopMatrix();

	NGraphics::CheckError();

	m_Ready = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Clear()
{
	if (m_Ready)
		glDeleteLists(m_FontList, 256);

	NGraphics::CheckError();

	m_Ready = false;
}

// ----------------------------------------------------------------
// Name:		GetStringWidth
// Description: None
// ----------------------------------------------------------------
int CBitmapFont::GetStringWidth(const CString &String) const
{
	return m_Spacing * String.GetLength() + (m_CharWidth - m_Spacing);
}

// ----------------------------------------------------------------
// Name:		Bind
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Bind() const
{
	m_FontSet.Bind();
}

// ----------------------------------------------------------------
// Name:		Print
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Print(int x, int y, const CString &Line) const
{
	Print(x, y, Line.GetPointer());
}

// ----------------------------------------------------------------
// Name:		Print
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Print(int x, int y, const char *pFormat, ...) const
{
	if (!pFormat || !*pFormat)
		return;

	int8 Buffer[1024];
	NFoo::StringCFormatArgList(Buffer, &pFormat);

	glPushMatrix();
	glTranslatef((fp32)x, (fp32)y, 0);
	glPushAttrib(GL_LIST_BIT);
	glListBase(m_FontList);
	glCallLists(NFoo::StringLength(Buffer), GL_UNSIGNED_BYTE, Buffer);
	glPopAttrib();
	glPopMatrix();
}
