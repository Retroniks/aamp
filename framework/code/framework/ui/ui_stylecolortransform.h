// ----------------------------------------------------------------
// File: ui_stylecolortransform.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/hashset.h>
#include <framework/base/container/propertymap.h>
#include <framework/base/math/vec4.h>
#include <framework/graphics/raster/colorlookuptable.h>

class FBitmap;

// ----------------------------------------------------------------
// Class:		FStyleColorTransform
// Description:	Applies a color transform on the stylesheet bitmaps
// ----------------------------------------------------------------
class FStyleColorTransform
{
public:
	// Reads the optional transform from the stylesheet
	bool Load(const FPropertyMapHashKey& Properties);
	// Apply color transform to a bitmap if that filename is included
	bool Apply(const FString& Filename, FBitmap& rBitmap) const;

private:
	FHashSet<FString> m_BitmapPaths;
	FColorLookupTable m_LookupTable;
	float32 m_Hue = 0.0f;
	float32 m_Saturation = 1.0f;
	vec4 m_Tint = vec4(0.0f);
};
