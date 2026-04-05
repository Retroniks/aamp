// ----------------------------------------------------------------
// File: ui_common.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>

class FStyleSheet;
struct FStyle;

// ----------------------------------------------------------------
// Class:		FCachedStyle
// Description:	N/A
// ----------------------------------------------------------------
class FCachedStyle
{
public:
	FCachedStyle() : m_pStyleSheet(nullptr), m_pStyle(nullptr) { }

	// Returns the cached style
	const FStyle& Get(const FStyleSheet* pStyleSheet, const FHashKey& Name) const;

private:
	mutable const FStyleSheet* m_pStyleSheet;
	mutable const FStyle* m_pStyle;
	mutable FHashKey m_Name;
};

// ----------------------------------------------------------------
// Class:		FCachedDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
class FCachedDesiredSize
{
public:
	FCachedDesiredSize() : m_pStyleSheet(nullptr), m_bDirty(true) { }

	// Assigns a new size and clear dirty flag
	void Refresh(const FStyleSheet* pStyleSheet, const ivec2& DesiredSize);
	// Returns true if the current desired size is out-of-date
	bool IsDirty(const FStyleSheet* pStyleSheet) const;
	// Sets the dirty flag
	void MarkDirty() { m_bDirty = true; }

	// Returns the current size
	operator const ivec2& () const { return m_DesiredSize; }

private:
	const FStyleSheet* m_pStyleSheet;
	ivec2 m_DesiredSize;
	bool m_bDirty;
};
