// ----------------------------------------------------------------
// File: styleloader.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>

class FGpuContext;
class FStyleSheet;
class FBitmap;
class FTypeFace;

// ----------------------------------------------------------------
// Class:		AStyleLoader
// Description:	Collects styles of the main drive and loads them
// ----------------------------------------------------------------
class AStyleLoader
{
public:
	struct LStyle
	{
		FString m_Name;
		FString m_Filename;
	};

	// Collect styles sorted by name with the default style first, fails without a default style
	bool CollectStyles();
	// Get the number of styles
	int GetNum() const { return m_Styles.GetNum(); }
	// Get a style, the default style is at index 0
	const LStyle& GetStyle(int iStyle) const { return m_Styles[iStyle]; }
	// Find style with the filename
	FValidatedIndex FindStyle(const FString& Filename) const;
	// Find style with the directory name
	FValidatedIndex FindStyleByDirectory(const FString& Directory) const;
	// Load the style sheet of a style
	FUniquePtr<FStyleSheet> Load(FGpuContext* pContext, int iStyle, int DisplayScale);

private:
	bool LoadBitmap(const FString& Filename, FBitmap& rBitmap);
	FSharedPtr<const FTypeFace> LoadTypeFace(const FString& Filename);

private:
	FArray<LStyle> m_Styles;
};
