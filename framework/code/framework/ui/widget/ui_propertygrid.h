// ----------------------------------------------------------------
// File: ui_propertygrid.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/widget/ui_treewidget.h>

class FTreeWidget;

// ----------------------------------------------------------------
// Class:		FWidgetEvent_PropertyChanged
// Description:	N/A
// ----------------------------------------------------------------
class FWidgetEvent_PropertyChanged : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_PropertyChanged, FWidgetEvent);

public:
	FWidgetEvent_PropertyChanged(const FPropertyMapStringKey& ChangedProperties, const FStringKeyUpper& ChangedKey) : m_pChangedProperties(&ChangedProperties), m_pChangedKey(&ChangedKey) { }

	// Return changed properties
	const FPropertyMapStringKey& GetChangedProperties() const { return *m_pChangedProperties; }
	// Return the key of the property that was changed
	const FStringKeyUpper& GetChangedKey() const { return *m_pChangedKey; }

private:
	FPropertyMapStringKey const* m_pChangedProperties;
	FStringKeyUpper const* m_pChangedKey;
};

// ----------------------------------------------------------------
// Class:		FPropertyGrid
// Description:	Displays a property tree
// ----------------------------------------------------------------
class FPropertyGrid : public FCompoundWidget
{
	F_CLASS_DECLARE(FPropertyGrid, FCompoundWidget);

public:
	// Construct property grid
	virtual void Construct() override;
	// Setup property grid
	virtual bool Setup(const FPropertyMapStringKey& Properties) override;
	// Arrange tree
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Return m_TreeWidget
	virtual void GetChildren(FArray<FSharedPtr<FWidget>>& rChildren) const override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

	// Clear
	void Clear();
	// Set template, default values and create widgets
	void Create(const FPropertyMapStringKey& Template, const FPropertyMapStringKey& ChangedProperties);

	// Set the value of an existing property
	void SetProperty(const FString& Key, const FProperty& Property);
	// Reset the value of an existing property to its default value
	void ResetProperty(const FString& Key);
	// Returns true if the specified property is changed
	bool IsPropertyChanged(const FString& Key) const;
	// Returns an existing property
	const FProperty& GetProperty(const FString& Key);

	// Returns the changed properties
	const FPropertyMapStringKey& GetChangedProperties() const { return m_ChangedProperties; }
	// Returns the default properties
	const FPropertyMapStringKey& GetDefaultProperties() const { return m_DefaultProperties; }
	// Returns the merged changed and default properties
	const FPropertyMapStringKey GetFinalProperties() const;

	// Set property changed event
	void SetChangeEvent(const FStringHash& Event) { m_ChangeEvent = Event; }

private:
	// Add a property from the template
	void AddPropertyWidgetFromTemplate(const FPropertyMapStringKey& Template, FSharedPtr<FTreeWidget>& rParent);

private:
	// These are the default properties from the template
	FPropertyMapStringKey m_DefaultProperties;
	// These are all changed properties, empty if all are set to default
	FPropertyMapStringKey m_ChangedProperties;
	// Tree widget
	FSharedPtr<FTreeWidget> m_TreeWidget;
	// Event to trigger when a property is changed
	FStringHash m_ChangeEvent;
	// Events to fire when a specific property changes
	FFlatMap<FString, FStringHash> m_PropertyEvents;
};
