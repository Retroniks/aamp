// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_stackpanel.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/string.h>
#include <framework/ui/panels/ui_panel.h>

class FScrollBar;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FStackPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FStackPanel : public FLinearPanel
{
	F_CLASS_DECLARE(FStackPanel, FLinearPanel);

public:
	// Arrange children
	virtual void OnArrange(FUIStyle*, FArrangedWidget&);

	// Set an optional scrollbar to update
	void SetScrollBar(const FSharedPtr<FScrollBar>& ScrollBar) { m_ScrollBar = ScrollBar; }
	// Set position offset which moves the entire stack
	void SetPositionOffset(int PositionOffset) { m_PositionOffset = PositionOffset; }

private:
	FSharedPtr<FScrollBar> m_ScrollBar;
	int m_PositionOffset;
};
