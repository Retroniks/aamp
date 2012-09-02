// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_tablayout.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
#include <framework/ui/ui_event.h>
#include <framework/ui/layouts/ui_layout.h>

class FLabel;
class FButton;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTabLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTabLayout : public FLayout
{
	F_CLASS_DECLARE(FTabLayout, FLayout);

	struct LTab
	{
		FSharedPtr<FButton> m_Button;
		FSharedPtr<FWidget> m_Widget;
		FCanvasRect m_Rect;
		FString m_LongName;
	};

public:
	FTabLayout();
	~FTabLayout() { }

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear&);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >&) const;
	// Returns the UI event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

	// Adds a new tab and return its index
	int AddTab(const FString& ShortName, const FString& LongName, const FSharedPtr<FWidget>& Widget);

private:
	// Adds a child as a new tab
	void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// When clicking on a tab
	void OnClickTab(const FSharedPtr<FWidgetEvent>&);
	// Updates the status of all tab buttons
	void UpdateButtonStatus();

private:
	//
	FSharedPtr<FWidget> m_BackgroundWidget;
	// For displaying the long name of the current tab
	FSharedPtr<FLabel> m_LongNameLabel;
	// For listening on tab button events
	FWidgetEventHandler m_EventHandler;
	// Array of tabs
	FArray<LTab> m_Tabs;
	// Currently active tab index
	int m_iActiveTab;
};
