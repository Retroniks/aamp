// ----------------------------------------------------------------
// File: ui_common.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/vec2.h>

class FStyleSheet;
struct FStyle;

// ----------------------------------------------------------------
// Class:		FCachedStyle
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
class FCachedDesiredSize
{
public:
	FCachedDesiredSize() : m_pStyle(nullptr), m_bDirty(true) { }

	// Assigns a new size and clear dirty flag
	void Refresh(const FStyleSheet* pStyleSheet, const ivec2& DesiredSize) { m_pStyle = pStyleSheet; m_DesiredSize = DesiredSize; m_bDirty = false; }
	// Returns true if the current desired size is out-of-date
	bool IsDirty(const FStyleSheet* pStyleSheet) const { return m_bDirty || m_pStyle != pStyleSheet; }
	// Sets the dirty flag
	void MarkDirty() { m_bDirty = true; }

	// Returns the current size
	operator const ivec2& () const { return m_DesiredSize; }

private:
	const FStyleSheet* m_pStyle;
	ivec2 m_DesiredSize;
	bool m_bDirty;
};
