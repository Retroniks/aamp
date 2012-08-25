// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_util.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/math/vec2.h>

class FUIStyle;
struct FWidgetStyle;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCachedWidgetStyle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCachedWidgetStyle
{
public:
	FCachedWidgetStyle() : m_pWidgetStyle(0x0), m_pStyle(0x0) { }

	// Set style name
	void SetStyleName(const FHashKey& Name);
	// Returns the style pointer
	const FWidgetStyle* Get(const FUIStyle* pStyle) const;

private:
	mutable const FWidgetStyle* m_pWidgetStyle;
	mutable const FUIStyle* m_pStyle;
	FHashKey m_Name;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCachedDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCachedDesiredSize
{
public:
	FCachedDesiredSize() : m_bDirty(true), m_pStyle(0x0) { }

	// Assigns a new size and clear dirty flag
	void Refresh(const FUIStyle* pStyle, const ivec2& DesiredSize) { m_pStyle = pStyle; m_DesiredSize = DesiredSize; m_bDirty = false; }
	// Returns true if the current desired size is out-of-date
	bool IsDirty(const FUIStyle* pStyle) const { return m_bDirty || m_pStyle != pStyle; }
	// Sets the dirty flag
	void MarkDirty() { m_bDirty = true; }

	// Returns the current size
	operator const ivec2& () const { return m_DesiredSize; }

private:
	const FUIStyle* m_pStyle;
	ivec2 m_DesiredSize;
	bool m_bDirty;
};
