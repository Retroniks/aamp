// ----------------------------------------------------------------
// File: ui_menu.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
//#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/layout/ui_filllayout.h>
#include <framework/ui/layout/ui_flowlayout.h>
#include <framework/ui/widget/ui_label.h>

class FLayer;
class FLayerLayout;

// ----------------------------------------------------------------
// Class:		FMenu
// Description: N/A
// ----------------------------------------------------------------
class FMenu : public FFillLayout
{
	F_CLASS_DECLARE(FMenu, FFillLayout);

public:
	FMenu();
	~FMenu();

	// Called when this widget loses focus
	virtual void OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget) override;
	// Called when no child widget no longer have focus
	virtual void OnChildFocusLost(const FSharedPtr<FWidget>& FocusedWidget) override;
	// Returns the UI event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Open popup menu
	void Open(const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative);
	// Close popup menu
	bool Close();
	// Returns true if open
	bool IsOpen() const;
	// Set widget that will receive all events
	void SetEventReceiver(const FWeakPtr<FWidget>&);

	// Create a new menu instance
	static FSharedPtr<FMenu> New(FUserInterface*, const FStringHash& MenuName);

private:
	// Redirects all events to owner widget
	bool Event_OnAny(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	FWidgetEventHandler m_EventHandler;
	FWeakPtr<FWidget> m_EventReceiver;
	FWeakPtr<FLayerLayout> m_LayerLayout;
	FWeakPtr<FLayer> m_Layer;
};

// ----------------------------------------------------------------
// Class:		FMenuItem
// Description: N/A
// ----------------------------------------------------------------
class FMenuItem : public FFlowLayoutHorizontal
{
	F_CLASS_DECLARE(FMenuItem, FFlowLayoutHorizontal);

public:
	FMenuItem();
	~FMenuItem();

	// Construct menu item
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(const FInputState&) override;
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(const FInputState&) override;
	// Returns the current widget style
	virtual const FStyle& GetStyle(const FStyleSheet*) const override;

	// Close parent menu
	bool CloseMenu();

private:
	FHashKey m_HoveredStyleName;
	bool m_bHovered;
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
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FInputState&, int Button) override;

	// Sets the event to invoke when clicking this button
	void SetEvent(const FStringHash& Event) { m_Event = Event; }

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
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int Button) override;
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
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

private:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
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
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Called when the mouse position enters this widget
	virtual void OnMouseEnter(const FInputState&) override;
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(const FInputState&) override;
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Returns the current widget style
	virtual const FStyle& GetStyle(const FStyleSheet*) const override;

	// Open menu
	void OpenMenu(FUserInterface*);
	// Close menu
	void CloseMenu();
	// Returns true if the menu is open
	bool IsMenuOpen() const;

private:
	FStringHash m_MenuLayout;
	FHashKey m_HoveredStyleName;
	FHashKey m_ClickedStyleName;
	FWeakPtr<FMenu> m_OpenMenu;

	bool m_bHovered;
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
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

private:
	bool Event_OnClickMenu(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_OnHoverMenu(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	void OpenMenu(FUserInterface* pUI, const FSharedPtr<FMenuBarItem>& MenuBarItem);
	void CloseMenu();

private:
	FWidgetEventHandler m_EventHandler;
	FSharedPtr<FMenuBarItem> m_MenuBarItem;
};
