// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_stylesheet.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/adt/propertyutil.h>
#include <framework/graphics/util/atlaspacker.h>
#include <framework/graphics/raster/image.h>
#include "ui_stylesheet.h"

static const char* g_SizeRuleEnumStr[] = { "auto", "fill", nullptr };
static const char* g_VerticalAlignmentEnumStr[] = { "top", "center", "bottom", nullptr };
static const char* g_HorizontalAlignmentEnumStr[] = { "left", "center", "right" , nullptr };

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Paint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIBrush::Paint(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	if (!m_pTexture)
		return;

	switch (m_Type)
	{
	case F_UI_BRUSHTYPE_TILED:
		PaintTiled(pCanvas, Rect, Color);
		break;
	case F_UI_BRUSHTYPE_STRECHED:
		PaintStreched(pCanvas, Rect, Color);
		break;
	case F_UI_BRUSHTYPE_CENTERED:
		PaintCentered(pCanvas, Rect, Color);
		break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintTiled
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIBrush::PaintTiled(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	pCanvas->PaintTextureTiled(Rect, m_TextureRect, m_pTexture, m_Color * Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintCentered
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIBrush::PaintCentered(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	FCanvasRect AlignedRect = m_TextureRect;
	AlignedRect.Align(Rect, F_RECT_HALIGN_CENTER, F_RECT_VALIGN_CENTER);

	pCanvas->PaintTexture(AlignedRect, m_TextureRect, m_pTexture, m_Color * Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintStreched
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIBrush::PaintStreched(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	if (!m_pTexture)
		return;

	FRenderDriverBlendMode BlendMode = F_RENDER_BLENDMODE_ALPHABLEND;

	int x = Rect.GetTopLeftPosition().x;
	int y = Rect.GetTopLeftPosition().y;
	int w = Rect.GetWidth();
	int h = Rect.GetHeight();
	int u0 = m_TextureRect.GetLeft();
	int u1 = m_TextureRect.GetRight();
	int v0 = m_TextureRect.GetTop();
	int v1 = m_TextureRect.GetBottom();
	int TopM = m_TextureMargin.m_Top;
	int LeftM = m_TextureMargin.m_Left;
	int RightM = m_TextureMargin.m_Right;
	int BottomM = m_TextureMargin.m_Bottom;

	FColor32 CombinedColor = m_Color * Color;

	// Start and end parts
	if (LeftM || TopM || RightM || BottomM)
	{
		pCanvas->PaintTexture(FCanvasRect(x, y, x + LeftM, y + TopM), FCanvasRect(u0, v0, u0 + LeftM, v0 + TopM), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(x + w - RightM, y, x + w, y + TopM), FCanvasRect(u1 - RightM, v0, u1, v0 + TopM), m_pTexture, CombinedColor, BlendMode);

		pCanvas->PaintTexture(FCanvasRect(x, y + h - BottomM, x + LeftM, y + h), FCanvasRect(u0, v1 - BottomM, u0 + LeftM, v1), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(x + w - RightM, y + h - BottomM, x + w, y + h), FCanvasRect(u1 - RightM, v1 - BottomM, u1, v1), m_pTexture, CombinedColor, BlendMode);
	}

	// Horizontal tile
	{
		int Start = x + LeftM;
		int Width = w - LeftM - RightM;

		pCanvas->PaintTexture(FCanvasRect(Start, y, Start + Width, y + TopM), FCanvasRect(u0 + LeftM, v0, u1 - RightM, v0 + TopM), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTexture(FCanvasRect(Start, y + h - BottomM, Start + Width, y + h), FCanvasRect(u0 + LeftM, v1 - BottomM, u1 - RightM, v1), m_pTexture, CombinedColor, BlendMode);
	}

	// Vertical tile
	{
		int Start = y + TopM;
		int Height = h - TopM - BottomM;

		pCanvas->PaintTexture(FCanvasRect(x, Start, x + LeftM, Start + Height), FCanvasRect(u0, v0 + TopM, u0 + LeftM, v1 - BottomM), m_pTexture, CombinedColor);
		pCanvas->PaintTexture(FCanvasRect(x + w - RightM, Start, x + w, Start + Height), FCanvasRect(u1 - RightM, v0 + TopM, u1, v1 - BottomM), m_pTexture, CombinedColor);
	}

	// Central part
	{
		pCanvas->PaintTexture(FCanvasRect(x + LeftM, y + TopM, x + w - RightM, y + h - BottomM), FCanvasRect(u0 + LeftM, v0 + TopM, u1 - RightM, v1 - BottomM), m_pTexture, CombinedColor);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FStyle::FStyle()
{
	m_pFont = nullptr;
	m_SizeRule = SIZERULE_FILL;
	m_BrushName = F_HASH32_EMPTYSTRING;
	m_FixedWidth = 0;
	m_FixedHeight = 0;
	m_VerticalAlignment = F_RECT_VALIGN_TOP;
	m_HorizontalAlignment = F_RECT_HALIGN_LEFT;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FStyle::~FStyle()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStyle::Load(const FPropertyTreeHashKey& Properties)
{
	const FCanvasMargin DefaultMargin;

	m_Margin = FPropertyUtil::ParseMargin(Properties, FHashKey("MARGIN"), DefaultMargin);
	m_Border = FPropertyUtil::ParseMargin(Properties, FHashKey("BORDER"), DefaultMargin);
	m_Padding = FPropertyUtil::ParseMargin(Properties, FHashKey("PADDING"), DefaultMargin);

	m_SizeRule = Properties.ParseEnum<LSizeRule>("SIZERULE", g_SizeRuleEnumStr, m_SizeRule);
	m_BrushName = Properties.GetValue<FString>("BRUSH", "");
	m_FixedWidth = Properties.GetValue("FIXEDWIDTH", 0);
	m_FixedHeight = Properties.GetValue("FIXEDHEIGHT", 0);
	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VERTICALALIGNMENT", g_VerticalAlignmentEnumStr, m_VerticalAlignment, F_RECT_VALIGN_TOP);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HORIZONTALALIGNMENT", g_HorizontalAlignmentEnumStr, m_HorizontalAlignment, F_RECT_HALIGN_LEFT);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FStyleSheet::Load(const FString& Filename, LImageLoader pfnImageLoader, LTypeFaceLoader pfnTypeFaceLoader)
{
	FPropertyTreeHashKey Properties;
	FBlockFileReader Reader(Filename);

	if (!FPropertyUtil::LoadText(Reader, Properties))
		return false;

	m_Styles.Clear();
	m_Brushes.Clear();

	// Load color palette
	{
		const FPropertyTreeHashKey& Palette = Properties.GetContainer("PALETTE");
		const ivec4 MissingColor(255, 0, 255);

		m_ColorPalette[F_UI_COLOR_TEXT] = Palette.GetValue("TEXT", MissingColor);
		m_ColorPalette[F_UI_COLOR_HIGHLIGHT] = Palette.GetValue("HIGHLIGHT", MissingColor);
		m_ColorPalette[F_UI_COLOR_SELECTION] = Palette.GetValue("SELECTION", MissingColor);
		m_ColorPalette[F_UI_COLOR_SELECTION_INACTIVE] = Palette.GetValue("SELECTIONINACTIVE", MissingColor);
	}

	// Load typefaces
	{
		const FPropertyTreeHashKey& TypeFaceProperties = Properties.GetContainer("TYPEFACE");

		m_TypeFaces[F_UI_TYPEFACE_CUSTOM0] = pfnTypeFaceLoader( TypeFaceProperties.GetValue<FString>("CUSTOM1", "") );
		m_TypeFaces[F_UI_TYPEFACE_CUSTOM1] = pfnTypeFaceLoader( TypeFaceProperties.GetValue<FString>("CUSTOM2", "") );
		m_TypeFaces[F_UI_TYPEFACE_CUSTOM2] = pfnTypeFaceLoader( TypeFaceProperties.GetValue<FString>("CUSTOM3", "") );
		m_TypeFaces[F_UI_TYPEFACE_DEFAULT] = pfnTypeFaceLoader( TypeFaceProperties.GetValue<FString>("DEFAULT", "") );
		m_TypeFaces[F_UI_TYPEFACE_DEFAULT_BOLD] = pfnTypeFaceLoader( TypeFaceProperties.GetValue<FString>("DEFAULTBOLD", "") );

		m_DefaultFontSize = TypeFaceProperties.GetValue<int32>("DEFAULTSIZE", 11);
	}

	// Load brushes
	{
		const char* ppBrushTypeTable[] = { "tiled", "streched", "centered" };

		FImage BrushImage;
		FImage PackedImage;
		PackedImage.Create(FImage::FMT_RGBA8, 512, 512);

		FAtlasPacker Packer(PackedImage);

		const FPropertyTreeHashKey& BrushProperties = Properties.GetContainer("BRUSHES");
		for (FPropertyTreeHashKey::LConstContainerIterator It = BrushProperties.GetContainerIterator(); It; ++It)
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
					FTraceMessage("[FStyleSheet] UI brush image does not fit in the brush atlas\n");
					continue;
				}

				BrushImage.Blit(PackedImage, ivec2(0, 0), BrushPosition, BrushDimensions);

				Brush.m_Type = Properties.ParseEnum<FUIBrushType>("TYPE", ppBrushTypeTable, F_UI_BRUSHTYPE_STRECHED);
				Brush.m_pTexture = &m_Texture;
				Brush.m_Color = Properties.GetValue<vec4>("COLOR", vec4(1.0f));
				Brush.m_TextureRect = FCanvasRect::SizeConstruct(BrushPosition, BrushDimensions);
				Brush.m_TextureMargin = FPropertyUtil::ParseMargin(Properties, FHashKey("MARGIN"), FCanvasMargin(0));

				m_Brushes[It.GetKey()] = Brush;
			}
		}

		//PackedImage.Save("ui_texture.bmp");

		// Create texture with all packed brushes
		m_Texture.Create(PackedImage, F_RENDER_TEXTURE_FILTER_NEAREST, F_RENDER_TEXTURE_CLAMP_EDGE);
	}

	// Load styles
	{
		const FPropertyTreeHashKey& TypeFaceProperties = Properties.GetContainer("STYLES");
		for (FPropertyTreeHashKey::LConstContainerIterator It = TypeFaceProperties.GetContainerIterator(); It; ++It)
		{
			const FPropertyTreeHashKey& Properties = **It;

			FStyle Style;
			Style.Load(Properties);

			m_Styles[It.GetKey()] = Style;
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintBrush
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FStyleSheet::PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect& Rect, const FColor32& Color) const
{
	FindBrush(NameHash).Paint(pCanvas, Rect, Color);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FUIBrush& FStyleSheet::FindBrush(const FHashKey& NameHash) const
{
	FMap<uint32, FUIBrush>::LConstIterator It = m_Brushes.Find(NameHash);
	if (It)
		return *It;

	static const FUIBrush Dummy;
	return Dummy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FStyle& FStyleSheet::FindStyle(const FHashKey& NameHash) const
{
	if (NameHash != F_HASH32_EMPTYSTRING)
	{
		FMap<uint32, FStyle>::LConstIterator It = m_Styles.Find(NameHash);
		if (It)
			return *It;
	}

	static const FStyle Dummy;
	return Dummy;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFont
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FFont> FStyleSheet::GetFont(FUITypeFace TypeFace, int Size) const
{
	Size = Size > 0 ? Size : m_DefaultFontSize;
	return m_TypeFaces[TypeFace]->GetFont(Size);
}
