// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_tabpanel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/ui/ui_event.h>
#include <framework/ui/panels/ui_panel.h>

class FButton;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTabPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTabPanel : public FPanel
{
	F_CLASS_DECLARE(FTabPanel, FPanel);

	struct LTab
	{
		FSharedPtr<FButton> m_Button;
		FSharedPtr<FWidget> m_Widget;
	};

public:
	FTabPanel() : m_iActiveTab(0) { }

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Arrange children
	virtual void OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear&);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const;
	// Returns the UI event dispatcher
	virtual FUIEventDispatcher* GetEventDispatcher() { return &m_EventDispatcher; }

	// Adds a new tab and return its index
	int AddTab(const FString& ShortName, const FString& LongName, const FSharedPtr<FWidget>& Widget);

private:
	// Adds a child as a new tab
	void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// When clicking on a tab
	void OnClickTab(const FSharedPtr<FUIEvent>&);
	// Updates the status of all tab buttons
	void UpdateButtonStatus();

private:
	FUIEventDispatcher m_EventDispatcher;
	// Array of tabs
	FArray<LTab> m_Tabs;
	// Currently active tab index
	int m_iActiveTab;
};
