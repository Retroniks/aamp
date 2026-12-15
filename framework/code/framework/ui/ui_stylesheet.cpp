// ----------------------------------------------------------------
// File: ui_stylesheet.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/math/math.h>
#include <framework/base/container/propertyutil.h>
#include <framework/graphics/util/atlaspacker.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/graphics/gpu/gpu_context.h>
#include "ui_stylecolortransform.h"
#include "ui_stylesheet.h"

constexpr const char* STYLE_SIZE_RULE_ENUM_STRINGS[] = { "fill", "auto", "auto_vertical", "auto_horizontal", nullptr };
constexpr const char* STYLE_ANIMATION_FLAG_STRINGS[] = { "fade", "width", "height", nullptr };
constexpr const char* STYLE_TEXT_STYLE_FLAG_STRINGS[] = { "align_center", "align_right", "wordwrap", "dropshadow", "outline", nullptr };
constexpr const char* STYLE_VERTICAL_ALIGNMENT_ENUM_STRINGS[] = { "above", "top", "center", "bottom", "below", nullptr };
constexpr const char* STYLE_HORIZONTAL_ALIGNMENT_ENUM_STRINGS[] = { "left_of", "left", "center", "right", "right_of" , nullptr };
constexpr const char* STYLE_FONT_HINTING_ENUM_STRINGS[] = { "none", "normal", "light", nullptr };
constexpr const char* STYLE_BRUSH_TYPE_STRINGS[] = { "stamp", "tile", "slice", "frame", "outer_frame", "stretch", nullptr };

extern constexpr FHashKey F_UI_COLOR_SELECTION = "Selection";
extern constexpr FHashKey F_UI_COLOR_SELECTION_INACTIVE = "SelectionInactive";
extern constexpr FHashKey F_UI_COLOR_DROPTARGET_VALID = "DropTargetValid";
extern constexpr FHashKey F_UI_COLOR_DROPTARGET_INVALID = "DropTargetInvalid";
extern constexpr FHashKey F_UI_COLOR_TEXT_DISABLED = "TextDisabled";

// Starts at 1 so a cache with generation 0 never matches a sheet
uint32 FStyleSheet::ms_NextGeneration = 1;

// ----------------------------------------------------------------
// Function:	ScaleDisplay
// Description:	N/A
// ----------------------------------------------------------------
static int ScaleDisplay(int Value, int DisplayScale)
{
	if (Value <= 0 || Value == int(FNumericLimits<uint16>::GetMax()))
		return Value;

	return Value * DisplayScale;
}

// ----------------------------------------------------------------
// Function:	ScaleDisplay
// Description:	N/A
// ----------------------------------------------------------------
static int ScaleDisplay(int Value, int DisplayScale, FCanvasMargin::LUnit Unit)
{
	return Unit == FCanvasMargin::UNIT_POINT ? ScaleDisplay(Value, DisplayScale) : Value;
}

// ----------------------------------------------------------------
// Function:	ScaleDisplay
// Description:	N/A
// ----------------------------------------------------------------
static FCanvasMargin ScaleDisplay(const FCanvasMargin& Margin, int DisplayScale)
{
	return FCanvasMargin(
		ScaleDisplay(Margin.GetLeftValue(), DisplayScale, Margin.GetLeftUnit()), Margin.GetLeftUnit(),
		ScaleDisplay(Margin.GetTopValue(), DisplayScale, Margin.GetTopUnit()), Margin.GetTopUnit(),
		ScaleDisplay(Margin.GetRightValue(), DisplayScale, Margin.GetRightUnit()), Margin.GetRightUnit(),
		ScaleDisplay(Margin.GetBottomValue(), DisplayScale, Margin.GetBottomUnit()), Margin.GetBottomUnit()
	);
}

// ----------------------------------------------------------------
// Function:	ScaleBitmapDisplay
// Description:	N/A
// ----------------------------------------------------------------
static int ScaleBitmapDisplay(int Value, int DisplayScale, FCanvasMargin::LUnit Unit)
{
	return Unit == FCanvasMargin::UNIT_POINT ? Value * DisplayScale : Value;
}

// ----------------------------------------------------------------
// Function:	ScaleBitmapDisplay
// Description:	N/A
// ----------------------------------------------------------------
static FCanvasMargin ScaleBitmapDisplay(const FCanvasMargin& Margin, int DisplayScale)
{
	return FCanvasMargin(
		ScaleBitmapDisplay(Margin.GetLeftValue(), DisplayScale, Margin.GetLeftUnit()), Margin.GetLeftUnit(),
		ScaleBitmapDisplay(Margin.GetTopValue(), DisplayScale, Margin.GetTopUnit()), Margin.GetTopUnit(),
		ScaleBitmapDisplay(Margin.GetRightValue(), DisplayScale, Margin.GetRightUnit()), Margin.GetRightUnit(),
		ScaleBitmapDisplay(Margin.GetBottomValue(), DisplayScale, Margin.GetBottomUnit()), Margin.GetBottomUnit()
	);
}

// ----------------------------------------------------------------
// Function:	GetBitmapDisplayScale
// Description:	N/A
// ----------------------------------------------------------------
static int GetBitmapDisplayScale(int DisplayScale)
{
	return FClamp(DisplayScale, 1, 3);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::Load(const FPropertyMapHashKey& Properties, int DisplayScale)
{
	m_Type = Properties.ParseEnum<FStyleBrush::LType>("Type", STYLE_BRUSH_TYPE_STRINGS, FStyleBrush::TYPE_SLICE);
	m_Color = FColor32(Properties.ReturnPropertyValue<ivec4>("Color", ivec4(255)));
	m_Offset = Properties.ReturnPropertyValue<ivec2>("Offset", ivec2(0, 0));
	m_SourceTextureMargin = m_Type == TYPE_STRETCH ? FCanvasMargin(0) : FPropertyUtil::ParseMargin(Properties, FHashKey("Margin"), FCanvasMargin(0));
	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VerticalAlignment", STYLE_VERTICAL_ALIGNMENT_ENUM_STRINGS, F_RECT_VALIGN_TOP);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HorizontalAlignment", STYLE_HORIZONTAL_ALIGNMENT_ENUM_STRINGS, F_RECT_HALIGN_LEFT);
	m_bDisplayScale = Properties.ReturnPropertyValue<bool>("bDisplayScale", true);
	m_DisplayScale = m_bDisplayScale ? GetBitmapDisplayScale(DisplayScale) : 1;
	m_TextureMargin = ScaleBitmapDisplay(m_SourceTextureMargin, m_DisplayScale);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::Paint(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	if (m_Type == TYPE_COMPOUND)
	{
		for (const FStyleBrush* pChild : m_Children)
			pChild->Paint(pCanvas, Rect, Color);

		return;
	}

	if (m_pTexture != nullptr)
	{
		pCanvas->PushColor(m_Color);

		switch (m_Type)
		{
		case TYPE_STAMP:
			PaintStamp(pCanvas, Rect, Color);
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
		case TYPE_STRETCH:
			PaintStretch(pCanvas, Rect, Color);
			break;
		case TYPE_EMPTY:
			break;
		default:
			F_BREAKPOINT;
		}

		pCanvas->PopColor();
	}
}

// ----------------------------------------------------------------
// Function:	PaintCentered
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintCentered(FCanvas* pCanvas, const ivec2& Position, const FColor32& Color) const
{
	if (m_Type == TYPE_COMPOUND)
	{
		for (const FStyleBrush* pChild : m_Children)
			pChild->PaintCentered(pCanvas, Position, Color);

		return;
	}

	// Create a rectangle centered around the position
	const int BrushWidth = GetWidth();
	const int BrushHeight = GetHeight();
	const FCanvasRect Rect = FCanvasRect::SizeConstruct(Position.x - (BrushWidth & ~1) / 2, Position.y - (BrushHeight & ~1) / 2, BrushWidth, BrushHeight);

	Paint(pCanvas, Rect, Color);
}

// ----------------------------------------------------------------
// Function:	PaintTile
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintTile(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	pCanvas->PaintTextureTiled(Rect, m_TextureRect.GetTranslated(m_Offset), m_pTexture, Color, F_GPU_BLENDMODE_ALPHABLEND, m_DisplayScale);
}

// ----------------------------------------------------------------
// Function:	PaintStamp
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintStamp(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	FCanvasRect AlignedRect = FCanvasRect::SizeConstruct(GetDimensions());
	AlignedRect.Align(Rect, m_HorizontalAlignment, m_VerticalAlignment);

	pCanvas->PaintTextureStretched(AlignedRect, m_TextureRect.GetTranslated(m_Offset), m_pTexture, Color);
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
// Function:	PaintStretch
// Description:	N/A
// ----------------------------------------------------------------
void FStyleBrush::PaintStretch(FCanvas* pCanvas, const FCanvasRect& Rect, const FColor32& Color) const
{
	pCanvas->PaintTextureStretched(Rect.GetTranslated(m_Offset), m_TextureRect, m_pTexture, Color);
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
	const int SrcTopM = m_SourceTextureMargin.GetTop();
	const int SrcLeftM = m_SourceTextureMargin.GetLeft();
	const int SrcRightM = m_SourceTextureMargin.GetRight();
	const int SrcBottomM = m_SourceTextureMargin.GetBottom();

	// Corners
	if (LeftM || TopM || RightM || BottomM)
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x, y, x + LeftM, y + TopM), FCanvasRect(u0, v0, u0 + SrcLeftM, v0 + SrcTopM), m_pTexture, Color, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - RightM, y, x + w, y + TopM), FCanvasRect(u1 - SrcRightM, v0, u1, v0 + SrcTopM), m_pTexture, Color, BlendMode);

		pCanvas->PaintTextureStretched(FCanvasRect(x, y + h - BottomM, x + LeftM, y + h), FCanvasRect(u0, v1 - SrcBottomM, u0 + SrcLeftM, v1), m_pTexture, Color, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - RightM, y + h - BottomM, x + w, y + h), FCanvasRect(u1 - SrcRightM, v1 - SrcBottomM, u1, v1), m_pTexture, Color, BlendMode);
	}

	// Stretch horizontal sides
	{
		const int Start = x + LeftM;
		const int Width = w - LeftM - RightM;

		pCanvas->PaintTextureStretched(FCanvasRect(Start, y, Start + Width, y + TopM), FCanvasRect(u0 + SrcLeftM, v0, u1 - SrcRightM, v0 + SrcTopM), m_pTexture, Color, BlendMode);
		pCanvas->PaintTextureStretched(FCanvasRect(Start, y + h - BottomM, Start + Width, y + h), FCanvasRect(u0 + SrcLeftM, v1 - SrcBottomM, u1 - SrcRightM, v1), m_pTexture, Color, BlendMode);
	}

	// Stretch vertical sides
	{
		const int Start = y + TopM;
		const int Height = h - TopM - BottomM;

		pCanvas->PaintTextureStretched(FCanvasRect(x, Start, x + LeftM, Start + Height), FCanvasRect(u0, v0 + SrcTopM, u0 + SrcLeftM, v1 - SrcBottomM), m_pTexture, Color);
		pCanvas->PaintTextureStretched(FCanvasRect(x + w - RightM, Start, x + w, Start + Height), FCanvasRect(u1 - SrcRightM, v0 + SrcTopM, u1, v1 - SrcBottomM), m_pTexture, Color);
	}

	// Middle
	if (bMiddle)
	{
		pCanvas->PaintTextureStretched(FCanvasRect(x + LeftM, y + TopM, x + w - RightM, y + h - BottomM), FCanvasRect(u0 + SrcLeftM, v0 + SrcTopM, u1 - SrcRightM, v1 - SrcBottomM), m_pTexture, Color);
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
	m_FontName = "Default";
	m_TextColor = "TextDefault";
	m_VerticalAlignment = F_RECT_VALIGN_TOP;
	m_HorizontalAlignment = F_RECT_HALIGN_LEFT;
	m_AnimDuration = FDuration::FromSecondsF64(0.2);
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
void FStyle::Load(const FPropertyMapHashKey& Properties, int DisplayScale)
{
	const FCanvasMargin DefaultMargin;

	Properties.ParseFlags("Animation", STYLE_ANIMATION_FLAG_STRINGS, m_Animation);
	Properties.ParseFlags("TextStyle", STYLE_TEXT_STYLE_FLAG_STRINGS, m_TextStyle);

	m_Margin = ScaleDisplay(FPropertyUtil::ParseMargin(Properties, FHashKey("Margin"), DefaultMargin), DisplayScale);
	m_Border = ScaleDisplay(FPropertyUtil::ParseMargin(Properties, FHashKey("Border"), DefaultMargin), DisplayScale);
	m_Padding = ScaleDisplay(FPropertyUtil::ParseMargin(Properties, FHashKey("Padding"), DefaultMargin), DisplayScale);

	m_SizeRule = Properties.ParseEnum<LSizeRule>("SizeRule", STYLE_SIZE_RULE_ENUM_STRINGS, m_SizeRule);
	m_FontName = Properties.ReturnPropertyValue<FString>("Font", "Default");
	m_BrushName = Properties.ReturnPropertyValue<FString>("Brush", "");
	m_ShadowBrushName = Properties.ReturnPropertyValue<FString>("ShadowBrush", "");
	m_TextColor = Properties.ReturnPropertyValue<FString>("TextColor", "TextDefault");
	m_VerticalAlignment = Properties.ParseEnum<FRectVerticalAlign>("VerticalAlignment", STYLE_VERTICAL_ALIGNMENT_ENUM_STRINGS, m_VerticalAlignment);
	m_HorizontalAlignment = Properties.ParseEnum<FRectHorizontalAlign>("HorizontalAlignment", STYLE_HORIZONTAL_ALIGNMENT_ENUM_STRINGS, m_HorizontalAlignment);
	m_AnimDuration = FDuration::FromSecondsF64(Properties.ReturnPropertyValue("AnimDuration", float32(m_AnimDuration.ToSecondsF64())));
	m_FixedWidth = ScaleDisplay(Properties.ReturnPropertyValue("FixedWidth", 0), DisplayScale);
	m_FixedHeight = ScaleDisplay(Properties.ReturnPropertyValue("FixedHeight", 0), DisplayScale);
	m_MinWidth = ScaleDisplay(Properties.ReturnPropertyValue("MinWidth", 0), DisplayScale);
	m_MinHeight = ScaleDisplay(Properties.ReturnPropertyValue("MinHeight", 0), DisplayScale);
	m_MaxWidth = ScaleDisplay(Properties.ReturnPropertyValue("MaxWidth", int(FNumericLimits<uint16>::GetMax())), DisplayScale);
	m_MaxHeight = ScaleDisplay(Properties.ReturnPropertyValue("MaxHeight", int(FNumericLimits<uint16>::GetMax())), DisplayScale);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FStyleSheet
// Description:	N/A
// ----------------------------------------------------------------
FStyleSheet::FStyleSheet() : m_Generation(ms_NextGeneration++)
{
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
bool FStyleSheet::Load(FGpuContext* pContext, const FString& Filename, LBitmapLoader pfnBitmapLoader, LTypeFaceLoader pfnTypeFaceLoader, int DisplayScale)
{
	FPropertyMapHashKey Properties;

	if (!FPropertyUtil::ParseText(Filename, Properties))
		return false;

	FStyleColorTransform ColorTransform;
	if (!ColorTransform.Load(Properties))
		return false;

	// Styles cached from the previous load refer to the cleared maps
	m_Styles.Clear();
	m_Brushes.Clear();
	m_WidgetProperties.Clear();
	m_Generation = ms_NextGeneration++;

	const char* ppGlobalStyleFlagStrings[] = { "animate", "dropshadow", nullptr };
	Properties.ParseFlags("Flags", ppGlobalStyleFlagStrings, m_Flags);

	// Every style starts from the global defaults and the TextStyle flags of the style can turn them off
	m_DefaultStyle = FStyle();
	m_DefaultStyle.m_TextStyle.Set(FStyle::TEXTSTYLE_DROPSHADOW, m_Flags.IsSet(F_UI_STYLEFLAG_DROPSHADOW));

	// Load color palette
	{
		const FPropertyMapHashKey& Palette = Properties.GetMap("Palette");
		ivec4 Color;

		for (auto It = Palette.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsProperty());
			const auto& Property = It->GetProperty();
			F_VERIFY(Property.GetValue(Color));
			m_ColorPalette[It.GetKey()] = FColor32(Color);
		}
	}

	// Load typefaces
	{
		const FPropertyMapHashKey& FontProperties = Properties.GetMap("Fonts");

		for (auto It = FontProperties.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsMap());
			const auto& Map = It->GetMap();

			FString TypeFaceFilename;
			if (!Map.GetPropertyValue("Filename", TypeFaceFilename))
				continue;

			int Size;
			if (!Map.GetPropertyValue("Size", Size))
				continue;

			auto TypeFace = pfnTypeFaceLoader(TypeFaceFilename);
			if (!TypeFace)
				continue;

			const FFontHinting Hinting = Map.ParseEnum<FFontHinting>("Hinting", STYLE_FONT_HINTING_ENUM_STRINGS, FFontHinting::NORMAL);

			const FSharedPtr<FFont> Font = TypeFace->GetFont(ScaleDisplay(Size, DisplayScale), Hinting);
			if (Font)
				Font->SetLineSpacing(ScaleDisplay(Map.ReturnPropertyValue("LineSpacing", 0), DisplayScale));

			m_Fonts[It.GetKey()] = Font;
		}
	}

	// Load brushes
	{
		const FPropertyMapHashKey& Brushes = Properties.GetMap("Brushes");

		FBitmap BrushBitmap;
		FBitmap PackedBitmap;
		PackedBitmap.Create(FBitmap::FMT_RGBA8_SRGB, 512, 512);
		FAtlasPacker Packer(PackedBitmap.GetDimensions());

		m_Brushes.Reserve(Brushes.GetNumValues());

		// Children of compound brushes by name, resolved to pointers when all brushes are loaded
		struct LCompoundChildren
		{
			FHashKey m_Name;
			FArray<FHashKey> m_ChildNames;
		};
		FArray<LCompoundChildren> CompoundChildren;

		for (auto It = Brushes.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsMap());

			const FPropertyMapHashKey& BrushProperties = It->GetMap();

			FString TypeName;
			BrushProperties.GetPropertyValue("Type", TypeName);

			// An empty brush does nothing
			if (TypeName.CompareCaseInsensitive("empty") == 0)
			{
				FStyleBrush EmptyBrush;
				EmptyBrush.m_Type = FStyleBrush::TYPE_EMPTY;
				m_Brushes[It.GetKey()] = EmptyBrush;
				continue;
			}

			// A compound brush only contains other brushes
			if (TypeName.CompareCaseInsensitive("compound") == 0)
			{
				FArray<FString> ChildNames;
				if (!BrushProperties.GetArrayValues("Brushes", ChildNames) || ChildNames.IsEmpty())
				{
					FLog::Warning("FStyleSheet: Compound brush has no \"Brushes\" array");
					continue;
				}

				LCompoundChildren Compound;
				Compound.m_Name = It.GetKey();

				for (const FString& rChildName : ChildNames)
					Compound.m_ChildNames.PushBack(FHashKey(rChildName));

				CompoundChildren.PushBack(FMove(Compound));

				FStyleBrush CompoundBrush;
				CompoundBrush.m_Type = FStyleBrush::TYPE_COMPOUND;
				m_Brushes[It.GetKey()] = CompoundBrush;

				continue;
			}

			FStyleBrush Brush;
			FString BitmapFile;

			// Load brush image
			if (BrushProperties.GetPropertyValue("Bitmap", BitmapFile) && pfnBitmapLoader(BitmapFile, BrushBitmap))
			{
				const ivec2 BrushDimensions = BrushBitmap.GetDimensions();
				ivec2 BrushPosition;

				if (!Packer.Pack(BrushDimensions, BrushPosition))
				{
					FLog::Print("[FStyleSheet] UI brush image does not fit in the brush atlas\n");
					continue;
				}

				ColorTransform.Apply(BitmapFile, BrushBitmap);
				BrushBitmap.Blit(PackedBitmap, ivec2(0, 0), BrushPosition, BrushDimensions);

				Brush.Load(BrushProperties, DisplayScale);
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

		// Resolve the children of compound brushes now that no more brushes are added to the map
		for (const LCompoundChildren& rCompound : CompoundChildren)
		{
			FStyleBrush& rCompoundBrush = *m_Brushes.Find(rCompound.m_Name);

			for (const FHashKey& rChildName : rCompound.m_ChildNames)
			{
				auto ChildIt = m_Brushes.Find(rChildName);

				if (!ChildIt.IsValid())
					FLog::Warning("FStyleSheet: Compound brush \"%s\" uses missing brush \"%s\"", rCompound.m_Name.GetDebugString(), rChildName.GetDebugString());
				else if (ChildIt->m_Type == FStyleBrush::TYPE_COMPOUND)
					FLog::Warning("FStyleSheet: Compound brush \"%s\" uses compound brush \"%s\"", rCompound.m_Name.GetDebugString(), rChildName.GetDebugString());
				else
					rCompoundBrush.m_Children.PushBack(&*ChildIt);
			}
		}
	}

	// Load styles
	{
		const FPropertyMapHashKey& Styles = Properties.GetMap("Styles");
		for (auto It = Styles.GetIterator(); It.IsValid(); ++It)
		{
			F_ASSERT(It->IsMap());

			FStyle Style = m_DefaultStyle;
			Style.Load(It->GetMap(), DisplayScale);

			m_Styles[It.GetKey()] = Style;

			const FPropertyMapHashKey& WidgetProperties = It->GetMap().GetMap("WidgetProperties");
			if (!WidgetProperties.IsEmpty())
				m_WidgetProperties.SetMap(It.GetKey(), WidgetProperties);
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
	if (NameHash.IsValidKey())
		FindBrush(NameHash).Paint(pCanvas, Rect, Color);
}

// ----------------------------------------------------------------
// Function:	PaintBrush
// Description:	N/A
// ----------------------------------------------------------------
void FStyleSheet::PaintBrush(FCanvas* pCanvas, const FHashKey& NameHash, const ivec2& Position, const FColor32& Color) const
{
	FindBrush(NameHash).PaintCentered(pCanvas, Position, Color);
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

#ifdef F_ENABLE_STRINGHASH_DEBUG
	if (NameHash.IsValidKey() && !m_WarnedMissingBrushes.Find(NameHash).IsValid())
	{
		m_WarnedMissingBrushes.PushBack(NameHash);
		FLog::Warning("FStyleSheet: Brush \"%s\" is missing", NameHash.GetDebugString());
	}
#endif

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

	return m_DefaultStyle;
}

// ----------------------------------------------------------------
// Function:	GetFont
// Description:	N/A
// ----------------------------------------------------------------
FFont* FStyleSheet::GetFont(const FStyle& Style) const
{
	return m_Fonts[Style.m_FontName];
}
