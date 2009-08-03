// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiskin.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/base/stream.h>
#include <framework/base/propertyfile.h>
#include <framework/base/resourcefactory.h>
#include <framework/render/canvas.h>
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CSkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CSkinPart::CSkinPart() : m_iPaletteColor(0), m_bValid(false)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CSkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CSkinPart::CSkinPart(const ivec4 &Rect, int iPaletteColor) : m_iPaletteColor(iPaletteColor), m_bValid(true)
{
	u0 = Rect.x;
	v0 = Rect.y;
	u1 = Rect.z;
	v1 = Rect.w;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CSkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CSkinPart::CSkinPart(const ivec4 &Rect, const ivec2 &BorderSize, int iPaletteColor) : m_iPaletteColor(iPaletteColor), m_bValid(true)
{
	u0 = Rect.x;
	v0 = Rect.y;
	u1 = Rect.z;
	v1 = Rect.w;
	m_BorderSize = BorderSize;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CSkin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CSkin()
{
	m_bLoaded = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CSkin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::~CSkin()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CSkin::Load(CInputStream &Stream)
{
	CPropertyFile File;
	CPropertyContainer Container;

	if (!File.Load(Stream, Container))
		return false;

	CString Icons16Filename;
	CString Icons32Filename;
	CString TextureFilename;

	Container.GetValue("Texture", TextureFilename);
	Container.GetValue("Icons16x16", Icons16Filename);
	Container.GetValue("Icons32x32", Icons32Filename);

	// Read color palette
	{
		CPropertyContainer& Palette = Container.GetContainer("ColorPalette");
		CPropertyContainer::CVariantIterator It = Palette.GetVariantIterator();

		m_Palette.Reserve(Palette.GetNumVariants());

		Palette.GetValue("Color0", m_ColorPalette[0]);
		Palette.GetValue("Color1", m_ColorPalette[1]);

		for (int i = 0; It.IsValid(); ++It, ++i)
		{
			char pKey[16];
			StringFormat(pKey, 16, "Color%i", i);
			vec3 Color;

			if (Palette.GetValue(pKey, Color))
				m_Palette.PushBack(ivec4(Color, 255));
		}
	}

	// Create icons
	if (Icons16Filename.IsNotEmpty())
	{
		CBufferedFileReader Stream(Icons16Filename);
		m_Icons16 = CResourceFactory::Create<CTexture>(Stream);
	}
	if (Icons32Filename.IsNotEmpty())
	{
		CBufferedFileReader Stream(Icons32Filename);
		m_Icons32 = CResourceFactory::Create<CTexture>(Stream);
	}

	// Create skin texture
	{
		CBufferedFileReader Stream(TextureFilename);
		m_Texture = CResourceFactory::Create<CTexture>(Stream);
	}

	// Create fonts
	{
		const CPropertyContainer &FontContainer = Container.GetContainer("Fonts");

		CPropertyContainer::CConstVariantIterator It = FontContainer.GetVariantIterator();

		while (It.IsValid())
		{
			CString Filename;

			int iFont = -1;

			if (It.GetKey() == "Default")
				iFont = FNT_DEFAULT;
			else if (It.GetKey() == "DefaultBold")
				iFont = FNT_DEFAULT_BOLD;
			else if (It.GetKey() == "Debug")
				iFont = FNT_DEBUG;
			else if (It.GetKey() == "Custom1")
				iFont = FNT_CUSTOM1;
			else if (It.GetKey() == "Custom2")
				iFont = FNT_CUSTOM2;
			else if (It.GetKey() == "Custom3")
				iFont = FNT_CUSTOM3;

			if (iFont != -1)
			{
				CString Filename;
				(*It)->GetValue(Filename);
				m_Fonts[iFont].Load(Filename);
			}

			++It;
		}
	}

	// Create black texture
	{
		int Pixel = 0xFF000000;
		int pData[4] = { Pixel, Pixel, Pixel, Pixel };

		m_BlackTexture.Reset(new CTexture);
		m_BlackTexture->Create(2, 2, pData, RD_FMT_RGBA8, RD_FILTER_NEAREST, RD_CLAMP_NONE);
	}

	m_Container = Container.GetContainer("Elements");
	m_bLoaded = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const CFont& CSkin::GetFont(EFont Font) const
{
	return m_Fonts[(int)Font];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBlackTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const CTextureSP& CSkin::GetBlackTexture() const
{
	return m_BlackTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw16x16Icon
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::Draw16x16Icon(CCanvas *pCanvas, const ivec2 &Position, int Index) const
{
	int w = m_Icons16->GetWidth() / 16;
	int u = 16 * (Index % w);
	int v = 16 * (Index / w);

	CCanvasAttrib Attrib;
	Attrib.SetTexture(m_Icons16);
	Attrib.SetBlendMode(RD_BLENDMODE_ALPHABLEND);

	pCanvas->DrawRect(Attrib, Position, Position + ivec2(16), ivec2(u, v), ivec2(u+16, v+16));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw32x32Icon
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::Draw32x32Icon(CCanvas *pCanvas, const ivec2 &Position, int Index) const
{
	int w = m_Icons32->GetWidth() / 32;
	int u = 32 * (Index % w);
	int v = 32 * (Index / w);

	CCanvasAttrib Attrib;
	Attrib.SetTexture(m_Icons32);
	Attrib.SetBlendMode(RD_BLENDMODE_ALPHABLEND);

	pCanvas->DrawRect(Attrib, Position, Position + ivec2(32), ivec2(u, v), ivec2(u+32, v+32));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::Draw(CCanvas *pCanvas, const CSkinPart &Part, int x, int y) const
{
	Draw(pCanvas, Part, ivec2(x, y));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::Draw(CCanvas *pCanvas, const CSkinPart &Part, const ivec2 &Position) const
{
	if (!Part.m_bValid)
		return;

	CCanvasAttrib Attrib;
	Attrib.SetTexture(m_Texture);
//	Attrib.SetMulColor(m_Palette[Part.m_iPaletteColor]);

	pCanvas->DrawRect(Attrib, Position, Position+Part.GetSize(), ivec2(Part.u0, Part.v0), ivec2(Part.u1, Part.v1));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledH
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::DrawTiledH(CCanvas *pCanvas, const CSkinPart &Part, int x, int y, int w) const
{
	DrawTiledH(pCanvas, Part, ivec2(x, y), w);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledH
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::DrawTiledH(CCanvas *pCanvas, const CSkinPart &Part, const ivec2 &Position, int w) const
{
	if (!Part.m_bValid)
		return;

	CCanvasAttrib Attrib;
	Attrib.SetTexture(m_Texture);
//	Attrib.SetMulColor(m_Palette[Part.m_iPaletteColor]);

	int x = Position.x;
	int y = Position.y;
	int h = Part.GetHeight();
	int cw = Part.GetBorderSize().x;
	int u0 = Part.u0;
	int u1 = Part.u1;
	int v0 = Part.v0;
	int v1 = Part.v1;

	// Start and end parts
	if (cw)
	{
		pCanvas->DrawRect(Attrib, ivec2(x, y), ivec2(x + cw, y + h), ivec2(u0, v0), ivec2(u0 + cw, v1));
		pCanvas->DrawRect(Attrib, ivec2(x + w - cw, y), ivec2(x + w, y + h), ivec2(u1 - cw, v0), ivec2(u1, v1));
	}

	// Draw the middle as tiled rects
	int Start = x + cw;
	int Left = w - 2*cw;
	int MaxBlockSize = u1 - u0 - 2*cw;

	while (Left > 0)
	{
		int BlockSize = Min(MaxBlockSize, Left);

		pCanvas->DrawRect(Attrib, ivec2(Start, y), ivec2(Start + BlockSize, y + h), ivec2(u0 + cw, v0), ivec2(u0 + cw + BlockSize, v1));

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledV
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::DrawTiledV(CCanvas *pCanvas, const CSkinPart &Part, int x, int y, int h) const
{
	DrawTiledV(pCanvas, Part, ivec2(x, y), h);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledV
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::DrawTiledV(CCanvas *pCanvas, const CSkinPart &Part, const ivec2 &Position, int h) const
{
	if (!Part.m_bValid)
		return;

	CCanvasAttrib Attrib;
	Attrib.SetTexture(m_Texture);

	int x = Position.x;
	int y = Position.y;
	int w = Part.GetWidth();
	int ch = Part.GetBorderSize().y;
	int u0 = Part.u0;
	int u1 = Part.u1;
	int v0 = Part.v0;
	int v1 = Part.v1;

	// Start and end parts
	if (ch)
	{
		pCanvas->DrawRect(Attrib, ivec2(x, y), ivec2(x + w, y + ch), ivec2(u0, v0), ivec2(u1, v0 + ch));
		pCanvas->DrawRect(Attrib, ivec2(x, y + h - ch), ivec2(x + w, y + h), ivec2(u0, v1 - ch), ivec2(u1, v1));
	}

	// Draw the middle as tiled rects
	int Start = y + ch;
	int Left = h - 2*ch;
	int MaxBlockSize = v1 - v0 - 2*ch;

	while (Left > 0)
	{
		int BlockSize = Min(MaxBlockSize, Left);

		pCanvas->DrawRect(Attrib, ivec2(x, Start), ivec2(x + w, Start + BlockSize), ivec2(u0, v0 + ch), ivec2(u1, v0 + ch + BlockSize));

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiled
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::DrawTiled(CCanvas *pCanvas, const CSkinPart &Part, const ivec2 &Position, const ivec2 &Size) const
{
	if (!Part.m_bValid)
		return;

	CCanvasAttrib Attrib;
	Attrib.SetTexture(m_Texture);
//	Attrib.SetMulColor(m_Palette[Part.m_iPaletteColor]);

	int x = Position.x;
	int y = Position.y;
	int w = Size.x;
	int h = Size.y;
	int cw = Part.GetBorderSize().x;
	int ch = Part.GetBorderSize().y;
	int u0 = Part.u0;
	int u1 = Part.u1;
	int v0 = Part.v0;
	int v1 = Part.v1;

	// Start and end parts
	if (cw && ch)
	{
		pCanvas->DrawRect(Attrib, ivec2(x, y), ivec2(x + cw, y + ch), ivec2(u0, v0), ivec2(u0 + cw, v0 + ch));
		pCanvas->DrawRect(Attrib, ivec2(x + w - cw, y), ivec2(x + w, y + ch), ivec2(u1 - cw, v0), ivec2(u1, v0 + ch));

		pCanvas->DrawRect(Attrib, ivec2(x, y + h - ch), ivec2(x + cw, y + h), ivec2(u0, v1 - ch), ivec2(u0 + cw, v1));
		pCanvas->DrawRect(Attrib, ivec2(x + w - cw, y + h - ch), ivec2(x + w, y + h), ivec2(u1 - cw, v1 - ch), ivec2(u1, v1));
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		int MaxBlockSize = u1 - u0 - 2*cw;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			pCanvas->DrawRect(Attrib, ivec2(Start, y), ivec2(Start + BlockSize, y + ch), ivec2(u0 + cw, v0), ivec2(u0 + cw + BlockSize, v0 + ch));
			pCanvas->DrawRect(Attrib, ivec2(Start, y + h - ch), ivec2(Start + BlockSize, y + h), ivec2(u0 + cw, v1 - ch), ivec2(u0 + cw + BlockSize, v1));

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Vertical tile
	{
		int Start = y + ch;
		int Left = h - 2*ch;
		int MaxBlockSize = v1 - v0 - 2*ch;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			pCanvas->DrawRect(Attrib, ivec2(x, Start), ivec2(x + cw, Start + BlockSize), ivec2(u0, v0 + ch), ivec2(u0 + cw, v0 + ch + BlockSize));
			pCanvas->DrawRect(Attrib, ivec2(x + w - cw, Start), ivec2(x + w, Start + BlockSize), ivec2(u1 - cw, v0 + ch), ivec2(u1, v0 + ch + BlockSize));

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Central part
	{
		pCanvas->DrawRect(Attrib, ivec2(x + cw, y + ch), ivec2(x + w - cw, y + h - ch), ivec2(u0 + cw, v0 + ch), ivec2(u1 - cw, v1 - ch));
	}
}
