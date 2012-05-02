// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_style.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/adt/propertyutil.h>
#include "ui_style.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUISkinPart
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

	return true;
}
