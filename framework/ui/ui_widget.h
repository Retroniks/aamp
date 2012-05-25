// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_widget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/class.h>
#include <framework/base/adt/propertytree.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/raster/canvas.h>

class FString;
class FInputState;
class FInputEvent;
class FInputEventScanCode;
class FWidget;
class FUIStyle;
class FUIDisplay;
class FUIEventDispatcher;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FArrangedWidget
// Description: Widget associated with a position and size
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FArrangedWidget
{
	FArrangedWidget() : m_pWidget(0x0) { }
	// Arrange child
	void ArrangeChild(FUIStyle* pStyle, FWidget* pChild, const FCanvasRect& Rect);
	// Returns the rectangle to arrange children
	FCanvasRect GetChildRect() const;

	// Children
	FArray<FArrangedWidget> m_Children;
	// This widget
	FWidget* m_pWidget;
	// Widget rectangle
	FCanvasRect m_Rect;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidget : public FClass
{
	F_CLASS_DECLARE(FWidget, FClass);

public:
	enum LSizeRule
	{
		SIZERULE_AUTO, // Use the widgets desired size
		SIZERULE_FILL, // Fill entire space
	};

	enum LPaintFlags
	{
		PAINTFLAG_HOVERED = F_BIT(0), // Is in focus
		PAINTFLAG_FOCUSED = F_BIT(1), // Is hovered by pointing device
	};

	FWidget();
	~FWidget();

	// Construct widget
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Align widget to the layout rectangle
	virtual FCanvasRect Align(FUIStyle* pStyle, const FCanvasRect& LayoutRect);

	// Arrange children
	virtual void OnArrange(FUIStyle*, FArrangedWidget&) { }
	// Paint this widget
	virtual void OnPaint(FUIStyle*, FCanvas*, const FCanvasRect&, int PaintFlags) { }
	// Returns true if the widget consider itself hit, otherwise false
	virtual bool OnHitTest(const FCanvasRect& Rect, const ivec2& Local);
	// Called when text is typed
	virtual void OnKeyboardType(FUIDisplay*, const FInputState&, const FInputEvent&, const FString&) { }
	// Called when a key is pressed which is not considered as text input
	virtual void OnKeyboardScanCode(FUIDisplay*, const FInputState&, const FInputEvent&, const FInputEventScanCode&)	{ }
	// Called when the mouse position enters this widget
	virtual void OnMouseEnter(FUIDisplay*, const FInputState&) { }
	// Called when the mouse position leaves this widget
	virtual void OnMouseLeave(FUIDisplay*, const FInputState&) { }
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(FUIDisplay*, const FInputState&, int Button) { return false; }
	// Called when a mouse button is double clicked. Returns true if handled otherwise false
	virtual bool OnMouseDblClick(FUIDisplay* pWidgetDisplay, const FInputState& InputState, int Button)	{ return OnMouseClick(pWidgetDisplay, InputState, Button); }
	// Called when a mouse button is released. Returns true if handled otherwise false
	virtual bool OnMouseRelease(FUIDisplay*, const FInputState&, int Button) { return false; }
	// Called when the mouse moves. Returns true if handled otherwise false
	virtual bool OnMouseMove(FUIDisplay*, const FInputState&) { return false; }
	// Called when the mouse wheel moves. Returns true if handled otherwise false
	virtual bool OnMouseWheel(FUIDisplay*, const FInputState&, int Delta) { return false; }

	// Returns the widgets preferred size
	virtual ivec2 GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const;

	// Returns the margin that defines the empty space around this widgets
	const FCanvasMargin& GetMargin() const { return m_Margin; }
	// Returns the event context. Can be null
	FUIEventDispatcher* GetEventContext() { return m_pEventContext; }

	// Create widgets from a markup file
	static FSharedPtr<FWidget> CreateFromFile(const FString& Filename);
	// Create widgets from markup properties
	static FSharedPtr<FWidget> CreateFromPropertyTree(const FPropertyTreeHashKey& PropertyTree);

protected:
	// Fixed width. Only valid if > 0
	int16 m_FixedWidth;
	// Fixed width. Only valid if > 0
	int16 m_FixedHeight;
	// Size rule
	LSizeRule m_SizeRule;
	// Vertical alignment
	FRectVerticalAlign m_VerticalAlignment;
	// Horizontal alignment
	FRectHorizontalAlign m_HorizontalAlignment;
	// The space around this widgets
	FCanvasMargin m_Margin;
	//
	FUIEventDispatcher* m_pEventContext;
};
