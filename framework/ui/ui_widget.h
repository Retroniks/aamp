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
class FWidget;
class FStepInfo;
class FTextProcessor;
class FUserInterface;
class FStyleSheet;
class FInputState;
class FInputEvent;
class FInputEventScanCode;
class FWidgetEventHandler;
class FWidgetEvent;

// ----------------------------------------------------------------
// Class:		FArrangedWidget
// Description: Arranged widget is a widget associated with a
//				position, size and a parent/child hierarchy
// ----------------------------------------------------------------
class FArrangedWidget
{
public:
	enum LFlags
	{
		FLAG_ALWAYS_ON_TOP		= F_BIT(0),	// Always on top, a second layer of widgets
	};

	FArrangedWidget();
	~FArrangedWidget() { } // Never called so don't put any members that allocate memory in this structure

	// Arrange root widget. This will clear the hierarchy
	void ArrangeRoot(FUserInterface* pUserInterface, const FStyleSheet*, FTextProcessor*, FWidget* pRoot, const FCanvasRect& Rect);
	// Arrange a child
	void ArrangeChild(const FStyleSheet*, FTextProcessor*, FWidget* pChild, const FCanvasRect& Rect, int Flags = 0);
	// Invoke event
	bool InvokeEvent(const FStringHash& NameHash, FWidgetEvent* pEvent) const;
	// Invoke event
	bool InvokeAsyncEvent(const FStringHash& NameHash, FWidgetEvent* pEvent) const;
	// Invalidate rectangle
	void InvalidateRect() const;
	// Returns a pointer to the arranged form of a specific widget
	FArrangedWidget* Find(const FSharedPtr<FWidget>&);
	// Returns a pointer to the arranged form of a specific widget
	const FArrangedWidget* Find(const FSharedPtr<FWidget>&) const;
	// Returns a pointer to the arranged form of a specific widget
	FArrangedWidget* FindParent(const FStringHash& Name);

	// Returns the number of children
	int GetNumChildren() const { return m_nChildren; }
	// Returns the rectangle used for layout child widgets
	FCanvasRect GetLayoutRect(const FStyleSheet*) const;
	// Returns the widgets arranged rectangle (not including margin)
	const FCanvasRect& GetRect() const { return m_Rect; }
	// Returns a specific child
	FArrangedWidget& GetChild(int iChild) { return *m_ppChildren[iChild]; }
	// Returns a specific child
	const FArrangedWidget& GetChild(int iChild) const { return *m_ppChildren[iChild]; }
	// Returns the parent. Will return NULL if this is the root widget
	const FArrangedWidget* GetParent() const { return m_pParent; }
	// Returns the actual widget
	FSharedPtr<FWidget> GetWidget() const;
	// Return flags
	const FFlagField<LFlags>& GetFlags() const { return m_Flags; }
	// Returns the user interface
	FUserInterface* GetUserInterface() const { return m_pUserInterface; }

private:
	// Flags
	FFlagField<LFlags> m_Flags;
	// Widget rectangle
	FCanvasRect m_Rect;
	// Pointer to user interface
	FUserInterface* m_pUserInterface;
	// This widget
	FWidget* m_pWidget;
	// Parent arranged widget
	FArrangedWidget* m_pParent;
	// Children
	FArrangedWidget** m_ppChildren;
	// Current number of children
	uint16 m_nChildren;
	// Maximum number of children the current allocation can hold
	uint16 m_nChildrenCapacity;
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
	// Called when widget get focus
	virtual void OnFocus() { }
	// Called when widget loses focus
	virtual void OnFocusLost() { }
	// Called when user-interface is destroyed
	virtual void OnUserInterfaceDestroyed(FUserInterface*) { }

	// Returns the event handler if any
	virtual FWidgetEventHandler* GetEventHandler() { return nullptr; }

	// Set widget style
	void SetStyle(const FHashKey& Style) { m_StyleName = Style; }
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
	// Returns the style
	const FStyle& GetStyle(const FStyleSheet*) const;
	// Returns the flag field
	const FFlagField<LFlags>& GetFlags() const { return m_Flags; }
	// Returns the flag field
	FFlagField<LFlags>& GetFlagsRef() { return m_Flags; }

	// Returns the input rectangle but with padding subtracted
	FCanvasRect GetContentRect(const FStyleSheet* pStyleSheet, const FCanvasRect& Rect) const;

	// Create widgets from a markup file
	static FSharedPtr<FWidget> CreateFromFile(const FString& Filename);
	// Create widgets from markup properties
	static FSharedPtr<FWidget> CreateFromPropertyTree(const FPropertyTreeHashKey& PropertyTree);

protected:
	// Called when the FClass is instanced
	virtual void ClassConstruct(const FSharedPtr<FClass>& This);
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

protected:
	// Cached pointer to the widgets style
	FCachedStyle m_CachedStyle;
	// Style name hash
	FHashKey m_StyleName;
	// Generic flags
	FFlagField<LFlags> m_Flags;
	// Widget name for identification
	FStringHash m_Name;
};
