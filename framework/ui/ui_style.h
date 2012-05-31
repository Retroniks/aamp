// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_style.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/delegate.h>
#include <framework/base/adt/propertykey.h>
#include <framework/graphics/text/font.h>
#include <framework/graphics/raster/canvas.h>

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIImage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FUIImage
{
	// Paint an image
	void Paint(FCanvas* pCanvas, const FCanvasRect&) const;

	int GetWidth() const { return m_TextureRect.GetWidth(); }
	int GetHeight() const { return m_TextureRect.GetHeight(); }

	// Texture
	FTexture* m_pTexture;
	// Texture coordinates
	FCanvasRect m_TextureRect;
	// 
	FCanvasMargin m_TextureMargin;
	//
	int16 m_ContentFontSize;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FUIStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FUIStyle
{
	typedef FDelegate1<const FString&, FTextureSP>& LTextureLoader;

public:
	// Load from file
	bool Load(const FString& Filename, LTextureLoader pfnTextureLoader);
	// Paint an image
	void PaintImage(FCanvas* pCanvas, const FHashKey& NameHash, const FCanvasRect&);
	// Find a image by name
	const FUIImage* FindImage(const FHashKey& NameHash);

	// Returns a specific font
	FFont* GetFont(FUIFont Font) { return m_FontContainer.Get(Font); }
	// Returns the default font size
	int GetDefaultFontSize() const { return m_DefaultFontSize; }

private:
	// All image definitions
	FMap<uint32, FUIImage> m_Images;
	// Skin texture
	FTextureSP m_Texture;
	// Font container
	FFontContainer m_FontContainer;
	// The default font size
	int32 m_DefaultFontSize;
};
