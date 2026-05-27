// ----------------------------------------------------------------
// File: ui_stylesheet.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/filestream.h>
#include <framework/base/cpu/numericlimits.h>
#include <framework/base/container/propertyutil.h>
#include <framework/graphics/util/atlaspacker.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/graphics/gpu/gpu_context.h>
#include "ui_stylesheet.h"

static const char* g_aSizeRuleEnumStrings[] = { "fill", "auto", "auto_vertical", "auto_horizontal", nullptr };
static const char* g_aAnimationFlagStrings[] = { "fade", "width", "height", nullptr };
static const char* g_aTextStyleFlagStrings[] = { "align_center", "align_right", "wordwrap" };
static const char* g_aVerticalAlignmentEnumStrings[] = { "above", "top", "center", "bottom", "below", nullptr };
static const char* g_aHorizontalAlignmentEnumStrings[] = { "left_of", "left", "center", "right", "right_of" , nullptr };
static const char* g_aFontHintingEnumStrings[] = { "none", "normal", "light", nullptr };

const FHashKey F_UI_COLOR_SELECTION = "SELECTION";
const FHashKey F_UI_COLOR_SELECTION_INACTIVE = "SELECTIONINACTIVE";
const FHashKey F_UI_COLOR_DROPTARGET_VALID = "DROPTARGETVALID";
const FHashKey F_UI_COLOR_DROPTARGET_INVALID = "DROPTARGETINVALID";

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::Load(const FPropertyMapHashKey& Properties)
{
	const char* ppBrushTypeTable[] = { "image", "tile", "slice", "frame", "outer_frame", nullptr };

	m_Type = Properties.ParseEnum<FStyleBrush::LType>("TYPE", ppBrushTypeTable, FStyleBrush::TYPE_SLICE);
	m_Color = Properties.ReturnPropertyValue<vec4>("COLOR", vec4(1.0f));
	m_Offset = Properties.ReturnPropertyValue<ivec2>("OFFSET", ivec2(0, 0));
	m_TextureMargin = FPropertyUtil::ParseMargin(Properties, FHashKey("MARGIN"), FCanvasMargin(0));
	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VERTICALALIGNMENT", g_aVerticalAlignmentEnumStrings, F_RECT_VALIGN_TOP);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HORIZONTALALIGNMENT", g_aHorizontalAlignmentEnumStrings, F_RECT_HALIGN_LEFT);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::Paint(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	if (!m_pTexture)
		return;

	switch (m_Type)
	{
	case TYPE_IMAGE:
		PaintImage(pCanvas, Rect, Color);
		break;
	case TYPE_TILE:
		PaintTile(pCanvas, Rect, Color);
		break;
	case TYPE_SLICE:
		PaintSlice(pCanvas, Rect, Color);
		break;
	case TYPE_FRAME:
		PaintFrame(pCanvas, Rect, Color);
		break;
	case TYPE_OUTER_FRAME:
		PaintOuterFrame(pCanvas, Rect, Color);
		break;
	default:
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Function:	PaintTile
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintTile(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	pCanvas->PaintTextureTiled(Rect, m_TextureRect.GetTranslated(m_Offset), m_pTexture, m_Color * Color);
}

// ----------------------------------------------------------------
// Function:	PaintImage
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintImage(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	FCanvasRect AlignedRect = m_TextureRect;
	AlignedRect.Align(Rect, m_HorizontalAlignment, m_VerticalAlignment);

	pCanvas->PaintTextureStretched(AlignedRect, m_TextureRect.GetTranslated(m_Offset), m_pTexture, m_Color * Color);
}

// ----------------------------------------------------------------
// Function:	PaintSlice
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintSlice(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	PaintSliceInternal(pCanvas, Rect.GetTranslated(m_Offset), Color, true);
}

// ----------------------------------------------------------------
// Function:	PaintFrame
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintFrame(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	PaintSliceInternal(pCanvas, Rect.GetTranslated(m_Offset), Color, false);
}

// ----------------------------------------------------------------
// Function:	PaintOuterFrame
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintOuterFrame(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	FCanvasRect OuterRect = Rect;
	OuterRect += m_TextureMargin;
	OuterRect.Translate(m_Offset);

	PaintSliceInternal(pCanvas, OuterRect, Color, false);
}

// ----------------------------------------------------------------
// Function:	PaintSliceInternal
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintSliceInternal(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color, bool bMiddle) const
{
	const FGpuBlendMode BlendMode = F_GPU_BLENDMODE_ALPHABLEND;

	const int x = Rect.GetTopLeftPosition().x;
	const int y = Rect.GetTopLeftPosition().y;
	const int w = Rect.GetWidth();
	const int h = Rect.GetHeight();
	const int u0 = m_TextureRect.GetLeft();
	const int u1 = m_TextureRect.GetRight();
	const int v0 = m_TextureRect.GetTop();
	const int v1 = m_TextureRect.GetBottom();
	const int TopM = m_TextureMargin.GetTop();
	const int LeftM = m_TextureMargin.GetLeft();
	const int RightM = m_TextureMargin.GetRight();
	const int BottomM = m_TextureMargin.GetBottom();

	const FColor32 CombinedColor = m_Color * Color;

	// Corners
	if (LeftM || TopM || RightM || BottomM)
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x, y, x + LeftM, y + TopM), FCanvasRect(u0, v0, u0 + LeftM, v0 + TopM), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - RightM, y, x + w, y + TopM), FCanvasRect(u1 - RightM, v0, u1, v0 + TopM), m_pTexture, CombinedColor, BlendMode);

		pCanvas->PaintTextureStretched(FCanvasRect(x, y + h - BottomM, x + LeftM, y + h), FCanvasRect(u0, v1 - BottomM, u0 + LeftM, v1), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - RightM, y + h - BottomM, x + w, y + h), FCanvasRect(u1 - RightM, v1 - BottomM, u1, v1), m_pTexture, CombinedColor, BlendMode);
	}

	// Stretch horizontal sides
	{
		const int Start = x + LeftM;
		const int Width = w - LeftM - RightM;

		pCanvas->PaintTextureStretched(FCanvasRect(Start, y, Start + Width, y + TopM), FCanvasRect(u0 + LeftM, v0, u1 - RightM, v0 + TopM), m_pTexture, CombinedColor, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(Start, y + h - BottomM, Start + Width, y + h), FCanvasRect(u0 + LeftM, v1 - BottomM, u1 - RightM, v1), m_pTexture, CombinedColor, BlendMode);
	}

	// Stretch vertical sides
	{
		const int Start = y + TopM;
		const int Height = h - TopM - BottomM;

		pCanvas->PaintTextureStretched(FCanvasRect(x, Start, x + LeftM, Start + Height), FCanvasRect(u0, v0 + TopM, u0 + LeftM, v1 - BottomM), m_pTexture, CombinedColor);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - RightM, Start, x + w, Start + Height), FCanvasRect(u1 - RightM, v0 + TopM, u1, v1 - BottomM), m_pTexture, CombinedColor);
	}

	// Middle
	if (bMiddle)
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x + LeftM, y + TopM, x + w - RightM, y + h - BottomM), FCanvasRect(u0 + LeftM, v0 + TopM, u1 - RightM, v1 - BottomM), m_pTexture, CombinedColor);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FStyle
// Description:	N/A
// ----------------------------------------------------------------
FStyle::FStyle()
{
	m_SizeRule = SIZERULE_FILL;
	m_FontName = "DEFAULT";
	m_TextColor = "TEXTDEFAULT";
	m_VerticalAlignment = F_RECT_VALIGN_TOP;
	m_HorizontalAlignment = F_RECT_HALIGN_LEFT;
	m_AnimDuration = 0.2f;
	m_FixedWidth = 0;
	m_FixedHeight = 0;
	m_MinWidth = 0;
	m_MinHeight = 0;
	m_MaxWidth = FNumericLimits<uint16>::GetMax();
	m_MaxHeight = FNumericLimits<uint16>::GetMax();
}

// ----------------------------------------------------------------
// Function:	~FStyle
// Description:	N/A
// ----------------------------------------------------------------
FStyle::~FStyle()
{
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
void FStyle::Load(const FPropertyMapHashKey& Properties)
{
	const FCanvasMargin DefaultMargin;

	Properties.ParseFlags("ANIMATION", g_aAnimationFlagStrings, m_Animation);
	Properties.ParseFlags("TEXTSTYLE", g_aTextStyleFlagStrings, m_TextStyle);

	m_Margin = FPropertyUtil::ParseMargin(Properties, FHashKey("MARGIN"), DefaultMargin);
	m_Border = FPropertyUtil::ParseMargin(Properties, FHashKey("BORDER"), DefaultMargin);
	m_Padding = FPropertyUtil::ParseMargin(Properties, FHashKey("PADDING"), DefaultMargin);

	m_SizeRule = Properties.ParseEnum<LSizeRule>("SIZERULE", g_aSizeRuleEnumStrings, m_SizeRule);
	m_FontName = Properties.ReturnPropertyValue<FString>("FONT", "DEFAULT");
	m_BrushName = Properties.ReturnPropertyValue<FString>("BRUSH", "");
	m_ShadowBrushName = Properties.ReturnPropertyValue<FString>("SHADOWBRUSH", "");
	m_TextColor = Properties.ReturnPropertyValue<FString>("TEXTCOLOR", "TEXTDEFAULT");
	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VERTICALALIGNMENT", g_aVerticalAlignmentEnumStrings, m_VerticalAlignment);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HORIZONTALALIGNMENT", g_aHorizontalAlignmentEnumStrings, m_HorizontalAlignment);
	m_AnimDuration = Properties.ReturnPropertyValue("ANIMDURATION", m_AnimDuration);
	m_FixedWidth = Properties.ReturnPropertyValue("FIXEDWIDTH", 0);
	m_FixedHeight = Properties.ReturnPropertyValue("FIXEDHEIGHT", 0);
	m_MinWidth = Properties.ReturnPropertyValue("MINWIDTH", 0);
	m_MinHeight = Properties.ReturnPropertyValue("MINHEIGHT", 0);
	m_MaxWidth = Properties.ReturnPropertyValue("MAXWIDTH", (int)FNumericLimits<uint16>::GetMax());
	m_MaxHeight = Properties.ReturnPropertyValue("MAXHEIGHT", (int)FNumericLimits<uint16>::GetMax());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
bool FStyleSheet::Load(FGpuContext* pContext, const FString& Filename, LBitmapLoader pfnBitmapLoader, LTypeFaceLoader pfnTypeFaceLoader)
{
	FPropertyMapHashKey Properties;

	if (!FPropertyUtil::ParseText(Filename, Properties))
		return false;

	m_Styles.Clear();
	m_Brushes.Clear();

	const char* ppGlobalStyleFlagStrings[] = { "animate", nullptr };
	Properties.ParseFlags("FLAGS", ppGlobalStyleFlagStrings, m_Flags);

	// Load color palette
	{
		const FPropertyMapHashKey& Palette = Properties.GetMap("PALETTE");
		ivec4 Color;

		for (auto It = Palette.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsProperty());
			const auto& Property = It->GetProperty();
			F_VERIFY(Property.GetValue(Color));
			m_ColorPalette[It.GetKey()] = Color;
		}
	}

	// Load typefaces
	{
		const FPropertyMapHashKey& FontProperties = Properties.GetMap("FONTS");

		for (auto It = FontProperties.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsMap());
			const auto& Map = It->GetMap();

			FString TypeFaceFilename;
			if (!Map.GetPropertyValue("FILENAME", TypeFaceFilename))
				continue;

			int Size;
			if (!Map.GetPropertyValue("SIZE", Size))
				continue;

			auto TypeFace = pfnTypeFaceLoader(TypeFaceFilename);
			if (!TypeFace)
				continue;

			const FFontHinting Hinting = Map.ParseEnum<FFontHinting>("HINTING", g_aFontHintingEnumStrings, FFontHinting::NORMAL);

			m_Fonts[It.GetKey()] = TypeFace->GetFont(Size, Hinting);
		}
	}

	// Load brushes
	{
		FBitmap BrushBitmap;
		FBitmap PackedBitmap;
		PackedBitmap.Create(FBitmap::FMT_RGBA8, 512, 512);

		FAtlasPacker Packer(PackedBitmap.GetDimensions());

		const FPropertyMapHashKey& Brushes = Properties.GetMap("BRUSHES");
		for (auto It = Brushes.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsMap());

			const FPropertyMapHashKey& BrushProperties = It->GetMap();

			FStyleBrush Brush;
			FString BitmapFile;

			// Load brush image
			if (BrushProperties.GetPropertyValue("BITMAP", BitmapFile) && pfnBitmapLoader(BitmapFile, BrushBitmap))
			{
				const ivec2 BrushDimensions = BrushBitmap.GetDimensions();
				ivec2 BrushPosition;

				if (!Packer.Pack(BrushDimensions, BrushPosition))
				{
					FLog::Print("[FStyleSheet] UI brush image does not fit in the brush atlas\n");
					continue;
				}

				BrushBitmap.Blit(PackedBitmap, ivec2(0, 0), BrushPosition, BrushDimensions);

				Brush.Load(BrushProperties);
				Brush.m_TextureRect = FCanvasRect::SizeConstruct(BrushPosition, BrushDimensions);

				m_Brushes[It.GetKey()] = Brush;
			}
		}

		//PackedBitmap.Write("ui_texture.bmp");

		// Create texture with all packed brushes
		FGpuTextureDesc Desc;
		Desc.LoadBitmap(PackedBitmap, false);
		m_Texture.Reset(pContext->CreateTexture(Desc));

		// Set texture pointer on all brushes
		for (auto It = m_Brushes.GetIterator(); It.IsValid(); ++It)
			It->m_pTexture = m_Texture.GetPtr();
	}

	// Load styles
	{
		const FPropertyMapHashKey& Styles = Properties.GetMap("STYLES");
		for (auto It = Styles.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsMap());

			FStyle Style;
			Style.Load(It->GetMap());

			m_Styles[It.GetKey()] = Style;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	PaintBrush
// Description:	N/A
// ----------------------------------------------------------------
void FStyleSheet::PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect& Rect, const FColor32& Color) const
{
	FindBrush(NameHash).Paint(pCanvas, Rect, Color);
}

// ----------------------------------------------------------------
// Function:	PaintBrush
// Description:	N/A
// ----------------------------------------------------------------
void FStyleSheet::PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const ivec2& Position, const FColor32& Color) const
{
	const FStyleBrush& Brush = FindBrush(NameHash);

	// Create a rectangle centered around the position
	const int BrushWidth = Brush.GetWidth();
	const int BrushHeight = Brush.GetHeight();
	FCanvasRect Rect = FCanvasRect::SizeConstruct(Position.x - (BrushWidth & ~1) / 2, Position.y - (BrushHeight & ~1) / 2, BrushWidth, BrushHeight);

	// Paint brush
	Brush.Paint(pCanvas, Rect, Color);
}

// ----------------------------------------------------------------
// Function:	FindBrush
// Description:	N/A
// ----------------------------------------------------------------
const FStyleBrush& FStyleSheet::FindBrush(const FHashKey& NameHash) const
{
	auto It = m_Brushes.Find(NameHash);
	if (It.IsValid())
		return *It;

	static const FStyleBrush Dummy{};
	return Dummy;
}

// ----------------------------------------------------------------
// Function:	FindStyle
// Description:	N/A
// ----------------------------------------------------------------
const FStyle& FStyleSheet::FindStyle(const FHashKey& NameHash) const
{
	if (NameHash.IsValidKey())
	{
		auto It = m_Styles.Find(NameHash);
		if (It.IsValid())
			return *It;
	}

	static const FStyle Dummy;
	return Dummy;
}

// ----------------------------------------------------------------
// Function:	GetFont
// Description:	N/A
// ----------------------------------------------------------------
FFont* FStyleSheet::GetFont(const FStyle& Style) const
{
	return m_Fonts[Style.m_FontName];
}
