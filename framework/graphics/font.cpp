// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include <framework/base/file.h>
#include <framework/base/propertyfile.h>
#include <framework/base/propertycontainer.h>
#include <framework/base/resourcefactory.h>
#include <framework/graphics/renderdevice.h>
#include <framework/graphics/texture.h>
#include "font.h"

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CFont::CFont()
{
	m_CharWidth = m_CharHeight = 0;
	m_Ready = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CFont::~CFont()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CFont::Load(const CString &Filename)
{
	Clear();

	CPropertyFile pf;
	CPropertyContainer pc;
	CBufferedFileReader Stream(Filename);

	if (!pf.Load(Stream, pc))
		return false;

	CString TextureFilename;

	// Read properties
	pc.GetValue("Texture", TextureFilename);
	pc.GetValue("Spacing", m_Spacing);
	pc.GetValue("Offset", m_Offset);

	// Read texture
	CBufferedFileReader TextureStream(TextureFilename);

	m_Texture = CResourceFactory::Create<CTexture>(TextureStream);
	m_Texture->SetWrap(CTexture::WRAP_REPEAT);
	m_Texture->SetFilter(NGraphicsKit::FILTER_NEAREST, NGraphicsKit::FILTER_NEAREST);

//	if (m_Texture->GetWidth() % m_CharWidth || m_Texture->GetHeight() % m_CharHeight)
//		return false;

	m_CharWidth = m_Texture->GetWidth() / 16;
	m_CharHeight = m_Texture->GetHeight() / 16;
	m_CharCountX = 16;
	m_CharCountY = 16;

	m_Ready = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFont::Clear()
{
	m_Texture.Reset();
	m_Ready = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextWidth
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CFont::GetTextWidth(const char *pString) const
{
	return m_Spacing * StringLength(pString) + (m_CharWidth - m_Spacing);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextWidth
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CFont::GetTextWidth(const CString &String) const
{
	return m_Spacing * String.GetLength() + (m_CharWidth - m_Spacing);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Bind
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFont::Bind() const
{
	m_Texture->Bind(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetCharUv
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CFont::GetCharUv(uint8 c, int &u, int &v) const
{
	u = m_CharWidth * (c % m_CharCountX);
	v = m_CharHeight * (c / m_CharCountY);
}
