// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_style.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/adt/propertyutil.h>
#include "ui_style.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Paint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIImage::Paint(FCanvas* pCanvas, const FCanvasRect& Rect) const
{
	FRenderDriverBlendMode BlendMode = F_RENDER_BLENDMODE_ALPHABLEND;

	int x = Rect.GetTopLeftPosition().x;
	int y = Rect.GetTopLeftPosition().y;
	int w = Rect.GetWidth();
	int h = Rect.GetHeight();
	int cw = m_TextureMargin.m_Left;
	int ch = m_TextureMargin.m_Top;
	int u0 = m_TextureRect.GetLeft();
	int u1 = m_TextureRect.GetRight();
	int v0 = m_TextureRect.GetTop();
	int v1 = m_TextureRect.GetBottom();

	// Start and end parts
	if (cw && ch)
	{
		pCanvas->PaintTexture(FCanvasRect(x, y, x + cw, y + ch), FCanvasRect(u0, v0, u0 + cw, v0 + ch), m_pTexture, F_COLOR_WHITE, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(x + w - cw, y, x + w, y + ch), FCanvasRect(u1 - cw, v0, u1, v0 + ch), m_pTexture, F_COLOR_WHITE, BlendMode);

		pCanvas->PaintTexture(FCanvasRect(x, y + h - ch, x + cw, y + h), FCanvasRect(u0, v1 - ch, u0 + cw, v1), m_pTexture, F_COLOR_WHITE, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(x + w - cw, y + h - ch, x + w, y + h), FCanvasRect(u1 - cw, v1 - ch, u1, v1), m_pTexture, F_COLOR_WHITE, BlendMode);
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		int MaxBlockSize = u1 - u0 - 2*cw;

		while (Left > 0)
		{
			int BlockSize = FMin(MaxBlockSize, Left);

			pCanvas->PaintTexture(FCanvasRect(Start, y, Start + BlockSize, y + ch), FCanvasRect(u0 + cw, v0, u0 + cw + BlockSize, v0 + ch), m_pTexture, F_COLOR_WHITE, BlendMode);
			pCanvas->PaintTexture(FCanvasRect(Start, y + h - ch, Start + BlockSize, y + h), FCanvasRect(u0 + cw, v1 - ch, u0 + cw + BlockSize, v1), m_pTexture, F_COLOR_WHITE, BlendMode);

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
			int BlockSize = FMin(MaxBlockSize, Left);

			pCanvas->PaintTexture(FCanvasRect(x, Start, x + cw, Start + BlockSize), FCanvasRect(u0, v0 + ch, u0 + cw, v0 + ch + BlockSize), m_pTexture);
			pCanvas->PaintTexture(FCanvasRect(x + w - cw, Start, x + w, Start + BlockSize), FCanvasRect(u1 - cw, v0 + ch, u1, v0 + ch + BlockSize), m_pTexture);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Central part
	{
		pCanvas->PaintTexture(FCanvasRect(x + cw, y + ch, x + w - cw, y + h - ch), FCanvasRect(u0 + cw, v0 + ch, u1 - cw, v1 - ch), m_pTexture);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FUIStyle::Load(const FString& Filename, LTextureLoader TextureLoader)
{
	FPropertyTreeHashKey Properties;
	FBlockFileReader Reader(Filename);

	if (!FPropertyUtil::LoadText(Reader, Properties))
		return false;

	m_Texture = TextureLoader( Properties.GetValue<FString>("TEXTURE") );

	// Load fonts
	{
		const FPropertyTreeHashKey& FontProperties = Properties.GetContainer("FONT");

		m_FontContainer.Add( FontProperties.GetValue<FString>("DEFAULT", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("DEFAULTBOLD", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("CUSTOM1", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("CUSTOM2", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("CUSTOM3", "") );

		m_DefaultFontSize = FontProperties.GetValue<int32>("DEFAULTSIZE", 11);
	}

	// Load images
	{
		const FPropertyTreeHashKey& ImageProperties = Properties.GetContainer("IMAGE");

		for (FPropertyTreeHashKey::LConstContainerIterator It = ImageProperties.GetContainerIterator(); It; ++It)
		{
			FUIImage Image;

			Image.m_pTexture = m_Texture;
			Image.m_TextureRect = FPropertyUtil::GetRect(**It, FHashKey("RECT"), FCanvasRect());
			Image.m_TextureMargin = FPropertyUtil::GetMargin(**It, FHashKey("MARGIN"), FCanvasMargin(0));

			m_Images[It.GetKey()] = Image;
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIStyle::PaintImage(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect& Rect)
{
	FindImage(NameHash)->Paint(pCanvas, Rect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FUIImage* FUIStyle::FindImage(const FHashKey& NameHash)
{
	FMap<uint32, FUIImage>::LIterator It = m_Images.Find(NameHash);
	if (It)
		return &*It;

	static const FUIImage Dummy;
	return &Dummy;
}
