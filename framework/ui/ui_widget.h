// ----------------------------------------------------------------
// File: ui_widget.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/types/flagfield.h>
#include <framework/base/container/propertymap.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/raster/canvas.h>
#include "ui_common.h"

class FArrangedWidget;
class FInputEvent;
class FInputEventScanCode;
class FInputState;
class FStepInfo;
class FString;
class FStyleSheet;
class FTextProcessor;
class FUserInterface;
class FWidget;
class FWidgetEvent;
class FWidgetEventHandler;

// ----------------------------------------------------------------
// Class:		FArrangedWidget
// Description: Arranged widget is a widget associated with a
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
	void ArrangeRoot(FUserInterface* pUI, const FStyleSheet*, FTextProcessor*, const FSharedPtr<FWidget>& Root, const FCanvasRect& Rect);
	// Arrange a child
	void ArrangeChild(const FStyleSheet*, FTextProcessor*, const FSharedPtr<FWidget>& Child, const FCanvasRect& Rect);
	// Repaint this area next frame
	void Repaint() const;
	// Mark for rearrange
	void Rearrange();

	// Returns true if the widgets if found by searching downwards
	bool FindChild(const FWidget*) const;
	// Returns true if the widgets if found by searching upwards
	bool FindParent(const FWidget*) const;
	// Search upwards in the tree until a arranged widget of the specified name is found
	FSharedPtr<FWidget> FindParent(const FStringHash& Name) const;
	// Search upwards in the tree until a arranged widget of the specified class is found
	template <typename T> FSharedPtr<T> FindParent() const;

	// Converts an absolute position to a local position
	ivec2 GetLocalPosition(const ivec2& Absolute) const { return Absolute - m_Rect.GetTopLeftPosition(); }
	// Converts a relative position to an absolute position
	ivec2 GetAbsolutePosition(const ivec2& Local) const { return Local + m_Rect.GetTopLeftPosition(); }
	// Returns the number of children
	int GetNumChildren() const { return m_Children.GetNum(); }
	// Returns the rectangle used for layout child widgets
	FCanvasRect GetLayoutRect(const FStyleSheet*) const;
	// Returns the widgets arranged rectangle (not including margin)
	const FCanvasRect& GetRect() const { return m_Rect; }
	// Returns the parent. Will return NULL if this is the root widget
	FWeakPtr<FWidget> GetParent() const { return m_Parent; }
	// Returns a specific child
	FSharedPtr<FWidget> GetChild(int iChild) const { return m_Children[iChild]; }
	// Returns the user interface
	FUserInterface* GetUserInterface() const { return m_pUI; }
	// Returns true if widget currently is arranged in a user interface
	bool IsArranged() const { return m_pUI != nullptr; }
	// Compare used for repainting
	bool operator != (const FArrangedWidget&) const;

private:
	FWidget* m_pWidget;
	// Widget rectangle
	FCanvasRect m_Rect;
	// User interface arranged in
	FUserInterface* m_pUI;
	// Parent
	FWeakPtr<FWidget> m_Parent;
	// Children
	FArray<FSharedPtr<FWidget>> m_Children;
	// Rearrange next frame
	bool m_bRearrange;
};

// ----------------------------------------------------------------
// Class:		FWidget
// Description: N/A
// ----------------------------------------------------------------
class FWidget : public FClass
{
	F_CLASS_DECLARE(FWidget, FClass);

	friend class FUserInterface;
	friend class FArrangedWidget;

public:
	enum LFlags
	{
		FLAG_UPDATE				= F_BIT(0),	// Update this widget
		FLAG_UPDATE_IN_FOCUS	= F_BIT(1),	// Update this widget only if it's in focus
		FLAG_NO_CLIP			= F_BIT(2), // Skip bounds clipping when painting
		FLAG_NO_NEW_LAYER		= F_BIT(3), // Paint on existing layer
	};

	enum LPaintFlags
	{
		PAINTFLAG_HOVERED		= F_BIT(0),	// Is in focus
		PAINTFLAG_FOCUSED		= F_BIT(1),	// Is hovered by pointing device
	};

	FWidget();
	~FWidget();

	// Construct widget
	virtual void ConstructClass() { }
	// Construct widget
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&);

	// Update
	virtual void OnUpdate(const FStepInfo&) { }
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) { }
	// Paint this widget
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Called after all children have been painted
	virtual void OnPostPaintChildren(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const { }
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
	virtual bool OnMouseClick(const FInputState&, int Button) { return false; }
	// Called when a mouse button is double clicked. Returns true if handled otherwise false
	virtual bool OnMouseDblClick(const FInputState& InputState, int Button) { return OnMouseClick(InputState, Button); }
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FInputState&, int Button) { return false; }
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(const FInputState&) { return false; }
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(const FInputState&, int Delta) { return false; }
	// Called when begin dragging
	virtual FArray<FSharedPtr<FWidget>> OnDrag() { return FArray<FSharedPtr<FWidget>>(); }
	// Called when dragging something over this widget
	virtual bool OnDragOver(const FInputState&) { return false; }
	// Called when a dragged widget is being dropped
	virtual bool OnDrop(const FSharedPtr<FWidget>&, const ivec2& DropPosition, bool bTestCanDrop) { return false; }
	// Called when this widget gains focus
	virtual void OnFocus();
	// Called when this widget loses focus
	virtual void OnFocusLost(const FSharedPtr<FWidget>& FocusedWidget);
	// Called when a child widget gains focus
	virtual void OnChildFocus(const FSharedPtr<FWidget>& ChildWidget) { }
	// Called when no child widget no longer have focus
	virtual void OnChildFocusLost(const FSharedPtr<FWidget>& FocusedWidget) { }
	// Called when removed from user-interface
	virtual void OnRemoved(FUserInterface*) { }

	// Returns the current widget style
	virtual const FStyle& GetStyle(const FStyleSheet*) const;
	// Returns the event handler if any
	virtual FWidgetEventHandler* GetEventHandler() { return nullptr; }

	// Rearrange this widget next update
	virtual void Rearrange(bool bRepaint = true) { m_Arranged.Rearrange(); if (bRepaint) Repaint(); }
	// Repaint this area next frame
	void Repaint() const { m_Arranged.Repaint(); }

	// Invoke event
	bool InvokeEvent(const FStringHash& EventName, FWidgetEvent* pEvent);
	// Invoke event
	bool InvokeEvent(FUserInterface* pUI, const FStringHash& EventName, FWidgetEvent* pEvent);

	// Set widget style
	void SetStyle(const FHashKey& Style) { m_DefaultStyleName = Style; }
	// Set name
	void SetName(const FStringHash& Name) { m_Name = Name; }
	// Set focus event
	void SetFocusEvent(const FStringHash& Event) { m_FocusEvent = Event; }
	// Set focus lost event
	void SetFocusLostEvent(const FStringHash& Event) { m_FocusLostEvent = Event; }
	// Set parent widget
	void SetParent(FWidget* pWidget);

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
	// Returns the flag field
	const FFlagField<LFlags>& GetFlags() const { return m_Flags; }
	// Returns the flag field
	FFlagField<LFlags>& GetFlagsRef() { return m_Flags; }
	// Returns true if widget currently is arranged in a user interface
	bool IsArranged() const { return m_Arranged.IsArranged();  }
	// Returns the arranged widget
	FArrangedWidget& GetArranged();
	// Returns the arranged widget
	const FArrangedWidget& GetArranged() const;
	// Returns the user interface
	FUserInterface* GetUserInterface() const { return m_pUserInterface; }

	// Returns the widgets desired size including the margin
	ivec2 GetDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize, bool bCalculateHorizontal = true, bool bCalculateVertical = true) const;
	// Returns the input rectangle but with padding subtracted
	FCanvasRect GetContentRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const;

	// Create widgets from a markup file
	static FSharedPtr<FWidget> CreateFromLayoutFile(FUserInterface* pUI, const FString& Filename);
	// Create widgets from markup properties
	static FSharedPtr<FWidget> CreateFromLayout(FUserInterface* pUI, const FPropertyMapStringKey& PropertyTree);

	static FSharedPtr<FWidget> New(const FString& ClassName, FWidget* pParent);
	static FSharedPtr<FWidget> New(const FString& ClassName, FUserInterface* pUserInterface);
	template <typename T> static FSharedPtr<T> New(FWidget* pParent);
	template <typename T> static FSharedPtr<T> New(FUserInterface* pUserInterface);

protected:
	// Called when the FClass is instanced
	virtual void ClassConstruct(const FSharedPtr<FClass>& This) override;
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
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FSharedPtr<T> FWidget::New(FWidget* pParent)
{
	F_ASSERT(pParent != nullptr && pParent->GetThis() != nullptr && pParent->GetUserInterface() != nullptr);

	FSharedPtr<T> Widget = FClassFactory::Create<T>();
	Widget->m_Parent = pParent->GetThis();
	Widget->m_pUserInterface = pParent->GetUserInterface();
	Widget->ConstructClass();

	return Widget;
}

// ----------------------------------------------------------------
// Function:	New
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FSharedPtr<T> FWidget::New(FUserInterface* pUserInterface)
{
	F_ASSERT(pUI != nullptr);

	FSharedPtr<T> Widget = FClassFactory::Create<T>();
	Widget->m_pUserInterface = pUserInterface;
	Widget->ConstructClass();

	return Widget;
}

// ----------------------------------------------------------------
// Function:	FindParent
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
FSharedPtr<T> FArrangedWidget::FindParent() const
{
	if (m_pWidget->IsClass<T>())
		return m_pWidget->GetThis();

	const auto Parent = m_Parent.Lock();
	if (Parent)
		return Parent->GetArranged().FindParent<T>();

	return nullptr;
}
