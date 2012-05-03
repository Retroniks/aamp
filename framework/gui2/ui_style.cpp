// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_style.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/adt/propertyutil.h>
#include "ui_style.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FUIStyle::Load(const FString& Filename, LTextureLoader TextureLoader)
{
	FPropertyTreeHashKey Properties;
	FBlockFileReader Reader(Filename);

	if (!FPropertyUtil::LoadText(Reader, Properties))
		return false;

	m_Texture = TextureLoader( Properties.GetValue<FString>("Texture") );

	// Load fonts
	{
		const FPropertyTreeHashKey& FontProperties = Properties.GetContainer("Font");

		m_FontContainer.Add( FontProperties.GetValue<FString>("Default", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("DefaultBold", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("Custom1", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("Custom2", "") );
		m_FontContainer.Add( FontProperties.GetValue<FString>("Custom3", "") );

		m_DefaultFontSize = FontProperties.GetValue<int32>("DefaultSize", 11);
	}

	// Load images
	{
		const FPropertyTreeHashKey& ImageProperties = Properties.GetContainer("Image");

		for (FPropertyTreeHashKey::LConstContainerIterator It = ImageProperties.GetContainerIterator(); It; ++It)
		{
			FUIImage Image;

			Image.m_TextureRect = FPropertyUtil::GetRect(**It, FHashKey("Rect"), FCanvasRect());
			Image.m_TextureMargin = FPropertyUtil::GetMargin(**It, FHashKey("Margin"), FCanvasMargin(0));

			m_Images[It.GetKey()] = Image;
		}
	}

	return true;
}
