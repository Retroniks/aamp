// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: font.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/base/registryutil.h>
#include <framework/base/registry.h>
#include <framework/render/renderdevice.h>
#include <framework/render/texture.h>
#include "font.h"

// Include stb_truetype API
#define STB_TRUETYPE_IMPLEMENTATION
#define stbtt_int8		int8
#define stbtt_uint8		uint8
#define stbtt_int16		int16
#define stbtt_uint16	uint16
#define stbtt_int32		int32
#define stbtt_uint32	uint32
#include <sdk/stb_truetype/stb_truetype.h>

using namespace NFramework;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CBitmapFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CBitmapFont::CBitmapFont()
{
	m_CharWidth = m_CharHeight = 0;
	m_Ready = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CBitmapFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CBitmapFont::~CBitmapFont()
{
	Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CBitmapFont::Load(const CString &Filename)
{
	Clear();

	CRegistry Reg;
	CBlockFileReader Stream(Filename);

	if (!CRegistryUtil::LoadText(Stream, Reg))
		return false;

	CString TextureFilename;

	// Read properties
	Reg.GetValue("Texture", TextureFilename);
	Reg.GetValue("Spacing", m_Spacing);
	Reg.GetValue("Offset", m_Offset);

	// Read texture
	m_Texture.Reset(new CTexture);
	m_Texture->Create(TextureFilename, RD_FILTER_NEAREST, RD_CLAMP_NONE);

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
void CBitmapFont::Clear()
{
	m_Texture.Reset();
	m_Ready = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextWidth
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CBitmapFont::GetTextWidth(const char *pString) const
{
	return m_Spacing * StringLength(pString) + (m_CharWidth - m_Spacing);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextWidth
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CBitmapFont::GetTextWidth(const CString &String) const
{
	return m_Spacing * String.GetLength() + (m_CharWidth - m_Spacing);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetCharUv
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CBitmapFont::GetCharUv(uint8 c, int &u, int &v) const
{
	u = m_CharWidth * (c % m_CharCountX);
	v = m_CharHeight * (c / m_CharCountY);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CTrueTypeFont
//
#include "image.h"
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CTrueTypeFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CTrueTypeFont::CTrueTypeFont()
{
	stbtt_fontinfo font;
	int w,h,i,j;

	CBlockFileReader Reader("c:/windows/fonts/consola.ttf");
	CMemoryWriter FontData;
	Reader.Pipe(FontData);

	stbtt_bakedchar cdata[96];
	w = 256;
	h = 256;
	uint8* pBitmap = new uint8 [w*h];
	stbtt_BakeFontBitmap(FontData.GetPtr(), 0, 40.0f, pBitmap, w, h, 32, 96, cdata);

	CImage Image;
	Image.Create(CImage::FMT_GREY8, w, h);
	Image.ClearToBlack();

	for (j=0; j < h; ++j)
	{
		for (i=0; i < w; ++i)
			Image.SetPixel(i, j, CColor(pBitmap[j*w+i], pBitmap[j*w+i], pBitmap[j*w+i]));
	}

	Image.Save("c:/truetypetest.tga");
}
