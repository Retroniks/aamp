// ----------------------------------------------------------------
// File: styleloader.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/graphics/raster/bitmap.h>
#include <framework/graphics/text/font.h>
#include <framework/ui/ui_stylesheet.h>
#include "styleloader.h"

constexpr char A_STYLE_PATTERN[] = "styles/*/style.uistyle";
constexpr char A_STYLE_DEFAULT_FILENAME[] = "styles/default/style.uistyle";

// ----------------------------------------------------------------
// Function:	CollectStyles
// Description:	N/A
// ----------------------------------------------------------------
bool AStyleLoader::CollectStyles()
{
	m_Styles.Clear();

	for (const FPath& Filename : FVirtualFileSystem::CollectGlob(A_STYLE_PATTERN))
	{
		LStyle Style;
		Style.m_Filename = Filename.GetPosixString();

		FPropertyMapStringKey Properties;
		if (!FPropertyUtil::ParseText(Style.m_Filename, Properties))
		{
			FLog::Warning("Failed to discover style '%s'", Style.m_Filename.GetPtr());
			continue;
		}
		if (!Properties.GetPropertyValue("Name", Style.m_Name) || Style.m_Name.IsEmpty())
		{
			FLog::Warning("Style '%s' has no name", Style.m_Filename.GetPtr());
			continue;
		}

		m_Styles.PushBack(FMove(Style));
	}

	m_Styles.Sort([](const LStyle& A, const LStyle& B, void*)
	{
		const bool bDefaultA = A.m_Filename == A_STYLE_DEFAULT_FILENAME;
		const bool bDefaultB = B.m_Filename == A_STYLE_DEFAULT_FILENAME;
		if (bDefaultA != bDefaultB)
			return bDefaultA;

		const int NameOrder = A.m_Name.CompareCaseInsensitive(B.m_Name);
		return NameOrder != 0 ? NameOrder < 0 : A.m_Filename < B.m_Filename;
	});

	if (m_Styles.IsEmpty() || m_Styles[0].m_Filename != A_STYLE_DEFAULT_FILENAME)
	{
		FLog::Error("Default style is unavailable");
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	FindStyle
// Description:	N/A
// ----------------------------------------------------------------
FValidatedIndex AStyleLoader::FindStyle(const FString& Filename) const
{
	return m_Styles.Find([&Filename](const LStyle& Style) { return Style.m_Filename == Filename; });
}

// ----------------------------------------------------------------
// Function:	FindStyleByDirectory
// Description:	N/A
// ----------------------------------------------------------------
FValidatedIndex AStyleLoader::FindStyleByDirectory(const FString& Directory) const
{
	return FindStyle(FStringFormat("styles/%s/style.uistyle", Directory.GetPtr()));
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FStyleSheet> AStyleLoader::Load(FGpuContext* pContext, int iStyle, int DisplayScale)
{
	const FStyleSheet::LBitmapLoader BitmapLoader = FDelegateFactory::Create<&AStyleLoader::LoadBitmap>(this);
	const FStyleSheet::LTypeFaceLoader TypeFaceLoader = FDelegateFactory::Create<&AStyleLoader::LoadTypeFace>(this);

	FUniquePtr<FStyleSheet> StyleSheet(new FStyleSheet);
	if (!StyleSheet->Load(pContext, m_Styles[iStyle].m_Filename, BitmapLoader, TypeFaceLoader, DisplayScale))
		StyleSheet.Reset();

	return StyleSheet;
}

// ----------------------------------------------------------------
// Function:	LoadBitmap
// Description:	N/A
// ----------------------------------------------------------------
bool AStyleLoader::LoadBitmap(const FString& Filename, FBitmap& rBitmap)
{
	FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(Filename);
	return Reader != nullptr && rBitmap.Read(Reader);
}

// ----------------------------------------------------------------
// Function:	LoadTypeFace
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<const FTypeFace> AStyleLoader::LoadTypeFace(const FString& Filename)
{
	FSharedPtr<FTypeFace> TypeFace = FClassFactory::Create<FTypeFace>();
	FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(Filename);
	if (Reader != nullptr && TypeFace->Load(Reader))
		return TypeFace;

	return nullptr;
}
