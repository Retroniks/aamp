// ----------------------------------------------------------------
// File: bitmapfont.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>
#include <framework/base/file.h>
#include <framework/base/propertyfile.h>
#include <framework/base/propertycontainer.h>
#include <framework/base/resourcefactory.h>
#include <framework/graphics/graphicsdevice.h>
#include <framework/graphics/texture.h>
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
bool CBitmapFont::Load(const CString &Filename)
{
	Clear();

	CPropertyFile pf;
	CPropertyContainer pc;

	if (!pf.ReadText(CBufferedFileReader(Filename), pc))
		return false;

	int OffsetY = 0;
	CString TextureFilename;

	pc.GetValue("Texture", TextureFilename);
	pc.GetValue("Width", m_CharWidth);
	pc.GetValue("Height", m_CharHeight);
	pc.GetValue("Spacing", m_Spacing);
	pc.GetValue("OffsetY", OffsetY);

	m_FontSet = CResourceFactory::Create<CTexture>(CBufferedFileReader(TextureFilename));

	if (m_FontSet->GetWidth() % m_CharWidth || m_FontSet->GetHeight() % m_CharHeight)
		return false;

	m_FontList = glGenLists(256);

	int CharCountX = m_FontSet->GetWidth() / m_CharWidth;
	int CharCountY = m_FontSet->GetHeight() / m_CharHeight;

	glPushMatrix();

	for (int i = 0, y = 0; y < CharCountX; y++)
	{
		for (int x = 0; x < CharCountY; x++)
		{
			int u = x * m_CharWidth;
			int v = y * m_CharHeight;

			glNewList(m_FontList + i++, GL_COMPILE);

			glBegin(GL_QUADS);
				glTexCoord2i(u, v);
				glVertex2i(0, OffsetY);

				glTexCoord2i(u, v + m_CharHeight);
				glVertex2i(0, OffsetY + m_CharHeight);

				glTexCoord2i(u + m_CharWidth, v + m_CharHeight);
				glVertex2i(m_CharWidth, OffsetY + m_CharHeight);

				glTexCoord2i(u + m_CharWidth, v);
				glVertex2i(m_CharWidth, OffsetY);
			glEnd();

			glTranslatef((fp32)m_Spacing, 0, 0);
			glEndList();
		}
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
int CBitmapFont::GetStringWidth(const char *pString) const
{
	return m_Spacing * StringLength(pString) + (m_CharWidth - m_Spacing);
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
	m_FontSet->Bind(0);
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

	char Buffer[1024];
	StringFormatPtr(Buffer, 1024, &pFormat);

	glPushMatrix();
	glTranslatef((fp32)x, (fp32)y, 0);
	glPushAttrib(GL_LIST_BIT);
	glListBase(m_FontList);
	glCallLists(StringLength(Buffer), GL_UNSIGNED_BYTE, Buffer);
	glPopAttrib();
	glPopMatrix();
}
