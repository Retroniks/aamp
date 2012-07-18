// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_label.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/ui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FLabel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FLabel : public FWidget
{
	F_CLASS_DECLARE(FLabel, FWidget);

public:
	// Construct label
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint label
	virtual void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags);

	// Set label text
	void SetText(const FString& Text);

protected:
	// Calculates the labels desired size
	virtual ivec2 GetLocalDesiredSize(FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

private:
	FString m_Text;
	mutable FCachedDesiredSize m_DesiredSize;
};
