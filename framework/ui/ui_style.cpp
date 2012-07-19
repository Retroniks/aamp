// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_style.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/adt/propertyutil.h>
#include <framework/graphics/util/atlaspacker.h>
#include <framework/graphics/raster/image.h>
#include "ui_style.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Paint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIBrush::Paint(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	switch (m_Type)
	{
	case F_UI_BRUSHTYPE_STRECHED_WITH_MARGIN:
		PaintStrechedWithMargin(pCanvas, Rect, Color);
		break;
	case F_UI_BRUSHTYPE_CENTERED:
		PaintCentered(pCanvas, Rect, Color);
		break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintCentered
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIBrush::PaintCentered(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	FCanvasRect TextureRect = m_TextureRect;
	TextureRect.Align(Rect, F_RECT_HALIGN_CENTER, F_RECT_VALIGN_CENTER);

	pCanvas->PaintTexture(TextureRect, m_TextureRect, m_pTexture, m_Color * Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintStrechedWithMargin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIBrush::PaintStrechedWithMargin(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	if (!m_pTexture)
		return;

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

	FColor32 CombinedColor = m_Color * Color;

	// Start and end parts
	if (cw || ch)
	{
		pCanvas->PaintTexture(FCanvasRect(x, y, x + cw, y + ch), FCanvasRect(u0, v0, u0 + cw, v0 + ch), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(x + w - cw, y, x + w, y + ch), FCanvasRect(u1 - cw, v0, u1, v0 + ch), m_pTexture, CombinedColor, BlendMode);

		pCanvas->PaintTexture(FCanvasRect(x, y + h - ch, x + cw, y + h), FCanvasRect(u0, v1 - ch, u0 + cw, v1), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(x + w - cw, y + h - ch, x + w, y + h), FCanvasRect(u1 - cw, v1 - ch, u1, v1), m_pTexture, CombinedColor, BlendMode);
	}

	// Horizontal tile
	{
		int Start = x + cw;
		int Left = w - 2*cw;
		//int MaxBlockSize = u1 - u0 - 2*cw;

		//while (Left > 0)
		//{
		//	int BlockSize = FMin(MaxBlockSize, Left);

		//	pCanvas->PaintTexture(FCanvasRect(Start, y, Start + BlockSize, y + ch), FCanvasRect(u0 + cw, v0, u0 + cw + BlockSize, v0 + ch), m_pTexture, CombinedColor, BlendMode);
		//	pCanvas->PaintTexture(FCanvasRect(Start, y + h - ch, Start + BlockSize, y + h), FCanvasRect(u0 + cw, v1 - ch, u0 + cw + BlockSize, v1), m_pTexture, CombinedColor, BlendMode);

		//	Left -= BlockSize;
		//	Start += BlockSize;
		//}
		pCanvas->PaintTexture(FCanvasRect(Start, y, Start + Left, y + ch), FCanvasRect(u0 + cw, v0, u1 - cw, v0 + ch), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(Start, y + h - ch, Start + Left, y + h), FCanvasRect(u0 + cw, v1 - ch, u1 - cw, v1), m_pTexture, CombinedColor, BlendMode);
	}

	// Vertical tile
	{
		int Start = y + ch;
		int Left = h - 2*ch;
		int MaxBlockSize = v1 - v0 - 2*ch;

		//while (Left > 0)
		//{
		//	int BlockSize = FMin(MaxBlockSize, Left);

		//	pCanvas->PaintTexture(FCanvasRect(x, Start, x + cw, Start + BlockSize), FCanvasRect(u0, v0 + ch, u0 + cw, v0 + ch + BlockSize), m_pTexture, CombinedColor);
		//	pCanvas->PaintTexture(FCanvasRect(x + w - cw, Start, x + w, Start + BlockSize), FCanvasRect(u1 - cw, v0 + ch, u1, v0 + ch + BlockSize), m_pTexture, CombinedColor);

		//	Left -= BlockSize;
		//	Start += BlockSize;
		//}

		pCanvas->PaintTexture(FCanvasRect(x, Start, x + cw, Start + Left), FCanvasRect(u0, v0 + ch, u0 + cw, v1 - ch), m_pTexture, CombinedColor);
		pCanvas->PaintTexture(FCanvasRect(x + w - cw, Start, x + w, Start + Left), FCanvasRect(u1 - cw, v0 + ch, u1, v1 - ch), m_pTexture, CombinedColor);
	}

	// Central part
	{
		pCanvas->PaintTexture(FCanvasRect(x + cw, y + ch, x + w - cw, y + h - ch), FCanvasRect(u0 + cw, v0 + ch, u1 - cw, v1 - ch), m_pTexture, CombinedColor);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FUIStyle::Load(const FString& Filename, LImageLoader pfnImageLoader, LTypeFaceLoader pfnTypeFaceLoader)
{
	FPropertyTreeHashKey Properties;
	FBlockFileReader Reader(Filename);

	if (!FPropertyUtil::LoadText(Reader, Properties))
		return false;

	// Read color palette
	{
		const FPropertyTreeHashKey& Palette = Properties.GetContainer("PALETTE");
		const ivec4 MissingColor(255, 0, 255);

		m_ColorPalette[F_UI_COLOR_TEXT] = Palette.GetValue("TEXT", MissingColor);
		m_ColorPalette[F_UI_COLOR_HIGHLIGHT] = Palette.GetValue("HIGHLIGHT", MissingColor);
		m_ColorPalette[F_UI_COLOR_SELECTION] = Palette.GetValue("SELECTION", MissingColor);
		m_ColorPalette[F_UI_COLOR_SELECTION_INACTIVE] = Palette.GetValue("SELECTIONINACTIVE", MissingColor);
	}

	// Load fonts
	{
		const FPropertyTreeHashKey& FontProperties = Properties.GetContainer("FONT");

		m_TypeFaces[F_UI_TYPEFACE_CUSTOM0] = pfnTypeFaceLoader( FontProperties.GetValue<FString>("CUSTOM1", "") );
		m_TypeFaces[F_UI_TYPEFACE_CUSTOM1] = pfnTypeFaceLoader( FontProperties.GetValue<FString>("CUSTOM2", "") );
		m_TypeFaces[F_UI_TYPEFACE_CUSTOM2] = pfnTypeFaceLoader( FontProperties.GetValue<FString>("CUSTOM3", "") );
		m_TypeFaces[F_UI_TYPEFACE_DEFAULT] = pfnTypeFaceLoader( FontProperties.GetValue<FString>("DEFAULT", "") );
		m_TypeFaces[F_UI_TYPEFACE_DEFAULT_BOLD] = pfnTypeFaceLoader( FontProperties.GetValue<FString>("DEFAULTBOLD", "") );

		m_DefaultFontSize = FontProperties.GetValue<int32>("DEFAULTSIZE", 11);
	}

	// Load brush
	{
		const char* ppBrushTypeTable[] = { "streched_with_margin", "centered" };

		FImage BrushImage;
		FImage PackedImage;
		PackedImage.Create(FImage::FMT_RGBA8, 512, 512);

		FAtlasPacker Packer(PackedImage);

		const FPropertyTreeHashKey& ImageProperties = Properties.GetContainer("IMAGE");
		for (FPropertyTreeHashKey::LConstContainerIterator It = ImageProperties.GetContainerIterator(); It; ++It)
		{
			const FPropertyTreeHashKey& Properties = **It;

			FUIBrush Brush;
			FString ImageFile;
			
			Properties.GetValue("IMAGE", ImageFile);

			// Load brush image
			if (pfnImageLoader(ImageFile, BrushImage))
			{
				ivec2 BrushPosition;
				ivec2 BrushDimensions = BrushImage.GetDimensions();
				
				if (!Packer.Pack(BrushDimensions, BrushPosition))
				{
					FTraceMessage("[FUIStyle] UI brush image does not fit in the brush atlas\n");
					continue;
				}

				BrushImage.Blit(PackedImage, ivec2(0, 0), BrushPosition, BrushDimensions);

				Brush.m_Type = Properties.ParseEnum<FUIBrushType>("TYPE", ppBrushTypeTable, F_UI_BRUSHTYPE_STRECHED_WITH_MARGIN);
				Brush.m_pTexture = &m_Texture;
				Brush.m_Color = Properties.GetValue<vec4>("COLOR", vec4(1.0f));
				Brush.m_TextureRect = FCanvasRect::SizeConstruct(BrushPosition, BrushDimensions);
				Brush.m_TextureMargin = FPropertyUtil::GetMargin(Properties, FHashKey("MARGIN"), FCanvasMargin(0));

				m_Brushes[It.GetKey()] = Brush;
			}
		}

		//PackedImage.Save("ui_texture.bmp");
		
		// Create texture with all packed brushes
		m_Texture.Create(PackedImage, F_RENDER_TEXTURE_FILTER_NEAREST, F_RENDER_TEXTURE_CLAMP_EDGE);
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintBrush
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIStyle::PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect& Rect, const FColor32& Color) const
{
	FindBrush(NameHash)->Paint(pCanvas, Rect, Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FUIBrush* FUIStyle::FindBrush(const FHashKey& NameHash) const
{
	FMap<uint32, FUIBrush>::LConstIterator It = m_Brushes.Find(NameHash);
	if (It)
		return &*It;

	static const FUIBrush Dummy;
	return &Dummy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FFont> FUIStyle::GetFont(FUITypeFace TypeFace, int Size) const
{
	Size = Size > 0 ? Size : m_DefaultFontSize;
	return m_TypeFaces[TypeFace]->GetFont(Size);
}
