// ----------------------------------------------------------------
// File: ui_widget.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/types/flagfield.h>
#include <framework/base/container/propertymap.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/renderer/canvas.h>
#include "ui_common.h"

class FPath;
class FString;
class FStepInfo;
class FInputState;
class FStyleSheet;
class FInputEvent;
class FInputEventScanCode;
class FTextProcessor;
class FUserInterface;
class FWidget;
class FWidgetEvent;
class FWidgetEventHandler;
class FArrangedWidget;

// ----------------------------------------------------------------
// Class:		FArrangedWidget
// Description:	Arranged widget is a widget associated with a
//				position, size and a parent/child hierarchy
// ----------------------------------------------------------------
class FArrangedWidget
{
public:
	FArrangedWidget(FWidget*);
	~FArrangedWidget();

	// Clear
	void Clear();
	// Arrange root widget. This will clear the hierarchy
	void ArrangeRoot(const FStyleSheet*, FTextProcessor*, const FSharedPtr<FWidget>& Root, const FCanvasRect& Rect);
	// Arrange a child
	void ArrangeChild(const FStyleSheet*, FTextProcessor*, const FSharedPtr<FWidget>& Child, const FCanvasRect& Rect);
	// Repaint this area next frame
	void Repaint() const;
	// Mark for rearrange
	void Rearrange();

	// Converts an absolute position to a local position
	ivec2 GetLocalPosition(const ivec2& Absolute) const { return Absolute - m_Rect.GetTopLeftPosition(); }
	// Converts a relative position to an absolute position
	ivec2 GetAbsolutePosition(const ivec2& Local) const { return Local + m_Rect.GetTopLeftPosition(); }

	// Returns the number of children
	int GetNumChildren() const { return m_Children.GetNum(); }
	// Returns true if the widget if found by searching downwards
	bool FindChild(const FWidget*) const;
	// Returns a specific child
	FSharedPtr<FWidget> GetChild(int iChild) const { return m_Children[iChild]; }

	// Returns the rectangle used for layout child widgets
	FCanvasRect GetLayoutRect(const FStyleSheet*) const;
	// Returns the widgets arranged rectangle (not including margin)
	const FCanvasRect& GetRect() const { return m_Rect; }

	// Compare used for repainting
	bool operator != (const FArrangedWidget&) const;

private:
	FWidget* m_pWidget;
	// Widget rectangle
	FCanvasRect m_Rect;
	// Children
	FArray<FSharedPtr<FWidget>> m_Children;
	// Rearrange next frame
	bool m_bRearrange;
};

// ----------------------------------------------------------------
// Class:		FWidget
// Description:	N/A
// ----------------------------------------------------------------
class FWidget : public FClass
{
	F_CLASS_DECLARE(FWidget, FClass);

	friend class FUserInterface;
	friend class FArrangedWidget;

public:
	enum LFlags
	{
		FLAG_UPDATE					= F_BIT(0),	// Update this widget
		FLAG_UPDATE_IN_FOCUS		= F_BIT(1),	// Update this widget only if it's in focus
		FLAG_NO_CLIP				= F_BIT(2), // Skip bounds clipping when painting
		FLAG_NO_NEW_LAYER			= F_BIT(3), // Paint on existing layer
		FLAG_SAVE_USER_SETTINGS		= F_BIT(4),	// This widget saves state to user settings
		FLAG_HIDDEN					= F_BIT(5),	// Widget is hidden and takes no space in the layout
		FLAG_DISABLED				= F_BIT(6),	// Widget does not receive dispatched input
	};

	enum LPaintFlags
	{
		PAINTFLAG_HOVERED		= F_BIT(0),	// Is in focus
		PAINTFLAG_FOCUSED		= F_BIT(1),	// Is hovered by pointing device
	};

	FWidget();
	~FWidget();

	// Construct widget
	virtual void Construct();
	// Setup widget
	virtual bool Setup(const FPropertyMapStringKey&);
	// Update
	virtual void Update(const FStepInfo&) { }
	// Arrange children
	virtual void Arrange(const FStyleSheet*, FTextProcessor*) { }
	// Paint this widget
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Saves user settings into the settings map
	virtual void SaveUserSettings(FPropertyMapStringKey&) const { }

	// Called after all children have been painted
	virtual void OnPostPaintChildren(const FStyleSheet*, FCanvas*, const FCanvasRect&, int /*PaintFlags*/) const { }
	// Returns true if the widget consider itself hit, otherwise false
	virtual bool OnHitTest(const ivec2& Position) const;
	// Called when text is typed. Returns true if event is handled
	virtual bool OnKeyboardType(const FInputState&, const FInputEvent&, const FString&) { return false; }
	// Called when a key is pressed which is not considered as text input. Returns true if event is handled
	virtual bool OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&) { return false; }
	// Called when the mouse position enters this widget
	virtual void OnMouseEnter(const FInputState&) { }
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(const FInputState&) { }
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int /*Button*/) { return false; }
	// Called when a mouse button is double clicked. Returns true if handled otherwise false
	virtual bool OnMouseDoubleClick(const FInputState& InputState, int Button) { return OnMouseClick(InputState, Button); }
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FInputState&, int /*Button*/) { return false; }
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(const FInputState&) { return false; }
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(const FInputState&, int /*Delta*/) { return false; }
	// Called when begin dragging
	virtual FArray<FSharedPtr<FWidget>> OnDrag() { return FArray<FSharedPtr<FWidget>>(); }
	// Called when dragging something over this widget
	virtual bool OnDragOver(const FInputState&) { return false; }
	// Called when a dragged widget is being dropped
	virtual bool OnDrop(const FSharedPtr<FWidget>&, const ivec2& /*DropPosition*/, bool /*bTestCanDrop*/) { return false; }
	// Called when a file is dropped by OS
	virtual bool OnSystemDropFile(const FPath&) { return false; }
	// Called when text is dropped by OS
	virtual bool OnSystemDropText(const FString&) { return false; }
	// Called when this widget gains focus
	virtual void OnFocus();
	// Called when this widget loses focus
	virtual void OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget);
	// Called when a child widget gains focus
	virtual void OnChildFocus(const FSharedPtr<FWidget>& /*ChildWidget*/) { }
	// Called when no child widget no longer have focus
	virtual void OnChildFocusLost(const FSharedPtr<FWidget>& /*FocusedWidget*/) { }
	// Called when removed from user-interface
	virtual void OnRemoved() { m_Arranged.Clear(); }

	// Returns the current widget style
	virtual const FStyle& GetStyle(const FStyleSheet*) const;
	// Returns the event handler if any
	virtual FWidgetEventHandler* GetEventHandler() { return nullptr; }

	// Rearrange this widget next update
	virtual void Rearrange(bool bRepaint = true) { m_Arranged.Rearrange(); if (bRepaint) Repaint(); }
	// Repaint this area next frame
	void Repaint() const { m_Arranged.Repaint(); }

	// Invoke event
	bool InvokeEvent(const FStringHash& EventName);
	// Invoke event
	bool InvokeEvent(const FStringHash& EventName, FWidgetEvent* pEvent);

	// Returns true if the widgets if found by searching upwards
	bool FindParent(const FWidget*) const;
	// Search upwards in the tree until a arranged widget of the specified name is found
	FSharedPtr<FWidget> FindParent(const FStringHash& Name) const;
	// Search upwards in the tree until a arranged widget of the specified class is found
	template <typename T> FSharedPtr<T> FindParent() const;

	// Set widget style
	void SetStyle(const FHashKey& Style);
	// Set hidden state
	void SetHidden(bool bHidden);
	// Set disabled state and repaint, a disabled widget receives no input
	void SetDisabled(bool bDisabled);
	// Set name
	void SetName(const FStringHash& Name) { m_Name = Name; }
	// Set focus event
	void SetFocusEvent(const FStringHash& Event) { m_FocusEvent = Event; }
	// Set focus lost event
	void SetFocusLostEvent(const FStringHash& Event) { m_FocusLostEvent = Event; }
	// Set parent widget
	void SetParent(FWidget* pWidget);

	// Returns true if the widget is hidden
	bool IsHidden() const { return m_Flags.IsSet(FLAG_HIDDEN); }
	// Returns true if the widget is disabled
	bool IsDisabled() const { return m_Flags.IsSet(FLAG_DISABLED); }
	// Returns the flag field
	FFlagField<LFlags>& GetFlagsRef() { return m_Flags; }
	// Returns the flag field
	const FFlagField<LFlags>& GetFlags() const { return m_Flags; }

	// Returns the widget name
	const FStringHash& GetName() const { return m_Name; }
	// Returns the parent widget
	const FSharedPtr<FWidget> GetParent() const { return m_Parent.Lock(); }
	// Returns the margin that defines the empty space around this widgets
	const FCanvasMargin& GetMargin(const FStyleSheet*) const;
	// Returns the border
	const FCanvasMargin& GetBorder(const FStyleSheet*) const;
	// Returns the padding that defines the empty space from the border to the first child widget
	const FCanvasMargin& GetPadding(const FStyleSheet*) const;
	// Returns optional properties for the current named style
	const FPropertyMapHashKey& GetWidgetProperties(const FStyleSheet*) const;
	// Returns the arranged widget
	FArrangedWidget& GetArranged();
	// Returns the arranged widget
	const FArrangedWidget& GetArranged() const;
	// Returns the user interface
	FUserInterface* GetUserInterface() const { return m_pUserInterface; }

	// Returns the widgets desired size including the margin
	ivec2 GetDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize, bool bCalculateHorizontal = true, bool bCalculateVertical = true) const;
	// Returns the input rectangle inset by the border and padding
	FCanvasRect GetContentRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const;

	// Create new widget from string
	FSharedPtr<FWidget> New(const FStringHash& ClassName);
	// Create new widget from string
	static FSharedPtr<FWidget> New(const FStringHash& ClassName, FUserInterface* pUserInterface);
	// Create new widget from type, forwarding any arguments to the constructor
	template <typename T, typename... TArgs> FSharedPtr<T> New(TArgs&&... Args);
	// Create new widget from type, forwarding any arguments to the constructor
	template <typename T, typename... TArgs> static FSharedPtr<T> New(FUserInterface* pUserInterface, TArgs&&... Args);

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

	// Align widget to the layout rectangle
	FCanvasRect Align(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FCanvasRect& LayoutRect);
	// Returns the text color from the style
	const FColor32& GetTextColor(const FStyleSheet* pStyleSheet) const;

protected:
	// Default style name hash
	FHashKey m_DefaultStyleName;
	// Cached pointer to the widgets style
	FCachedStyle m_CachedStyle;
	// Generic flags
	FFlagField<LFlags> m_Flags;
	// Arranged form
	FArrangedWidget m_Arranged;

private:
	// Widget name for identification
	FStringHash m_Name;
	// Focus event
	FStringHash m_FocusEvent;
	// Focus lost event
	FStringHash m_FocusLostEvent;
	// Previous arranged form
	FArrangedWidget m_PreviousArranged;
	// Parent widget
	FWeakPtr<FWidget> m_Parent;
	// Pointer to user interface
	FUserInterface* m_pUserInterface;
};

// ----------------------------------------------------------------
// Function:	FindParent
// Description:	N/A
// ----------------------------------------------------------------
template <typename T>
FSharedPtr<T> FWidget::FindParent() const
{
	if (IsClass<T>())
		return GetThis();

	const auto Parent = GetParent();
	if (Parent)
		return Parent->FindParent<T>();

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	New
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename... TArgs>
FSharedPtr<T> FWidget::New(TArgs&&... Args)
{
	F_ASSERT(GetThis() != nullptr && GetUserInterface() != nullptr);

	FSharedPtr<T> Widget = FClassFactory::Create<T>(static_cast<TArgs&&>(Args)...);
	Widget->m_pUserInterface = GetUserInterface();
	Widget->m_Parent = GetThis();
	Widget->Construct();

	return Widget;
}

// ----------------------------------------------------------------
// Function:	New
// Description:	N/A
// ----------------------------------------------------------------
template <typename T, typename... TArgs>
FSharedPtr<T> FWidget::New(FUserInterface* pUserInterface, TArgs&&... Args)
{
	F_ASSERT(pUserInterface != nullptr);

	FSharedPtr<T> Widget = FClassFactory::Create<T>(static_cast<TArgs&&>(Args)...);
	Widget->m_pUserInterface = pUserInterface;
	Widget->Construct();

	return Widget;
}
