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
	virtual void OnUpdate(const FStepInfo&);
	// Scroll event
	virtual bool OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta);

	// Scroll n units
	void Scroll(int Amount);
	// Set current window and virtual height
	void SetHeights(int WindowHeight, int VirtualHeight);
	// Set scroll sensitivity
	void SetSensitivity(int Sensitivity) { m_Sensitivity = Sensitivity; }
	// Set the position of the thumb anywhere within the virtual height
	void SetWindowPosition(int WindowPosition);
	// Returns the scroll value
	int GetScrollValue() const;

private:
	// Set scroll velocity to zero
	void StopScrolling();

protected:
	fp32 m_Speed;
	fp32 m_Error;

	int m_Sensitivity;
	int m_WindowHeight;
	int m_WindowPosition;
	int m_VirtualHeight;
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
	virtual void OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Calculates the desired size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;
};
