// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_propertygrid.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/widgets/ui_treewidget.h>

class FPropertyWidget;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FPropertyGrid
// Description: Displays a property tree
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FPropertyGrid : public FCompoundWidget
{
	F_CLASS_DECLARE(FPropertyGrid, FCompoundWidget);

public:
	FPropertyGrid();
	~FPropertyGrid() { }

	// Arrange tree
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);
	// Dummy implementation
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>&, const FPropertyTreeHashKey&) { }
	// Return m_TreeWidget
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const { return m_TreeWidget->CalculateDesiredSize(pStyleSheet, LayoutRect); }

	// Clear
	void Clear();
	// Set template and default values
	void SetTemplate(const FPropertyTreeStringKey& Template, const FPropertyTreeStringKey& ChangedProperties);

	// Set the value of an existing property
	void SetProperty(const FString& Key, const FProperty& Property);
	// Reset the value of an existing property to its default value
	void ResetProperty(const FString& Key);
	// Returns an existing property
	const FProperty& GetProperty(const FString& Key);

private:
	// Add a property from the template
	void AddPropertyFromTemplate(const FPropertyTreeStringKey& Template, FSharedPtr<FTreeWidget>& rParent);

private:
	// These are the default properties from the template
	FPropertyTreeStringKey m_DefaultProperties;
	// These are all changed properties, empty if all are set to default
	FPropertyTreeStringKey m_ChangedProperties;
	// Tree widget
	FSharedPtr<FTreeWidget> m_TreeWidget;	
};
