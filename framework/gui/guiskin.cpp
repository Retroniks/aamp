// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiskin.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/base/stream.h>
#include <framework/base/registryutil.h>
#include <framework/render/canvas.h>
#include "guiskin.h"

using namespace NFramework;


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_SkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_SkinPart::CGTK_SkinPart() : m_iPaletteColor(0), m_bValid(false)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_SkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_SkinPart::CGTK_SkinPart(const ivec4 &Rect, int iPaletteColor) : m_iPaletteColor(iPaletteColor), m_bValid(true)
{
	u0 = Rect.x;
	v0 = Rect.y;
	u1 = Rect.z;
	v1 = Rect.w;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_SkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_SkinPart::CGTK_SkinPart(const ivec4 &Rect, const ivec2 &BorderSize, int iPaletteColor) : m_iPaletteColor(iPaletteColor), m_bValid(true)
{
	u0 = Rect.x;
	v0 = Rect.y;
	u1 = Rect.z;
	v1 = Rect.w;
	m_BorderSize = BorderSize;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_Skin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_Skin::CGTK_Skin()
{
	m_bLoaded = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CGTK_Skin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_Skin::~CGTK_Skin()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Skin::Load(CInputStream &Stream)
{
	CRegistry Container;

	if (!CRegistryUtil::LoadText(Stream, Container))
		return false;

	CString Icons16Filename;
	CString Icons32Filename;
	CString TextureFilename;

	Container.GetValue("Texture", TextureFilename);
	Container.GetValue("Icons16x16", Icons16Filename);
	Container.GetValue("Icons32x32", Icons32Filename);

	// Read color palette
	{
		CRegistry& Palette = Container.GetContainer("ColorPalette");
		CRegistry::CVariantIterator It = Palette.GetVariantIterator();

		m_Palette.Reserve(Palette.GetNumVariants());

		for (int i = 0; It; ++It, ++i)
		{
			char pKey[16];
			FStringFormat(pKey, 16, "Color%i", i);
			ivec3 Color;

			if (Palette.GetValue(pKey, Color))
				m_Palette.PushBack(CColor(Color));
		}

		// !!! TEMP !!!
		m_ColorPalette[0] = m_Palette[0];
		m_ColorPalette[1] = m_Palette[1];
	}

	CRenderDevice *pDevice = CRenderDevice::GetPrimary();

	// Create icons
	if (Icons16Filename.IsNotEmpty())
	{
		m_Icons16.Reset(pDevice->NewTexture());
		m_Icons16->Create(Icons16Filename, RD_FILTER_NEAREST, RD_CLAMP_NONE);
	}
	if (Icons32Filename.IsNotEmpty())
	{
		m_Icons32.Reset(pDevice->NewTexture());
		m_Icons32->Create(Icons32Filename, RD_FILTER_NEAREST, RD_CLAMP_NONE);
	}

	// Create skin texture
	{
		m_Texture.Reset(pDevice->NewTexture());
		m_Texture->Create(TextureFilename, RD_FILTER_NEAREST, RD_CLAMP_NONE);
	}

	// Create fonts
	{
		const CRegistry &FontReg = Container.GetContainer("Fonts");

		CString Filename;

		FontReg.GetValue("Default", Filename);
		m_FontContainer.Add(Filename);

		FontReg.GetValue("DefaultBold", Filename);
		m_FontContainer.Add(Filename);

		FontReg.GetValue("Custom1", Filename);
		m_FontContainer.Add(Filename);

		FontReg.GetValue("Custom2", Filename);
		m_FontContainer.Add(Filename);

		FontReg.GetValue("Custom3", Filename);
		m_FontContainer.Add(Filename);
	}

	m_Container = Container.GetContainer("Elements");
	m_bLoaded = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CFont* CGTK_Skin::GetFont(EGTK_Font Font)
{
	return m_FontContainer.Get(Font);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw16x16Icon
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::Draw16x16Icon(CCanvas *pCanvas, const ivec2 &Position, int iIcon) const
{
	int w = m_Icons16->GetWidth() / 16;
	int u = 16 * (iIcon % w);
	int v = 16 * (iIcon / w);

	pCanvas->DrawTexture(CCanvasRect(Position, Position + ivec2(16)), CCanvasRect(u, v, u+16, v+16), m_Icons16);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw32x32Icon
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::Draw32x32Icon(CCanvas *pCanvas, const ivec2 &Position, int iIcon) const
{
	int w = m_Icons32->GetWidth() / 32;
	int u = 32 * (iIcon % w);
	int v = 32 * (iIcon / w);

	pCanvas->DrawTexture(CCanvasRect(Position, Position + ivec2(32)), CCanvasRect(u, v, u+32, v+32), m_Icons32);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::Draw(CCanvas *pCanvas, const CGTK_SkinPart &Part, int x, int y) const
{
	Draw(pCanvas, Part, ivec2(x, y));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::Draw(CCanvas *pCanvas, const CGTK_SkinPart &Part, const ivec2 &Position) const
{
	if (!Part.m_bValid)
		return;

	pCanvas->DrawTexture(CCanvasRect(Position, Position+Part.GetSize()), CCanvasRect(Part.u0, Part.v0, Part.u1, Part.v1), m_Texture);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledH
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::DrawTiledH(CCanvas *pCanvas, const CGTK_SkinPart &Part, int x, int y, int w) const
{
	DrawTiledH(pCanvas, Part, ivec2(x, y), w);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledH
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::DrawTiledH(CCanvas *pCanvas, const CGTK_SkinPart &Part, const ivec2 &Position, int w) const
{
	if (!Part.m_bValid)
		return;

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
		pCanvas->DrawTexture(CCanvasRect(x, y, x + cw, y + h), CCanvasRect(u0, v0, u0 + cw, v1), m_Texture);
		pCanvas->DrawTexture(CCanvasRect(x + w - cw, y, x + w, y + h), CCanvasRect(u1 - cw, v0, u1, v1), m_Texture);
	}

	// Draw the middle as tiled rects
	int Start = x + cw;
	int Left = w - 2*cw;
	int MaxBlockSize = u1 - u0 - 2*cw;

	while (Left > 0)
	{
		int BlockSize = Min(MaxBlockSize, Left);

		pCanvas->DrawTexture(CCanvasRect(Start, y, Start + BlockSize, y + h), CCanvasRect(u0 + cw, v0, u0 + cw + BlockSize, v1), m_Texture);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledV
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::DrawTiledV(CCanvas *pCanvas, const CGTK_SkinPart &Part, int x, int y, int h) const
{
	DrawTiledV(pCanvas, Part, ivec2(x, y), h);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledV
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::DrawTiledV(CCanvas *pCanvas, const CGTK_SkinPart &Part, const ivec2 &Position, int h) const
{
	if (!Part.m_bValid)
		return;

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
		pCanvas->DrawTexture(CCanvasRect(x, y, x + w, y + ch), CCanvasRect(u0, v0, u1, v0 + ch), m_Texture);
		pCanvas->DrawTexture(CCanvasRect(x, y + h - ch, x + w, y + h), CCanvasRect(u0, v1 - ch, u1, v1), m_Texture);
	}

	// Draw the middle as tiled rects
	int Start = y + ch;
	int Left = h - 2*ch;
	int MaxBlockSize = v1 - v0 - 2*ch;

	while (Left > 0)
	{
		int BlockSize = Min(MaxBlockSize, Left);

		pCanvas->DrawTexture(CCanvasRect(x, Start, x + w, Start + BlockSize), CCanvasRect(u0, v0 + ch, u1, v0 + ch + BlockSize), m_Texture);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiled
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Skin::DrawTiled(CCanvas *pCanvas, const CGTK_SkinPart &Part, const ivec2 &Position, const ivec2 &Size) const
{
	if (!Part.m_bValid)
		return;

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
		pCanvas->DrawTexture(CCanvasRect(x, y, x + cw, y + ch), CCanvasRect(u0, v0, u0 + cw, v0 + ch), m_Texture);
		pCanvas->DrawTexture(CCanvasRect(x + w - cw, y, x + w, y + ch), CCanvasRect(u1 - cw, v0, u1, v0 + ch), m_Texture);

		pCanvas->DrawTexture(CCanvasRect(x, y + h - ch, x + cw, y + h), CCanvasRect(u0, v1 - ch, u0 + cw, v1), m_Texture);
		pCanvas->DrawTexture(CCanvasRect(x + w - cw, y + h - ch, x + w, y + h), CCanvasRect(u1 - cw, v1 - ch, u1, v1), m_Texture);
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		int MaxBlockSize = u1 - u0 - 2*cw;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			pCanvas->DrawTexture(CCanvasRect(Start, y, Start + BlockSize, y + ch), CCanvasRect(u0 + cw, v0, u0 + cw + BlockSize, v0 + ch), m_Texture);
			pCanvas->DrawTexture(CCanvasRect(Start, y + h - ch, Start + BlockSize, y + h), CCanvasRect(u0 + cw, v1 - ch, u0 + cw + BlockSize, v1), m_Texture, COLOR_WHITE);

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

			pCanvas->DrawTexture(CCanvasRect(x, Start, x + cw, Start + BlockSize), CCanvasRect(u0, v0 + ch, u0 + cw, v0 + ch + BlockSize), m_Texture);
			pCanvas->DrawTexture(CCanvasRect(x + w - cw, Start, x + w, Start + BlockSize), CCanvasRect(u1 - cw, v0 + ch, u1, v0 + ch + BlockSize), m_Texture);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Central part
	{
		pCanvas->DrawTexture(CCanvasRect(x + cw, y + ch, x + w - cw, y + h - ch), CCanvasRect(u0 + cw, v0 + ch, u1 - cw, v1 - ch), m_Texture);
	}
}
