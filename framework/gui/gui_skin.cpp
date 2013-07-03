// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_skin.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/io/stream.h>
#include <framework/base/adt/propertyutil.h>
#include <framework/graphics/raster/canvas.h>
#include "gui_skin.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUISkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUISkinPart::FGUISkinPart() : m_iPaletteColor(0), m_bValid(false)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUISkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUISkinPart::FGUISkinPart(const ivec4& Rect, int iPaletteColor) : m_iPaletteColor(iPaletteColor), m_bValid(true)
{
	m_UVMin = ivec2(Rect.x, Rect.y);
	m_UVMax = ivec2(Rect.z, Rect.w);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUISkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUISkinPart::FGUISkinPart(const ivec4& Rect, const ivec2& Padding, int iPaletteColor) : m_iPaletteColor(iPaletteColor), m_bValid(true)
{
	m_UVMin = ivec2(Rect.x, Rect.y);
	m_UVMax = ivec2(Rect.z, Rect.w);
	m_Padding = Padding;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUISkin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUISkin::FGUISkin()
{
	m_FontSize = 16;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGUISkin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUISkin::~FGUISkin()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUISkin::Load(FInputStream& Stream)
{
	FPropertyTreeHashKey SkinReg;

	if (!FPropertyUtil::ReadText(Stream, SkinReg))
		return false;

	FString Icons16Filename;
	FString Icons32Filename;
	FString TextureFilename;

	SkinReg.GetValue("TEXTURE", TextureFilename);
	SkinReg.GetValue("ICONS16X16", Icons16Filename);
	SkinReg.GetValue("ICONS32X32", Icons32Filename);

	m_TextureNames[TEXTUREID_SKIN] = TextureFilename;
	m_TextureNames[TEXTUREID_ICON16] = Icons16Filename;
	m_TextureNames[TEXTUREID_ICON32] = Icons32Filename;

	// Read color palette
	{
		const FPropertyTreeHashKey& Palette = SkinReg.GetContainer("COLORPALETTE");

		ivec3 Color;

		Palette.GetValue("TEXT", Color);
		m_ColorPalette[F_GUI_COLOR_TEXT] = Color;

		Palette.GetValue("HIGHLIGHT", Color);
		m_ColorPalette[F_GUI_COLOR_HIGHLIGHT] = Color;

		Palette.GetValue("HIGHLIGHTINACTIVE", Color);
		m_ColorPalette[F_GUI_COLOR_HIGHLIGHT_INACTIVE] = Color;
	}

	//// Create fonts
	//{
	//	const FPropertyTreeHashKey& FontReg = SkinReg.GetContainer("FONTS");

	//	FString Filename;

	//	FontReg.GetValue("DEFAULT", Filename);
	//	m_FontContainer.Add(Filename);

	//	FontReg.GetValue("DEFAULTBOLD", Filename);
	//	m_FontContainer.Add(Filename);

	//	FontReg.GetValue("CUSTOM1", Filename);
	//	m_FontContainer.Add(Filename);

	//	FontReg.GetValue("CUSTOM2", Filename);
	//	m_FontContainer.Add(Filename);

	//	FontReg.GetValue("CUSTOM3", Filename);
	//	m_FontContainer.Add(Filename);

	//	FontReg.GetValue("DEFAULTSIZE", m_FontSize);
	//}

	m_Properties = SkinReg.GetContainer("ELEMENTS");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextureLoadInfo
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FArray<FGUISkin::LTextureLoadInfo> FGUISkin::GetTextureLoadInfo()
{
	FArrayInplace<LTextureLoadInfo, TEXTUREID_MAX> LoadInfoList;
	LoadInfoList.SetLength(TEXTUREID_MAX);

	for (int i = 0; i < TEXTUREID_MAX; i++)
	{
		LoadInfoList[i].m_Name = m_TextureNames[i];
		LoadInfoList[i].m_pTexture = &m_Textures[i];
	}

	return LoadInfoList;
}

//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//// Function:	GetFont
//// Description: N/A
//// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//FFont* FGUISkin::GetFont(FGUIFont Font)
//{
//	return m_FontContainer.Get(Font);
//}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintIcon16
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUISkin::PaintIcon16(FCanvas* pCanvas, const ivec2& Position, int iIcon) const
{
	const FTextureSP& Texture = m_Textures[TEXTUREID_ICON16];

	int w = FMax(Texture->GetWidth() / 16, 1);
	int u = 16 * (iIcon % w);
	int v = 16 * (iIcon / w);

	pCanvas->PaintTextureStretched(FCanvasRect::SizeConstruct(Position, ivec2(16)), FCanvasRect::SizeConstruct(u, v, 16, 16), Texture, F_COLOR_WHITE);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintIcon32
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUISkin::PaintIcon32(FCanvas* pCanvas, const ivec2& Position, int iIcon) const
{
	const FTextureSP& Texture = m_Textures[TEXTUREID_ICON32];

	int w = FMax(Texture->GetWidth() / 32, 1);
	int u = 32 * (iIcon % w);
	int v = 32 * (iIcon / w);

	pCanvas->PaintTextureStretched(FCanvasRect::SizeConstruct(Position, ivec2(32)), FCanvasRect::SizeConstruct(u, v, 32, 32), Texture);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Paint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUISkin::Paint(FCanvas* pCanvas, const FGUISkinPart& Part, const ivec2& Position, FRenderDriverBlendMode BlendMode) const
{
	if (!Part.m_bValid)
		return;

	const FTextureSP& Texture = m_Textures[TEXTUREID_SKIN];

	pCanvas->PaintTextureStretched(FCanvasRect::SizeConstruct(Position, Part.GetSize()), FCanvasRect::PositionConstruct(Part.m_UVMin, Part.m_UVMax), Texture, F_COLOR_WHITE, BlendMode);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintTileH
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUISkin::PaintTileH(FCanvas* pCanvas, const FGUISkinPart& Part, const FCanvasRect& Rect, FRenderDriverBlendMode BlendMode) const
{
	if (!Part.m_bValid)
		return;

	const FTextureSP& Texture = m_Textures[TEXTUREID_SKIN];

	int x = Rect.GetTopLeftPosition().x;
	int y = Rect.GetTopLeftPosition().y;
	int w = Rect.GetWidth();
	int h = Part.GetHeight();
	int cw = Part.GetPadding().x;
	int u0 = Part.m_UVMin[0];
	int u1 = Part.m_UVMax[0];
	int v0 = Part.m_UVMin[1];
	int v1 = Part.m_UVMax[1];

	// Start and end parts
	if (cw)
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x, y, x + cw, y + h), FCanvasRect(u0, v0, u0 + cw, v1), Texture, F_COLOR_WHITE, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - cw, y, x + w, y + h), FCanvasRect(u1 - cw, v0, u1, v1), Texture, F_COLOR_WHITE, BlendMode);
	}

	// Paint the middle as tiled rects
	int Start = x + cw;
	int Left = w - 2*cw;
	int MaxBlockSize = u1 - u0 - 2*cw;

	while (Left > 0)
	{
		int BlockSize = FMin(MaxBlockSize, Left);

		pCanvas->PaintTextureStretched(FCanvasRect(Start, y, Start + BlockSize, y + h), FCanvasRect(u0 + cw, v0, u0 + cw + BlockSize, v1), Texture, F_COLOR_WHITE, BlendMode);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintTileV
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUISkin::PaintTileV(FCanvas* pCanvas, const FGUISkinPart& Part, const ivec2& Position, int h, FRenderDriverBlendMode BlendMode) const
{
	if (!Part.m_bValid)
		return;

	const FTextureSP& Texture = m_Textures[TEXTUREID_SKIN];

	int x = Position.x;
	int y = Position.y;
	int w = Part.GetWidth();
	int ch = Part.GetPadding().y;
	int u0 = Part.m_UVMin[0];
	int u1 = Part.m_UVMax[0];
	int v0 = Part.m_UVMin[1];
	int v1 = Part.m_UVMax[1];

	// Start and end parts
	if (ch)
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x, y, x + w, y + ch), FCanvasRect(u0, v0, u1, v0 + ch), Texture, F_COLOR_WHITE, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x, y + h - ch, x + w, y + h), FCanvasRect(u0, v1 - ch, u1, v1), Texture, F_COLOR_WHITE, BlendMode);
	}

	// Paint the middle as tiled rects
	int Start = y + ch;
	int Left = h - 2*ch;
	int MaxBlockSize = v1 - v0 - 2*ch;

	while (Left > 0)
	{
		int BlockSize = FMin(MaxBlockSize, Left);

		pCanvas->PaintTextureStretched(FCanvasRect(x, Start, x + w, Start + BlockSize), FCanvasRect(u0, v0 + ch, u1, v0 + ch + BlockSize), Texture, F_COLOR_WHITE, BlendMode);

		Left -= BlockSize;
		Start += BlockSize;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintTile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUISkin::PaintTile(FCanvas* pCanvas, const FGUISkinPart& Part, const FCanvasRect& Rect, FRenderDriverBlendMode BlendMode) const
{
	if (!Part.m_bValid)
		return;

	const FTextureSP& Texture = m_Textures[TEXTUREID_SKIN];

	int x = Rect.GetTopLeftPosition().x;
	int y = Rect.GetTopLeftPosition().y;
	int w = Rect.GetWidth();
	int h = Rect.GetHeight();
	int cw = Part.GetPadding().x;
	int ch = Part.GetPadding().y;
	int u0 = Part.m_UVMin[0];
	int u1 = Part.m_UVMax[0];
	int v0 = Part.m_UVMin[1];
	int v1 = Part.m_UVMax[1];

	// Start and end parts
	if (cw && ch)
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x, y, x + cw, y + ch), FCanvasRect(u0, v0, u0 + cw, v0 + ch), Texture, F_COLOR_WHITE, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - cw, y, x + w, y + ch), FCanvasRect(u1 - cw, v0, u1, v0 + ch), Texture, F_COLOR_WHITE, BlendMode);

		pCanvas->PaintTextureStretched(FCanvasRect(x, y + h - ch, x + cw, y + h), FCanvasRect(u0, v1 - ch, u0 + cw, v1), Texture, F_COLOR_WHITE, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - cw, y + h - ch, x + w, y + h), FCanvasRect(u1 - cw, v1 - ch, u1, v1), Texture, F_COLOR_WHITE, BlendMode);
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		int MaxBlockSize = u1 - u0 - 2*cw;

		while (Left > 0)
		{
			int BlockSize = FMin(MaxBlockSize, Left);

			pCanvas->PaintTextureStretched(FCanvasRect(Start, y, Start + BlockSize, y + ch), FCanvasRect(u0 + cw, v0, u0 + cw + BlockSize, v0 + ch), Texture, F_COLOR_WHITE, BlendMode);
			pCanvas->PaintTextureStretched(FCanvasRect(Start, y + h - ch, Start + BlockSize, y + h), FCanvasRect(u0 + cw, v1 - ch, u0 + cw + BlockSize, v1), Texture, F_COLOR_WHITE, BlendMode);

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

			pCanvas->PaintTextureStretched(FCanvasRect(x, Start, x + cw, Start + BlockSize), FCanvasRect(u0, v0 + ch, u0 + cw, v0 + ch + BlockSize), Texture);
			pCanvas->PaintTextureStretched(FCanvasRect(x + w - cw, Start, x + w, Start + BlockSize), FCanvasRect(u1 - cw, v0 + ch, u1, v0 + ch + BlockSize), Texture);

			Left -= BlockSize;
			Start += BlockSize;
		}
	}

	// Central part
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x + cw, y + ch, x + w - cw, y + h - ch), FCanvasRect(u0 + cw, v0 + ch, u1 - cw, v1 - ch), Texture);
	}
}
