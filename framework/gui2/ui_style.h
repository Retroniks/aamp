// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_style.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/render/font.h>
#include <framework/render/canvas.h>

typedef FSharedPtr<FTexture> FTextureSP;

// Fonts
enum FUIFont
{
	F_UI_FONT_DEFAULT,
	F_UI_FONT_DEFAULT_BOLD,
	F_UI_FONT_CUSTOM0,
	F_UI_FONT_CUSTOM1,
	F_UI_FONT_CUSTOM2,
	F_UI_FONT_CUSTOM3,
	F_UI_MAX_FONTS
};

// Image type
enum FUIImageType
{
	F_UI_IMAGETYPE_STRECT,
	F_UI_IMAGETYPE_TILE_VERTICAL,
	F_UI_IMAGETYPE_TILE_HORIZONTAL,
	F_UI_IMAGETYPE_TILE,
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FWidgetImage
{
	int GetWidth() const { return m_TextureRect.GetWidth(); }
	int GetHeight() const { return m_TextureRect.GetHeight(); }

	// Texture coordinates
	FCanvasRect m_TextureRect;
	//
	FCanvasMargin m_TextureTileMargin;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIStyle
{
	typedef FFunction1<const FString&, FTextureSP>& LTextureLoader;

public:
	// Load from file
	bool Load(const FString& Filename, LTextureLoader pfnTextureLoader);

	// Paint an image
	void PaintImage(const FWidgetImage&, const FCanvasRect&);

	// Returns a specific font
	FFont* GetFont(FUIFont Font) { return m_FontContainer.Get(Font); }

private:
	FTextureSP m_Texture;
	FFontContainer m_FontContainer;

	int32 m_DefaultFontSize;
};
