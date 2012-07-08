// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_tabpanel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/array.h>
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
	virtual void OnArrange(FUIStyle* pStyle, FArrangedWidget& rArrangedWidget);

	// Adds a new tab and return its index
	int AddTab(const FString& Name, const FSharedPtr<FWidget>& Widget);

private:
	// Adds a child as a new tab
	void AddChild(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);

private:
	// Array of tabs
	FArray<LTab> m_Tabs;
	// Currently active tab index
	int m_iActiveTab;
};
