// ----------------------------------------------------------------
// File: ui_scrollbar.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FScrollBar
// Description: N/A
// ----------------------------------------------------------------
class FScrollBar : public FWidget
{
	F_CLASS_DECLARE(FScrollBar, FWidget);

public:
	FScrollBar();
	~FScrollBar() { }

	// Construct scroll bar
	virtual bool Construct(FUserInterface* pUI, const FPropertyMapStringKey&) override;
	// Update smooth scrolling
	virtual void OnUpdate(const FStepInfo&) override;
	// Scroll event
	virtual bool OnMouseWheel(const FInputState&, int Delta) override;
	// Move event
	virtual bool OnMouseMove(const FInputState&) override;
	// Click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Release event
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Mouse leave event
	virtual void OnMouseLeave(const FInputState&) override;

	// Scroll n units
	void Scroll(fp32 Amount);
	// Set scroll sensitivity
	void SetSensitivity(fp32 Sensitivity) { m_Sensitivity = Sensitivity; }
	// Set current window and virtual height
	void SetContentHeight(int WindowHeight, int ContentHeight, bool bKeepWindowAtEnd);
	// Set the position of the thumb anywhere within the virtual height
	void SetWindowPosition(int WindowPosition);
	// Returns the visible window height
	int GetWindowHeight() const { return m_WindowHeight; }
	// Returns the visible window top position
	int GetWindowPosition() const;
	// Returns the scroll speed
	fp32 GetScrollSpeed() const { return m_Speed; }

protected:
	// Returns the rectangle of the thumb
	virtual FCanvasRect GetThumbRect(const FCanvasRect& ScrollRect) const pure;

	// Set scroll velocity to zero
	void StopScrolling();
	// Returns the thumb size
	int GetThumbSize() const;

protected:
	// Current scroll speed
	fp32 m_Speed;
	// Current error in scroll speed when truncating to integer
	fp32 m_Error;
	// Scroll sensitivity
	fp32 m_Sensitivity;

	// The height within m_ContentHeight that are visible
	int m_WindowHeight;
	// The starting position of the window within m_ContentHeight
	int m_WindowPosition;
	// Height of content to scroll
	int m_ContentHeight;

	// True if user click and hold on the thumb
	bool m_bDraggingThumb;
	// Offset from thumb where the user clicked. We want to maintain this offset
	int m_ThumbClickOffset;
};

// ----------------------------------------------------------------
// Class:		FScrollBarVertical
// Description: N/A
// ----------------------------------------------------------------
class FScrollBarVertical : public FScrollBar
{
	F_CLASS_DECLARE(FScrollBarVertical, FScrollBar);

public:
	// Paints a vertical scroll bar
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

protected:
	// Returns the rectangle of the thumb
	virtual FCanvasRect GetThumbRect(const FCanvasRect& ScrollRect) const override;
};
