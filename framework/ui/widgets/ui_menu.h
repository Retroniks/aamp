// ----------------------------------------------------------------
// File: ui_menu.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layouts/ui_flowlayout.h>
#include <framework/ui/widgets/ui_label.h>

class FCheckBox;
class FMenu;

// ----------------------------------------------------------------
// Class:		FMenuItem
// Description: N/A
// ----------------------------------------------------------------
class FMenuItem : public FFlowLayoutHorizontal
{
	F_CLASS_DECLARE(FMenuItem, FFlowLayoutHorizontal);

public:
	FMenuItem();
	~FMenuItem() { }

	// Construct menu item
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Needed for updating focus
	virtual void OnUpdate(const FArrangedWidget&, const FStepInfo&);
	// Returns the current widget style
	virtual const FStyle& GetStyle(const FStyleSheet*) const;

	// Close parent menu
	void CloseMenu(const FArrangedWidget&);

private:
	FHashKey m_HoveredStyleName;
	bool m_bHovered;
	bool m_bChildHovered;
};

// ----------------------------------------------------------------
// Class:		FMenuItemButton
// Description: N/A
// ----------------------------------------------------------------
class FMenuItemButton : public FMenuItem
{
	F_CLASS_DECLARE(FMenuItemButton, FMenuItem);

public:
	// Construct menu item
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);

private:
	FStringHash m_Event;
};

// ----------------------------------------------------------------
// Class:		FMenuItemCheckBox
// Description: N/A
// ----------------------------------------------------------------
class FMenuItemCheckBox : public FMenuItem
{
	F_CLASS_DECLARE(FMenuItemCheckBox, FMenuItem);

public:
	// Construct menu item
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
};

// ----------------------------------------------------------------
// Class:		FMenuItemSeparator
// Description: N/A
// ----------------------------------------------------------------
class FMenuItemSeparator : public FWidget
{
	F_CLASS_DECLARE(FMenuItemSeparator, FWidget);

public:
	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

private:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

	const FUIBrush* m_pBrush;
};

// ----------------------------------------------------------------
// Class:		FMenuBarItem
// Description: N/A
// ----------------------------------------------------------------
class FMenuBarItem : public FLabel
{
	F_CLASS_DECLARE(FMenuBarItem, FLabel);

public:
	FMenuBarItem();
	~FMenuBarItem() { }

	// Construct menu
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Called when the mouse position enters this widget
	virtual void OnMouseEnter(const FArrangedWidget&, const FInputState&);
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&);
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Returns the current widget style
	virtual const FStyle& GetStyle(const FStyleSheet*) const;

	// TBA
	void SetMenuOpen(bool bOpen) { m_bMenuOpen = bOpen; }

private:
	FStringHash m_MenuLayout;
	FHashKey m_HoveredStyleName;
	FHashKey m_ClickedStyleName;

	bool m_bHovered;
	bool m_bMenuOpen;
};

// ----------------------------------------------------------------
// Class:		FMenuBar
// Description: N/A
// ----------------------------------------------------------------
class FMenuBar : public FFlowLayoutHorizontal
{
	F_CLASS_DECLARE(FMenuBar, FFlowLayoutHorizontal);

public:
	FMenuBar();
	~FMenuBar() { }

	// Returns the UI event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

private:
	bool Event_OnClickMenu(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_OnHoverMenu(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	void OpenMenu(FUserInterface* pUI, const FSharedPtr<FMenuBarItem>& MenuBarItem, const FStringHash& MenuName, bool bAnimate);
	void CloseMenu();

private:
	FWidgetEventHandler m_EventHandler;
	FSharedPtr<FMenu> m_Menu;
};
