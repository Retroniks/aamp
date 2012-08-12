// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_label.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_util.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FLabel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FLabel : public FWidget
{
	F_CLASS_DECLARE(FLabel, FWidget);

public:
	FLabel();
	~FLabel() { }

	// Construct label
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint label
	virtual void OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

	// Set label text
	void SetText(const FString& Text);
	// Set background image
	void SetBackground(const FHashKey& Background) { m_Background = Background; }

protected:
	// Calculates the labels desired size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

private:
	// Label text
	FString m_Text;
	// Optional background image
	FHashKey m_Background;
	// Cached desired size since measure strings is expensive
	mutable FCachedDesiredSize m_CachedDesiredSize;
};
