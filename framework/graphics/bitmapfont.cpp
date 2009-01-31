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
	Clear();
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
	CBufferedFileReader Stream(Filename);

	if (!pf.ReadText(Stream, pc))
		return false;

	CString TextureFilename;

	// Read properties
	pc.GetValue("Texture", TextureFilename);
	pc.GetValue("Width", m_CharWidth);
	pc.GetValue("Height", m_CharHeight);
	pc.GetValue("Spacing", m_Spacing);
	pc.GetValue("Offset", m_Offset);

	// Read texture
	CBufferedFileReader TextureStream(TextureFilename);

	m_Texture = CResourceFactory::Create<CTexture>(TextureStream);
	m_Texture->SetWrap(CTexture::WRAP_REPEAT);
	m_Texture->SetFilter(NGraphicsKit::FILTER_NEAREST, NGraphicsKit::FILTER_NEAREST);

	if (m_Texture->GetWidth() % m_CharWidth || m_Texture->GetHeight() % m_CharHeight)
		return false;

	m_CharCountX = m_Texture->GetWidth() / m_CharWidth;
	m_CharCountY = m_Texture->GetHeight() / m_CharHeight;

	m_Ready = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Clear
// Description: None
// ----------------------------------------------------------------
void CBitmapFont::Clear()
{
	m_Texture.Reset();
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
	m_Texture->Bind(0);
}

// ----------------------------------------------------------------
// Name:		GetCharUv
// Description: None
// ----------------------------------------------------------------
void NFramework::CBitmapFont::GetCharUv(uint8 c, int &u, int &v) const
{
	u = m_CharWidth * (c % m_CharCountX);
	v = m_CharHeight * (c / m_CharCountY);
}
