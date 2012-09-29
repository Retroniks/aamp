// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_skin.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/propertytree.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/text/font.h>
#include <framework/graphics/util/color.h>
#include <framework/graphics/render/renderdrv.h>

class FCanvas;
class FInputStream;

// Fonts
enum FGUIFont
{
	F_GUI_FONT_DEFAULT,
	F_GUI_FONT_DEFAULT_BOLD,
	F_GUI_FONT_CUSTOM0,
	F_GUI_FONT_CUSTOM1,
	F_GUI_FONT_CUSTOM2,
	F_GUI_FONT_CUSTOM3,
	F_GUI_MAX_FONTS
};

// Color palette
enum FGUIColor
{
	F_GUI_COLOR_TEXT,
	F_GUI_COLOR_HIGHLIGHT,
	F_GUI_COLOR_HIGHLIGHT_INACTIVE,
	F_MAX_COLORS,
};

typedef FRect<int> FGUIRect;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUISkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUISkinPart
{
	friend class FGUISkin;

public:
	FGUISkinPart();
	FGUISkinPart(const ivec4& Rect, int iPaletteColor = 0);
	FGUISkinPart(const ivec4& Rect, const ivec2& Padding, int iPaletteColor = 0);

	int GetWidth() const { return m_UVMax[0] - m_UVMin[0]; }
	int GetHeight() const { return m_UVMax[1] - m_UVMin[1]; }
	ivec2 GetSize() const { return ivec2(GetWidth(), GetHeight()); }
	const ivec2& GetPadding() const { return m_Padding; }

private:
	ivec2 m_UVMin;
	ivec2 m_UVMax;
	ivec2 m_Padding;
	int16 m_iPaletteColor;
	bool m_bValid;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGUISkin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGUISkin
{
	enum
	{
		TEXTUREID_SKIN,
		TEXTUREID_ICON16,
		TEXTUREID_ICON32,
		TEXTUREID_MAX
	};

public:
	struct LTextureLoadInfo
	{
		FString m_Name;
		FTextureSP* m_pTexture;
	};

	FGUISkin();
	~FGUISkin();

	bool Load(FInputStream&);
	FArray<LTextureLoadInfo> GetTextureLoadInfo();

	void PaintIcon16(FCanvas*, const ivec2& Position, int iIcon) const;
	void PaintIcon32(FCanvas*, const ivec2& Position, int iIcon) const;

	void Paint(FCanvas*, const FGUISkinPart&, const ivec2& Position, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) const;
	void PaintTile(FCanvas*, const FGUISkinPart&, const FGUIRect&, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) const;
	void PaintTileH(FCanvas*, const FGUISkinPart&, const FGUIRect&, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) const;
	void PaintTileV(FCanvas*, const FGUISkinPart&, const ivec2& Position, int Height, FRenderDriverBlendMode = F_RENDER_BLENDMODE_ALPHABLEND) const;

	//FFont* GetFont(FGUIFont Font);
	int GetFontSize() const { return m_FontSize; }
	const FColor128f& GetColor(FGUIColor Color) const { return m_ColorPalette[Color]; }
	const FPropertyTreeHashKey& GetElementProperties(const FHashKey& Key) const { return m_Properties.GetContainer(Key); }
	
	bool IsLoaded() const { return m_Textures[0] != nullptr; }

private:
	int32 m_FontSize;

	FString m_TextureNames[TEXTUREID_MAX];
	FColor128f m_ColorPalette[F_MAX_COLORS];
	FTextureSP m_Textures[TEXTUREID_MAX];

	FPropertyTreeHashKey m_Properties;
	//FFontContainer m_FontContainer;
};
