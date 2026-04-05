// ----------------------------------------------------------------
// File: ui_tablayout.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/ui/ui_event.h>
#include <framework/ui/ui_compoundwidget.h>

class FLabel;
class FButton;

// ----------------------------------------------------------------
// Class:		FTabLayout
// Description:	N/A
// ----------------------------------------------------------------
class FTabLayout : public FCompoundWidget
{
	F_CLASS_DECLARE(FTabLayout, FCompoundWidget);

	struct LTab
	{
		FSharedPtr<FButton> m_Button;
		FSharedPtr<FWidget> m_Widget;
		FCanvasRect m_Rect;
	};

public:
	FTabLayout();
	~FTabLayout() { }

	// Construct
	virtual void Construct() override;
	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Returns all children
	virtual void GetChildren(FArray<FSharedPtr<FWidget>>&) const override;
	// Returns the UI event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

	// Adds a new tab and return its index
	int AddTab(const FString& Name, const FSharedPtr<FWidget>& Widget, bool bHintFlash);
	// Remove tab by index
	bool RemoveTab(int iTab);
	// Set active tab index
	bool SetActiveTab(int iTab);
	// Returns an index to the active tab
	int GetActiveTab() const { return m_iActiveTab; }

private:
	// Adds a child as a new tab
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;
	// Updates the status of all tab buttons
	void UpdateButtonStatus();
	// When clicking on a tab
	bool Event_ClickTab(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	//
	FSharedPtr<FWidget> m_BackgroundWidget;
	// For listening on tab button events
	FWidgetEventHandler m_EventHandler;
	// Array of tabs
	FArray<LTab> m_Tabs;
	// Currently active tab index
	int m_iActiveTab;
};
