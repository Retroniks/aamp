// ----------------------------------------------------------------
// File: ui_layout.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/flagfield.h>
#include <framework/ui/ui_compoundwidget.h>

// ----------------------------------------------------------------
// Class:		FLayout
// Description: N/A
// ----------------------------------------------------------------
class FLayout : public FCompoundWidget
{
	F_CLASS_DECLARE(FLayout, FCompoundWidget);
};

// ----------------------------------------------------------------
// Class:		FFillLayout
// Description: A single child that fills the entire layout rect
// ----------------------------------------------------------------
class FFillLayout : public FLayout
{
	F_CLASS_DECLARE(FFillLayout, FLayout);

public:
	// Set the child
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Arrange child
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const;
	// The desired size is the entire size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

	// Set child widget
	void SetChild(const FSharedPtr<FWidget>& Widget) { m_Child = Widget; }
	// Returns child widget
	const FSharedPtr<FWidget>& GetChild() const { return m_Child; }

private:
	FSharedPtr<FWidget> m_Child;
};

// ----------------------------------------------------------------
// Class:		FMapLayout
// Description: Base class for all layouts that maps a child to a
//				specific slot
// ----------------------------------------------------------------
class FMapLayout : public FLayout
{
	F_CLASS_DECLARE(FMapLayout, FLayout);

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

// ----------------------------------------------------------------
// Class:		FLinearLayout
// Description: Base class for all layouts that prefer a linear
//				array of children
// ----------------------------------------------------------------
class FLinearLayout : public FLayout
{
	F_CLASS_DECLARE(FLinearLayout, FLayout);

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
	// Returns a child from index
	FSharedPtr<FWidget> GetChild(int iIndex) const { return m_Children[iIndex]; }

protected:
	// Array of children
	FArray< FSharedPtr<FWidget> > m_Children;
};
