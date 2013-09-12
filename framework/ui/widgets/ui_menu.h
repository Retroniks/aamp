// ----------------------------------------------------------------
// File: ui_menu.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/widgets/ui_window.h>
#include <framework/ui/widgets/ui_label.h>

// ----------------------------------------------------------------
// Class:		FMenuButton
// Description: N/A
// ----------------------------------------------------------------
class FMenuButton : public FLabel
{
	F_CLASS_DECLARE(FMenuButton, FLabel);

public:
	FMenuButton() : m_bClicked(false) { }
	~FMenuButton() { }

	// Construct menu
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint menu
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&);
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);

private:
	FSharedPtr<FPopupWindow> m_Window;
	bool m_bClicked;
};
