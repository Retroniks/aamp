// ----------------------------------------------------------------
// File: ui_compoundwidget.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/flatmap.h>
#include "ui_widget.h"

// ----------------------------------------------------------------
// Class:		FCompoundWidget
// Description:	N/A
// ----------------------------------------------------------------
class FCompoundWidget : public FWidget
{
	F_CLASS_DECLARE(FCompoundWidget, FWidget);

public:
	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Adds a child widget
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>&, const FPropertyMapStringKey&) { }
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const pure;

	// Finds a specific widget in the hierarchy
	FSharedPtr<FWidget> FindChild(const FStringHash& Name);
	// Finds a specific widget in the hierarchy, prints hierarchy and asserts if not found
	FSharedPtr<FWidget> FindChildChecked(const FStringHash& Name);
};

// ----------------------------------------------------------------
// Class:		FCompoundWidgetSingle
// Description:	Helper class for compounds widgets that have one child
// ----------------------------------------------------------------
class FCompoundWidgetSingle : public FCompoundWidget
{
	F_CLASS_DECLARE(FCompoundWidgetSingle, FCompoundWidget);

public:
	// Set the child
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const override;

	// Set child widget
	void SetChild(const FSharedPtr<FWidget>&);
	// Returns child widget
	const FSharedPtr<FWidget>& GetChild() const { return m_Child; }

protected:
	// Single child
	FSharedPtr<FWidget> m_Child;
};

// ----------------------------------------------------------------
// Class:		FCompoundWidgetLinear
// Description:	Helper class for compounds widgets that prefer a
//				linear array of children
// ----------------------------------------------------------------
class FCompoundWidgetLinear : public FCompoundWidget
{
	F_CLASS_DECLARE(FCompoundWidgetLinear, FCompoundWidget);

public:
	// Adds a child
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const override { rArray = m_Children; }

	// Add a child at the end
	void AddChild(const FSharedPtr<FWidget>& Widget);
	// Remove child and returns true if successful
	bool RemoveChild(const FSharedPtr<FWidget>& Widget);
	// Remove child with the specified index
	void RemoveChild(int iChild);
	// Remove all children
	void RemoveAllChildren();
	// Replace all children with the widgets in the array, which receives the previous children
	void SwapChildren(FArray<FSharedPtr<FWidget>>& rChildren);
	// Return the number of children
	int GetNumChildren() const { return m_Children.GetNum(); }
	// Return child with the specified index
	FSharedPtr<FWidget> GetChild(int iIndex) const { return m_Children[iIndex]; }

protected:
	// Array of children
	FArray< FSharedPtr<FWidget> > m_Children;
};

// ----------------------------------------------------------------
// Class:		FCompoundWidgetMapped
// Description:	Helper class for compounds widgets that prefer to
//				map children to slots
// ----------------------------------------------------------------
class FCompoundWidgetMapped : public FCompoundWidget
{
	F_CLASS_DECLARE(FCompoundWidgetMapped, FCompoundWidget);

	using LChildrenMap = FFlatMap<int16, FSharedPtr<FWidget>>;

public:
	// Adds a child
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;
	// Returns all child widgets
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const override;

protected:
	// Slot to children map
	LChildrenMap m_Children;
};
