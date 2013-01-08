// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_scrollbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FScrollBar : public FWidget
{
	F_CLASS_DECLARE(FScrollBar, FWidget);

public:
	FScrollBar();
	~FScrollBar() { }

	// Construct scroll bar
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Update smooth scrolling
	virtual void OnUpdate(const FArrangedWidget&, const FStepInfo&);
	// Scroll event
	virtual bool OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta);
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Move event
	virtual bool OnMouseMove(const FArrangedWidget&, const FInputState&);

	// Scroll n units
	void Scroll(int Amount);
	// Set current window and virtual height
	void SetContentHeight(int WindowHeight, int ContentHeight);
	// Set scroll sensitivity
	void SetSensitivity(int Sensitivity) { m_Sensitivity = Sensitivity; }
	// Set the position of the thumb anywhere within the virtual height
	void SetWindowPosition(int WindowPosition);
	// Returns the scroll value
	int GetScrollValue() const;
	// Returns the scoll speed
	float GetScrollSpeed() const { return m_Speed; }

protected:
	// Set scroll velocity to zero
	void StopScrolling();
	// Returns the thumb size
	int GetThumbSize() const;

protected:
	fp32 m_Speed;
	fp32 m_Error;

	int m_Sensitivity;
	int m_WindowHeight;
	int m_WindowPosition;
	int m_ContentHeight;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScrollBarVertical
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FScrollBarVertical : public FScrollBar
{
	F_CLASS_DECLARE(FScrollBarVertical, FScrollBar);

public:
	// Paints a vertical scroll bar
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;
};
