// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_panel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/flagfield.h>
#include <framework/ui/ui_compoundwidget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPanel : public FCompoundWidget
{
	enum LPanelFlag
	{
		PANELFLAG_BACKGROUND = F_BIT(0), // Panel has a visible background
	};

	F_CLASS_DECLARE(FPanel, FCompoundWidget);

public:
	// Construct panel
	bool Construct(const FPropertyTreeHashKey&);
	// Paint background if the corresponding flag is on
	void OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

private:
	FFlagField<LPanelFlag> m_PanelFlags;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FFillPanel
// Description: A single child that fills the entire layout rect
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FFillPanel : public FPanel
{
	F_CLASS_DECLARE(FFillPanel, FPanel);

public:
	// Set the child
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Arrange child
	virtual void OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const;
	// The desired size is the entire size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const { return LayoutRect.GetDimensions(); }

	// Set child widget manually
	void SetChild(const FSharedPtr<FWidget>& Widget) { m_Child = Widget; }

private:
	FSharedPtr<FWidget> m_Child;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FMapPanel
// Description: Base class for all panels that maps a child to a
//				specific slot
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FMapPanel : public FPanel
{
	F_CLASS_DECLARE(FMapPanel, FPanel);

	typedef FMap< int16, FSharedPtr<FWidget> > LChildrenMap;

public:
	// Adds a child
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const;

protected:
	// Slot to children map
	LChildrenMap m_Children;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FLinearPanel
// Description: Base class for all panels that prefer a linear
//				array of children
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FLinearPanel : public FPanel
{
	F_CLASS_DECLARE(FLinearPanel, FPanel);

public:
	// Adds a child
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const { rArray = m_Children; }

	// Adds a child at the end
	void AddChildFromProperties(const FSharedPtr<FWidget>& Widget) { m_Children.PushBack(Widget); }
	// Removes the child with the specified index
	void RemoveChild(int iChild) { m_Children.RemoveAt(iChild); }
	// Removes all children
	void RemoveAllChildren() { m_Children.Clear(); }
	// Returns the number of children
	int GetNumChildren() const { return m_Children.GetLength(); }

protected:
	// Array of children
	FArray< FSharedPtr<FWidget> > m_Children;
};
