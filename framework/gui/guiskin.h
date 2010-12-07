// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiskin.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_GTK_SKIN
#define FRAMEWORK_GTK_SKIN

#include <framework/base/registry.h>
#include <framework/math/vec2.h>
#include <framework/render/font.h>
#include <framework/render/color.h>
#include <framework/render/texture.h>

class FCanvas;
class FInputStream;

// Fonts
enum EGTK_Font
{
	GTK_FONT_DEFAULT,
	GTK_FONT_DEFAULT_BOLD,
	GTK_FONT_CUSTOM0,
	GTK_FONT_CUSTOM1,
	GTK_FONT_CUSTOM2,
	GTK_FONT_CUSTOM3,
	GTK_MAX_FONTS
};

// Color palette
enum EGTK_Color
{
	GTK_COLOR_TEXT,
	GTK_COLOR_HIGHLIGHT,
	GTK_COLOR_HIGHLIGHT_INACTIVE,
	MAX_COLORS,
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKSkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKSkinPart
{
	friend class FGTKSkin;

public:
	FGTKSkinPart();
	FGTKSkinPart(const ivec4& Rect, int iPaletteColor = 0);
	FGTKSkinPart(const ivec4& Rect, const ivec2& BorderSize, int iPaletteColor = 0);

	int						GetWidth()		const	{ return u1-u0; }
	int						GetHeight()		const	{ return v1-v0; }
	ivec2					GetSize()		const	{ return ivec2(u1-u0, v1-v0); }
	const ivec2&			GetBorderSize()	const	{ return m_BorderSize; }

private:
	ivec2					m_BorderSize;
	int16					m_iPaletteColor;
	int16					u0, v0, u1, v1;
	bool					m_bValid;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FGTKSkin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FGTKSkin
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

	FGTKSkin();
	~FGTKSkin();

	bool						Load(FInputStream&);
	FArray<LTextureLoadInfo>	GetTextureLoadInfo();

	void						PaintIcon16(FCanvas*, const ivec2& Position, int iIcon) const;
	void						PaintIcon32(FCanvas*, const ivec2& Position, int iIcon) const;

	void						Paint(FCanvas*, const FGTKSkinPart&, const ivec2& Position, ERenderDriverBlendMode = RD_BLENDMODE_ALPHABLEND) const;
	void						PaintTile(FCanvas*, const FGTKSkinPart&, const ivec2& Position, const ivec2& Size, ERenderDriverBlendMode = RD_BLENDMODE_ALPHABLEND) const;
	void						PaintTileH(FCanvas*, const FGTKSkinPart&, const ivec2& Position, int Width, ERenderDriverBlendMode = RD_BLENDMODE_ALPHABLEND) const;
	void						PaintTileV(FCanvas*, const FGTKSkinPart&, const ivec2& Position, int Height, ERenderDriverBlendMode = RD_BLENDMODE_ALPHABLEND) const;

	FFont*						GetFont(EGTK_Font Font);
	int							GetFontSize()								const	{ return m_FontSize; }
	const FColor&				GetColor(EGTK_Color Color)					const	{ return m_ColorPalette[Color]; }
	const FRegistry<>&			GetElementProperties(const char* pName)		const	{ return m_Properties.GetContainer(pName); }
	
	bool						IsLoaded()									const	{ return m_Textures[0] != 0x0; }

private:
	int32						m_FontSize;

	FColor						m_ColorPalette[MAX_COLORS];
	FString						m_TextureNames[TEXTUREID_MAX];
	FTextureSP					m_Textures[TEXTUREID_MAX];

	FRegistry<>					m_Properties;
	FFontContainer				m_FontContainer;
};

#endif
