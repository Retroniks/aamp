// ----------------------------------------------------------------
// File: ui_stylecolortransform.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/stream.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/math/math.h>
#include <framework/graphics/raster/bitmaptools.h>
#include "ui_stylecolortransform.h"

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
bool FStyleColorTransform::Load(const FPropertyMapHashKey& Properties)
{
	if (!Properties.IsKeyUsed("BitmapColorTransform"))
		return true;

	// Build bitmap paths
	const FPropertyMapHashKey& Transform = Properties.GetMap("BitmapColorTransform");
	const FPropertyMapValue<FHashKey>* pBitmaps = Transform.GetValue("Bitmaps");
	if (pBitmaps == nullptr || !pBitmaps->IsArray() || pBitmaps->GetArrayLength() == 0)
	{
		FLog::Warning("FStyleSheet: BitmapColorTransform requires a Bitmaps array");
		return false;
	}

	const int nBitmaps = pBitmaps->GetArrayLength();
	const FPropertyMapValue<FHashKey>* pEntries = pBitmaps->GetArray();
	m_BitmapPaths.Reserve(nBitmaps);

	for (int iBitmap = 0; iBitmap < nBitmaps; ++iBitmap)
	{
		const FPropertyMapValue<FHashKey>& Entry = pEntries[iBitmap];
		FString BitmapPath;
		if (!Entry.IsProperty() || !Entry.GetProperty().GetValue(BitmapPath) || BitmapPath.IsEmpty())
		{
			FLog::Warning("FStyleSheet: Bitmaps entries must be bitmap paths");
			return false;
		}

		m_BitmapPaths.Insert(BitmapPath);
	}

	// Read color LUT
	if (Transform.IsKeyUsed("LookupTable"))
	{
		if (Transform.IsKeyUsed("Hue") || Transform.IsKeyUsed("Saturation") || Transform.IsKeyUsed("Tint"))
		{
			FLog::Warning("FStyleSheet: LookupTable cannot be combined with Hue, Saturation or Tint");
			return false;
		}

		FString Filename;
		if (!Transform.GetPropertyValue("LookupTable", Filename))
		{
			FLog::Warning("FStyleSheet: LookupTable requires a path string");
			return false;
		}

		FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(Filename);
		if (Reader == nullptr || !m_LookupTable.Read(*Reader))
		{
			FLog::Warning("FStyleSheet: Invalid or missing color lookup table '%s'", Filename.GetPtr());
			return false;
		}

		return true;
	}

	// Validate
	if ((Transform.IsKeyUsed("Hue") && !Transform.GetPropertyValue("Hue", m_Hue)) ||
		(Transform.IsKeyUsed("Saturation") && !Transform.GetPropertyValue("Saturation", m_Saturation)) ||
		(Transform.IsKeyUsed("Tint") && !Transform.GetPropertyValue("Tint", m_Tint)) ||
		!FMath::IsFinite(m_Hue) || !FMath::IsFinite(m_Saturation) || m_Saturation < 0.0f)
	{
		FLog::Warning("FStyleSheet: Invalid bitmap color adjustment");
		return false;
	}

	for (int iChannel = 0; iChannel < 4; ++iChannel)
	{
		const float32 Channel = m_Tint[iChannel];
		if (!FMath::IsFinite(Channel) || Channel < 0.0f || Channel > 255.0f)
		{
			FLog::Warning("FStyleSheet: Bitmap Tint requires four values from 0 to 255");
			return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Apply
// Description:	N/A
// ----------------------------------------------------------------
bool FStyleColorTransform::Apply(const FString& Filename, FBitmap& rBitmap) const
{
	if (m_BitmapPaths.Exists(Filename))
	{
		if (m_LookupTable.IsValid())
			FBitmapTools::ApplyColorTransform(rBitmap, m_LookupTable);
		else
			FBitmapTools::ApplyColorTransform(rBitmap, m_Hue, m_Saturation, m_Tint);

		return true;
	}

	return false;
}
