// ----------------------------------------------------------------
// File: ui_propertygrid.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/widgets/ui_treewidget.h>
#include <framework/ui/ui_event.h>

class FPropertyWidget;

// ----------------------------------------------------------------
// Class:		FWidgetEvent_PropertyChanged
// Description: N/A
// ----------------------------------------------------------------
class FWidgetEvent_PropertyChanged : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_PropertyChanged, FWidgetEvent);

public:
	FWidgetEvent_PropertyChanged(const FPropertyTreeStringKey& NewProperties, const FStringKey& ChangedKey) : m_pNewProperties(&NewProperties), m_pChangedKey(&ChangedKey) { }

	// Return new properties
	const FPropertyTreeStringKey& GetNewProperties() const { return *m_pNewProperties; }
	// Return the key of the property that was changed
	const FStringKey& GetChangedKey() const { return *m_pChangedKey; }

private:
	FPropertyTreeStringKey const* m_pNewProperties;
	FStringKey const* m_pChangedKey;
};

// ----------------------------------------------------------------
// Class:		FPropertyGrid
// Description: Displays a property tree
// ----------------------------------------------------------------
class FPropertyGrid : public FCompoundWidget
{
	F_CLASS_DECLARE(FPropertyGrid, FCompoundWidget);

public:
	FPropertyGrid();
	~FPropertyGrid() { }

	// Construct property grid
	bool Construct(const FPropertyTreeHashKey& Properties);
	// Update
	virtual void OnUpdate(const FArrangedWidget&, const FStepInfo&);
	// Arrange tree
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Dummy implementation
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>&, const FPropertyTreeHashKey&) { }
	// Return m_TreeWidget
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rChildren) const;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const { return m_TreeWidget->CalculateDesiredSize(pStyleSheet, pTextProcessor, LayoutSize); }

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
	// Returns true if the specified property is changed
	bool IsPropertyChanged(const FString& Key) const;

private:
	// Add a property from the template
	void AddPropertyWidgetFromTemplate(const FPropertyTreeStringKey& Template, FSharedPtr<FTreeWidget>& rParent);

private:
	// These are the default properties from the template
	FPropertyTreeStringKey m_DefaultProperties;
	// These are all changed properties, empty if all are set to default
	FPropertyTreeStringKey m_ChangedProperties;
	// Tree widget
	FSharedPtr<FTreeWidget> m_TreeWidget;	
	// Pointer to the arranged widget
	FArrangedWidget const* m_pArrangedWidget;
	// Event to trigger when a property is changed
	FStringHash m_ChangeEvent;
};
