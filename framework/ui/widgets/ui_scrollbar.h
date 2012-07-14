// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_scrollbar.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FScrollBar
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FScrollBar : public FWidget
{
	F_CLASS_DECLARE(FScrollBar, FWidget);

	enum LScrollUnit
	{
		UNIT_VALUE,
		UNIT_PERCENT
	};

public:
	FScrollBar();
	~FScrollBar() { }

	// Construct scroll bar
	virtual bool Construct(const FPropertyTreeHashKey&);
	// 
	virtual bool OnMouseWheel(const FArrangedWidget&, const FInputState&, int Delta);

	// Scroll n units
	void Scroll(int nSteps);

	// Set current window and virtual height
	void SetHeights(int WindowHeight, int VirtualHeight);
	// Set scroll speed
	void SetScrollSpeed(int Speed) { m_ScrollSpeed = Speed; }
	// Set the position of the thumb anywhere within the virtual height
	void SetThumbPosition(int ThumbPosition);
	// Returns the scroll value
	int GetScrollValue() const { return m_ThumbPosition; }

protected:
	int m_ScrollSpeed;
	int m_WindowHeight;
	int m_VirtualHeight;
	int m_ThumbPosition;
	LScrollUnit m_ScrollUnit;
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
	virtual void OnPaint(FUIStyle*, FCanvas*, const FCanvasRect&, int PaintFlags);
	// Calculates the desired size
	virtual ivec2 GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;
};
