// ----------------------------------------------------------------
// File: colorlookuptable.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/array.h>
#include <framework/base/container/arrayview.h>
#include <framework/base/cpu/v128.h>
#include <framework/base/math/vec4.h>

class FReader;

// ----------------------------------------------------------------
// Class:		FColorLookupTable
// Description:	Normalized sRGB 3D lookup table
// ----------------------------------------------------------------
class FColorLookupTable
{
public:
	// Reads a normalized 3D .cube lookup table
	bool Read(FReader& rReader);
	// Samples a normalized sRGB color from the loaded table, alpha of the result is 0
	v128 Sample(v128 Color) const;
	// Samples a normalized sRGB color from the loaded table, alpha of the result is 0
	F_INLINE vec4 Sample(const vec4& Color) const { return vec4(Sample(vec4::ToV128(Color))); }
	// Returns the number of entries along each axis
	F_INLINE int GetSize() const { return m_Size; }
	// Returns the colors with red changing fastest and blue slowest, matching an RGBA32F 3D texture
	F_INLINE FArrayView<const vec4> GetColors() const { return m_Colors; }
	// Returns true if a table is loaded
	F_INLINE bool IsValid() const { return m_Colors.IsNonEmpty(); }

private:
	FArray<vec4> m_Colors;
	int m_Size = 0;
};
