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
// Class:		CGTK_SkinPart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_SkinPart
{
	friend class CGTK_Skin;

public:
	CGTK_SkinPart();
	CGTK_SkinPart(const ivec4 &Rect, int iPaletteColor = 0);
	CGTK_SkinPart(const ivec4 &Rect, const ivec2 &BorderSize, int iPaletteColor = 0);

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
// Class:		CGTK_Skin
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGTK_Skin
{
public:
	CGTK_Skin();
	~CGTK_Skin();

	bool						Load(FInputStream &);

	void						PaintIcon16(FCanvas *, const ivec2 &Position, int iIcon) const;
	void						PaintIcon32(FCanvas *, const ivec2 &Position, int iIcon) const;

	void						Paint(FCanvas *, const CGTK_SkinPart &, const ivec2 &Position, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) const;
	void						PaintTile(FCanvas *, const CGTK_SkinPart &, const ivec2 &Position, const ivec2 &Size, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) const;
	void						PaintTileH(FCanvas *, const CGTK_SkinPart &, const ivec2 &Position, int Width, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) const;
	void						PaintTileV(FCanvas *, const CGTK_SkinPart &, const ivec2 &Position, int Height, ERenderDeviceBlendMode = RD_BLENDMODE_ALPHABLEND) const;

	FFont*						GetFont(EGTK_Font Font);
	int							GetFontSize()								const	{ return m_FontSize; }
	const CTextureSP&			GetTexture()								const	{ return m_Texture; }
	const FRegistry<>&			GetElementContainer(const char *pName)		const	{ return m_Container.GetContainer(pName); }
	const FColor&				GetColor(EGTK_Color Color)					const	{ return m_ColorPalette[Color]; }
	bool						IsLoaded()									const	{ return m_bLoaded; }

protected:
	bool						m_bLoaded;
	int							m_FontSize;

	FColor						m_ColorPalette[MAX_COLORS];

	CTextureSP					m_Icons16;
	CTextureSP					m_Icons32;
	CTextureSP					m_Texture;
	FRegistry<>					m_Container;
	FFontContainer				m_FontContainer;
};

#endif
