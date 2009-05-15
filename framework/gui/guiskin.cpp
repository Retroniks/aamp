// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiskin.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/file.h>
#include <framework/base/stream.h>
#include <framework/base/propertyfile.h>
#include <framework/base/resourcefactory.h>
#include "guirenderadapter.h"
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CImage::CImage() : m_bValid(false)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CImage::CImage(const ivec4 &Rect) : m_bValid(true)
{
	u0 = Rect.x;
	v0 = Rect.y;
	u1 = Rect.z;
	v1 = Rect.w;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CImage::CImage(const ivec4 &Rect, const ivec2 &BorderSize) : m_bValid(true)
{
	u0 = Rect.x;
	v0 = Rect.y;
	u1 = Rect.z;
	v1 = Rect.w;
	m_BorderSize = BorderSize;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::CImage::Draw(CRenderAdapter *pRenderAdapter, int x, int y) const
{
	Draw(pRenderAdapter, ivec2(x, y));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::CImage::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position) const
{
	if (!m_bValid)
		return;

	int w = GetWidth();
	int h = GetHeight();

	pRenderAdapter->DrawRect(Position.x, Position.y, Position.x + w, Position.y + h, u0, v0, u1, v1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledH
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::CImage::DrawTiledH(CRenderAdapter *pRenderAdapter, int x, int y, int w) const
{
	DrawTiledH(pRenderAdapter, ivec2(x, y), w);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledH
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::CImage::DrawTiledH(CRenderAdapter *pRenderAdapter, const ivec2 &Position, int w) const
{
	if (!m_bValid)
		return;

	int x = Position.x;
	int y = Position.y;
	int h = GetHeight();
	int cw = m_BorderSize.x;

	// Start and end parts
	if (cw)
	{
		pRenderAdapter->DrawRect(x, y, x + cw, y + h, u0, v0, u0 + cw, v1);
		pRenderAdapter->DrawRect(x + w - cw, y, x + w, y + h, u1 - cw, v0, u1, v1);
	}

	// Draw the middle as tiled rects
	int Start = x + cw;
	int Left = w - 2*cw;
	int MaxBlockSize = u1 - u0 - 2*cw;

	while (Left > 0)
	{
		int BlockSize = Min(MaxBlockSize, Left);

		pRenderAdapter->DrawRect(Start, y, Start + BlockSize, y + h, u0 + cw, v0, u0 + cw + BlockSize, v1);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledV
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::CImage::DrawTiledV(CRenderAdapter *pRenderAdapter, int x, int y, int h) const
{
	DrawTiledV(pRenderAdapter, ivec2(x, y), h);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiledV
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::CImage::DrawTiledV(CRenderAdapter *pRenderAdapter, const ivec2 &Position, int h) const
{
	if (!m_bValid)
		return;

	int x = Position.x;
	int y = Position.y;
	int w = GetWidth();
	int ch = m_BorderSize.y;

	// Start and end parts
	if (ch)
	{
		pRenderAdapter->DrawRect(x, y, x + w, y + ch, u0, v0, u1, v0 + ch);
		pRenderAdapter->DrawRect(x, y + h - ch, x + w, y + h, u0, v1 - ch, u1, v1);
	}

	// Draw the middle as tiled rects
	int Start = y + ch;
	int Left = h - 2*ch;
	int MaxBlockSize = v1 - v0 - 2*ch;

	while (Left > 0)
	{
		int BlockSize = Min(MaxBlockSize, Left);

		pRenderAdapter->DrawRect(x, Start, x + w, Start + BlockSize, u0, v0 + ch, u1, v0 + ch + BlockSize);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	DrawTiled
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::CImage::DrawTiled(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size) const
{
	if (!m_bValid)
		return;

	int x = Position.x;
	int y = Position.y;
	int w = Size.x;
	int h = Size.y;
	int cw = m_BorderSize.x;
	int ch = m_BorderSize.y;

	// Start and end parts
	if (cw && ch)
	{
		pRenderAdapter->DrawRect(x, y, x + cw, y + ch, u0, v0, u0 + cw, v0 + ch);
		pRenderAdapter->DrawRect(x + w - cw, y, x + w, y + ch, u1 - cw, v0, u1, v0 + ch);

		pRenderAdapter->DrawRect(x, y + h - ch, x + cw, y + h, u0, v1 - ch, u0 + cw, v1);
		pRenderAdapter->DrawRect(x + w - cw, y + h - ch, x + w, y + h, u1 - cw, v1 - ch, u1, v1);
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		int MaxBlockSize = u1 - u0 - 2*cw;

		while (Left > 0)
		{
			int BlockSize = Min(MaxBlockSize, Left);

			pRenderAdapter->DrawRect(Start, y, Start + BlockSize, y + ch, u0 + cw, v0, u0 + cw + BlockSize, v0 + ch);
			pRenderAdapter->DrawRect(Start, y + h - ch, Start + BlockSize, y + h, u0 + cw, v1 - ch, u0 + cw + BlockSize, v1);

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

			pRenderAdapter->DrawRect(x, Start, x + cw, Start + BlockSize, u0, v0 + ch, u0 + cw, v0 + ch + BlockSize);
			pRenderAdapter->DrawRect(x + w - cw, Start, x + w, Start + BlockSize, u1 - cw, v0 + ch, u1, v0 + ch + BlockSize);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Central part
	{
		pRenderAdapter->DrawRect(x + cw, y + ch, x + w - cw, y + h - ch, u0 + cw, v0 + ch, u1 - cw, v1 - ch);
	}
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	N/A
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CSkin::CSkin()
{
	m_bLoaded = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	N/A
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

		Palette.GetValue("Color0", m_ColorPalette[COLOR_SELECTED]);
		Palette.GetValue("Color1", m_ColorPalette[COLOR_SELECTED_OUT_OF_FOCUS]);
	}

	// Create icons
	if (Icons16Filename.IsNotEmpty())
	{
		CBufferedFileReader Stream(Icons16Filename);
		m_Icons16 = CResourceFactory::Create<CTexture>(Stream);
		m_Icons16->SetWrap(CTexture::WRAP_REPEAT);
		m_Icons16->SetFilter(NGraphicsKit::FILTER_NEAREST, NGraphicsKit::FILTER_NEAREST);
	}
	if (Icons32Filename.IsNotEmpty())
	{
		CBufferedFileReader Stream(Icons32Filename);
		m_Icons32 = CResourceFactory::Create<CTexture>(Stream);
		m_Icons32->SetWrap(CTexture::WRAP_REPEAT);
		m_Icons32->SetFilter(NGraphicsKit::FILTER_NEAREST, NGraphicsKit::FILTER_NEAREST);
	}

	// Create skin texture
	{
		CBufferedFileReader Stream(TextureFilename);
		m_Texture = CResourceFactory::Create<CTexture>(Stream);
		m_Texture->SetWrap(CTexture::WRAP_REPEAT);
		m_Texture->SetFilter(NGraphicsKit::FILTER_NEAREST, NGraphicsKit::FILTER_NEAREST);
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
			else if (It.GetKey() == "Custom0")
				iFont = FNT_CUSTOM0;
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
		int Pixel = 0x00000000;
		int Data[4] = { Pixel, Pixel, Pixel, Pixel };

		m_BlackTexture.Reset(new CTexture);
		m_BlackTexture->Create();
		m_BlackTexture->SendImage2D(CTexture::TARGET_TEXTURE_2D, Data, 2, 2, NGraphicsKit::FORMAT_RGBA8);
	}

	m_Container = Container.GetContainer("Elements");
	m_bLoaded = true;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const CBitmapFont& CSkin::GetFont(EFont Font) const
{
	return m_Fonts[(int)Font];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetBlackTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const CTextureSPtr& CSkin::GetBlackTexture() const
{
	return m_BlackTexture;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw16x16Icon
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CSkin::Draw16x16Icon(CRenderAdapter *pRenderAdapter, const ivec2 &Position, int Index) const
{
	int w = m_Icons16->GetWidth() / 16;
	int u = 16 * (Index % w);
	int v = 16 * (Index / w);

	pRenderAdapter->SetTexture(m_Icons16);
	pRenderAdapter->SetAlphaBlend(true);
	pRenderAdapter->DrawRect(Position.x, Position.y, Position.x+16, Position.y+16, u, v, u+16, v+16);
	pRenderAdapter->SetAlphaBlend(false);
	pRenderAdapter->SetTexture(m_Texture);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw32x32Icon
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CSkin::Draw32x32Icon(CRenderAdapter *pRenderAdapter, const ivec2 &Position, int Index) const
{
	int w = m_Icons32->GetWidth() / 32;
	int u = 32 * (Index % w);
	int v = 32 * (Index / w);

	pRenderAdapter->SetTexture(m_Icons32);
	pRenderAdapter->SetAlphaBlend(true);
	pRenderAdapter->DrawRect(Position.x, Position.y, Position.x+32, Position.y+32, u, v, u+32, v+32);
	pRenderAdapter->SetAlphaBlend(false);
	pRenderAdapter->SetTexture(m_Texture);
}
