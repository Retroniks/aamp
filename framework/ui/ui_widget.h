// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_widget.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/class.h>
#include <framework/base/adt/flagfield.h>
#include <framework/base/adt/propertytree.h>
#include <framework/base/math/vec2.h>
#include <framework/graphics/raster/canvas.h>

class FString;
class FStepInfo;
class FInputState;
class FInputEvent;
class FInputEventScanCode;
class FUIStyle;
class FUIDisplay;
class FUIEventDispatcher;
class FWidget;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCachedDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCachedDesiredSize
{
public:
	FCachedDesiredSize() : m_bDirty(true) { }

	// Assigns a new size and clear dirty flag
	void Refresh(FUIStyle* pStyle, const ivec2& DesiredSize) { m_pStyle = pStyle; m_DesiredSize = DesiredSize; m_bDirty = false; }
	// Returns true if the current desired size is out-of-date
	bool IsDirty(FUIStyle* pStyle) const { return m_bDirty || m_pStyle != pStyle; }
	// Sets the dirty flag
	void MarkDirty() { m_bDirty = true; }

	// Returns the current size
	operator const ivec2& () const { return m_DesiredSize; }

private:
	FUIStyle* m_pStyle;
	ivec2 m_DesiredSize;
	bool m_bDirty;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FArrangedWidget
// Description: Widget associated with a position, size and a
//				hierarchy
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FArrangedWidget
{
	FArrangedWidget() : m_pParent(0x0), m_pWidget(0x0) { }
	// Arrange a child
	void ArrangeChild(FUIStyle* pStyle, FWidget* pChild, const FCanvasRect& Rect);
	// Returns the rectangle
	const FCanvasRect& GetRect() const { return m_Rect; }
	// Returns the rectangle minus padding
	FCanvasRect GetLayoutRect() const;
	// Returns a pointer to the arranged form of a widget
	FArrangedWidget* Find(const FSharedPtr<FWidget>&);
	// Invoke event
	void InvokeEvent(const FStringHash& NameHash, class FUIEvent* pEvent) const;

	// Children
	FArray<FArrangedWidget> m_Children;
	// Parent arranged widget
	FArrangedWidget* m_pParent;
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
		SIZERULE_AUTO,						// Use the widgets desired size
		SIZERULE_FILL,						// Fill entire space
	};

	enum LFlag
	{
		FLAG_CALL_UPDATE		= F_BIT(0),	// Update this widget
		FLAG_TEXT_ALIGN_LEFT	= F_BIT(1),	// Generic flag that the widget may or may not use to align any text content
		FLAG_TEXT_ALIGN_CENTER	= F_BIT(2),	// ^^^
		FLAG_TEXT_ALIGN_RIGHT	= F_BIT(3),	// ^^^
	};

	enum LPaintFlag
	{
		PAINTFLAG_HOVERED		= F_BIT(0),	// Is in focus
		PAINTFLAG_FOCUSED		= F_BIT(1),	// Is hovered by pointing device
	};

	FWidget();
	~FWidget();

	// Construct widget
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Align widget to the layout rectangle
	virtual FCanvasRect Align(FUIStyle* pStyle, FCanvasRect LayoutRect);

	// Update
	virtual void OnUpdate(const FStepInfo&) { }
	// Arrange children
	virtual void OnArrange(FUIStyle*, FArrangedWidget&) { }
	// Paint this widget
	virtual void OnPaint(FUIStyle*, FCanvas*, const FCanvasRect&, int PaintFlags) { }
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

	// Returns the event dispatcher if any
	virtual FUIEventDispatcher* GetEventDispatcher() { return 0x0; }

	// Set margin that defines the empty space around this widget
	void SetMargin(const FCanvasMargin& Margin) { m_Margin = Margin; }
	// Returns the widget name
	const FStringHash& GetName() const { return m_Name; }
	// Returns the margin that defines the empty space around this widgets
	const FCanvasMargin& GetMargin() const { return m_Margin; }
	// Returns the widgets preferred size including the margin
	ivec2 GetDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;
	// Returns the flag field
	const FFlagField32& GetFlags() const { return m_Flags; }

	// Create widgets from a markup file
	static FSharedPtr<FWidget> CreateFromFile(const FString& Filename);
	// Create widgets from markup properties
	static FSharedPtr<FWidget> CreateFromPropertyTree(const FPropertyTreeHashKey& PropertyTree);

protected:
	// Returns the widgets preferred size
	virtual ivec2 GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

protected:
	// Generic flags
	FFlagField32 m_Flags;
	// Widget name for identification
	FStringHash m_Name;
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
};
