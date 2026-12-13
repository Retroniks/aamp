// ----------------------------------------------------------------
// File: icon.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include "bitmap.h"

// ----------------------------------------------------------------
// Class:		FIcon
// Description:	N/A
// ----------------------------------------------------------------
class FIcon
{
public:
	FIcon() = default;
	FIcon(const FIcon&) = default;
	FIcon(FIcon&& Icon) noexcept : m_Bitmaps(FMove(Icon.m_Bitmaps)) {}
	~FIcon() = default;

	// Read PNG bitmaps from a .ico file or a single bitmap for any supported format
	bool Read(const FString& Filename);
	// Read from a stream
	bool Read(FReader& rReader);

	// Return the loaded bitmaps in order
	const FArray<FBitmap>& GetBitmaps() const { return m_Bitmaps; }
	// Prefer the exact size, then the next larger, then the largest smaller size
	const FBitmap* GetClosestBitmap(int Size) const;

	// Copy assign operator
	void operator = (const FIcon& Icon) { m_Bitmaps = Icon.m_Bitmaps; }
	// Move assign operator
	void operator = (FIcon&& Icon) noexcept { m_Bitmaps = FMove(Icon.m_Bitmaps); }

private:
	FArray<FBitmap> m_Bitmaps;
};
