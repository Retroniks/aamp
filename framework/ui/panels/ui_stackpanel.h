// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_stackpanel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/flagfield.h>
#include <framework/ui/panels/ui_panel.h>

class FScrollBar;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStackPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStackPanel : public FLinearPanel
{
	F_CLASS_DECLARE(FStackPanel, FLinearPanel);

	enum LStackPanelFlag
	{
		STACKPANELFLAG_ASSUME_SAME_HEIGHT = F_BIT(0), // When this flag is set the height of all items is assumed to be identical. Used as an optimization
	};

public:
	FStackPanel();
	~FStackPanel() { }

	// Construct stack panel
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Update scrolling
	virtual void OnUpdate(const FStepInfo&);
	// Arrange children
	virtual void OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator);

	// Set an optional scrollbar
	void SetScrollBar(const FSharedPtr<FScrollBar>& ScrollBar) { m_ScrollBar = ScrollBar; }

private:
	FSharedPtr<FScrollBar> m_ScrollBar;
	FFlagField<LStackPanelFlag> m_StackPanelFlags;
};
