// ----------------------------------------------------------------
// File: ui_widget.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/adt/flagfield.h>
#include <framework/base/adt/propertytree.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/raster/canvas.h>
#include "ui_common.h"

class FString;
class FStepInfo;
class FTextProcessor;
class FUserInterface;
class FStyleSheet;
class FInputState;
class FInputEvent;
class FInputEventScanCode;
class FWidgetEventHandler;
class FWidgetEvent;
class FWidget;
class FArrangedWidget;

// ----------------------------------------------------------------
// Class:		FArrangedWidget
// Description: Arranged widget is a widget associated with a
//				position, size and a parent/child hierarchy
// ----------------------------------------------------------------
class FArrangedWidget
{
public:
	FArrangedWidget();
	~FArrangedWidget();

	// Clear
	void Clear();
	// Arrange root widget. This will clear the hierarchy
	void ArrangeRoot(FUserInterface* pUI, const FStyleSheet*, FTextProcessor*, const FSharedPtr<FWidget>& Root, const FCanvasRect& Rect);
	// Arrange a child
	void ArrangeChild(const FStyleSheet*, FTextProcessor*, const FSharedPtr<FWidget>& Child, const FCanvasRect& Rect);
	// Invoke event
	bool InvokeEvent(const FStringHash& NameHash, FWidgetEvent* pEvent) const;
	// Invalidate rectangle
	void InvalidateRect() const;

	// Returns a pointer to the arranged form of a specific widget
	FArrangedWidget* FindArrangedForm(const FSharedPtr<FWidget>&);
	// Returns a pointer to the arranged form of a specific widget
	const FArrangedWidget* FindArrangedForm(const FSharedPtr<FWidget>&) const;
	// Search upwards in the tree until a arranged widget of the specified name is found
	const FArrangedWidget* FindParent(const FStringHash& Name) const;
	// Search upwards in the tree until a arranged widget of the specified class is found
	template <typename T> const FArrangedWidget* FindParent() const;

	// Converts an absolute position to a local position
	ivec2 GetLocalPosition(const ivec2& Absolute) const { return Absolute - m_Rect.GetTopLeftPosition(); }
	// Converts a relative position to an absolute position
	ivec2 GetAbsolutePosition(const ivec2& Local) const { return Local + m_Rect.GetTopLeftPosition(); }
	// Returns the number of children
	int GetNumChildren() const { return m_Children.GetLength(); }
	// Returns the rectangle used for layout child widgets
	FCanvasRect GetLayoutRect(const FStyleSheet*) const;
	// Returns the widgets arranged rectangle (not including margin)
	const FCanvasRect& GetRect() const { return m_Rect; }
	// Returns a specific child
	FArrangedWidget& GetChild (int iChild) { return *m_Children[iChild]; }
	// Returns a specific child
	const FArrangedWidget& GetChild(int iChild) const { return *m_Children[iChild]; }
	// Returns the parent. Will return NULL if this is the root widget
	const FArrangedWidget* GetParent() const { return m_pParent; }
	// Returns the actual widget
	FSharedPtr<FWidget> GetWidget() const { return m_Widget; }
	// Returns the user interface
	FUserInterface* GetUserInterface() const { return m_pUI; }

private:
	// Widget rectangle
	FCanvasRect m_Rect;
	// Pointer to user interface
	FUserInterface* m_pUI;
	// This widget
	FSharedPtr<FWidget> m_Widget;
	// Parent arranged widget
	FArrangedWidget* m_pParent;
	// Children
	FArray<FSharedPtr<FArrangedWidget>> m_Children;
};

// ----------------------------------------------------------------
// Class:		FWidget
// Description: N/A
// ----------------------------------------------------------------
class FWidget : public FClass
{
	F_CLASS_DECLARE(FWidget, FClass);

public:
	enum LFlags
	{
		FLAG_UPDATE				= F_BIT(0),	// Update this widget
		FLAG_UPDATE_IN_FOCUS	= F_BIT(1),	// Update this widget only if it's in focus
		FLAG_NO_CLIP			= F_BIT(2), // Skip bounds clipping when painting

		// TODO: Move to style sheet
		FLAG_TEXT_ALIGN_CENTER	= F_BIT(2),	// Generic flag that the widget may or may not use to align any text content
		FLAG_TEXT_ALIGN_RIGHT	= F_BIT(3),	// ^^^
	};

	enum LPaintFlags
	{
		PAINTFLAG_HOVERED		= F_BIT(0),	// Is in focus
		PAINTFLAG_FOCUSED		= F_BIT(1),	// Is hovered by pointing device
	};

	FWidget();
	~FWidget();

	// Construct widget
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Align widget to the layout rectangle
	virtual FCanvasRect Align(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FCanvasRect& LayoutRect);

	// Update
	virtual void OnUpdate(const FArrangedWidget&, const FStepInfo&) { }
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) { }
	// Paint this widget
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Called after all children have been painted
	virtual void OnPostPaintChildren(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const { }
	// Returns true if the widget consider itself hit, otherwise false
	virtual bool OnHitTest(const FCanvasRect& Rect, const ivec2& Local);
	// Called when text is typed
	virtual void OnKeyboardType(const FArrangedWidget&, const FInputState&, const FInputEvent&, const FString&) { }
	// Called when a key is pressed which is not considered as text input
	virtual void OnKeyboardScanCode(const FArrangedWidget&, const FInputState&, const FInputEvent&, const FInputEventScanCode&)	{ }
	// Called when the mouse position enters this widget
	virtual void OnMouseEnter(const FArrangedWidget&, const FInputState&) { }
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&) { }
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button) { return false; }
	// Called when a mouse button is double clicked. Returns true if handled otherwise false
	virtual bool OnMouseDblClick(const FArrangedWidget& ArrangedWidget, const FInputState& InputState, int Button) { return OnMouseClick(ArrangedWidget, InputState, Button); }
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button) { return false; }
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&) { return false; }
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta) { return false; }
	// Called when begin dragging
	virtual FArray<FSharedPtr<FWidget>> OnDrag() { return FArray<FSharedPtr<FWidget>>(); }
	// Called when dragging something over this widget
	virtual bool OnDragOver(const FArrangedWidget&, const FInputState&) { return false; }
	// Called when a dragged widget is being dropped
	virtual bool OnDrop(const FArrangedWidget&, const FSharedPtr<FWidget>&, const ivec2& DropPosition, bool bTestCanDrop) { return false; }
	// Called when this widget changes focus state
	virtual void OnFocusChanged(const FArrangedWidget&, bool bHaveFocus);
	// Called when a child widget changes focus state
	virtual void OnChildFocusChanged(const FArrangedWidget& ArrangedWidget, const FArrangedWidget& ArrangedChild, bool bHaveFocus) { }
	// Called when removed from user-interface
	virtual void OnRemoved(FUserInterface*) { }

	// Returns the current widget style
	virtual const FStyle& GetStyle(const FStyleSheet*) const;
	// Returns the event handler if any
	virtual FWidgetEventHandler* GetEventHandler() { return nullptr; }

	// Invoke event
	bool InvokeEvent(FUserInterface* pUI, const FStringHash& NameHash, FWidgetEvent* pEvent);

	// Set widget style
	void SetStyle(const FHashKey& Style) { m_DefaultStyleName = Style; }
	// Set name
	void SetName(const FStringHash& Name) { m_Name = Name; }
	// Set focus event
	void SetFocusEvent(const FStringHash& Event) { m_FocusEvent = Event; }
	// Set focus lost event
	void SetFocusLostEvent(const FStringHash& Event) { m_FocusLostEvent = Event; }
	// Returns the widgets desired size including the margin
	ivec2 GetDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize, bool bCalculateHorizontal = true, bool bCalculateVertical = true) const;
	// Returns the widget name
	const FStringHash& GetName() const { return m_Name; }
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
	// Returns the arranged form
	const FSharedPtr<FArrangedWidget>& GetArrangedWidget();

	// Returns the input rectangle but with padding subtracted
	FCanvasRect GetContentRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const;

	// Create widgets from a markup file
	static FSharedPtr<FWidget> CreateFromLayoutFile(const FString& Filename);
	// Create widgets from markup properties
	static FSharedPtr<FWidget> CreateFromLayout(const FPropertyTreeHashKey& PropertyTree);

protected:
	// Called when the FClass is instanced
	virtual void ClassConstruct(const FSharedPtr<FClass>& This);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

	// Returns the text color from the style
	const FColor32& GetTextColor(const FStyleSheet* pStyleSheet) const;

protected:
	// Arranged form
	FSharedPtr<FArrangedWidget> m_ArrangedWidget;
	// Cached pointer to the widgets style
	FCachedStyle m_CachedStyle;
	// Default style name hash
	FHashKey m_DefaultStyleName;
	// Generic flags
	FFlagField<LFlags> m_Flags;
	// Widget name for identification
	FStringHash m_Name;
	// Focus event
	FStringHash m_FocusEvent;
	// Focus lost event
	FStringHash m_FocusLostEvent;
};

// ----------------------------------------------------------------
// Function:	FindParent
// Description: N/A
// ----------------------------------------------------------------
template <typename T>
const FArrangedWidget* FArrangedWidget::FindParent() const
{
	if (m_Widget->IsClass<T>())
		return this;
	if (m_pParent)
		return m_pParent->FindParent<T>();

	return nullptr;
}
