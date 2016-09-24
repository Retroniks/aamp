// ----------------------------------------------------------------
// File: ui_listwidgets.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "ui_selectablewidget.h"

// ----------------------------------------------------------------
// Class:		FIconStringListWidget
// Description: N/A
// ----------------------------------------------------------------
class FIconStringListWidget : public FSelectableWidget
{
	F_CLASS_DECLARE(FIconStringListWidget, FSelectableWidget);

public:
	FIconStringListWidget();

	// Paint
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

	// Set text
	void SetText(const FString& Text) { m_Text = Text; m_CachedDesiredSize.MarkDirty(); }
	// Set icon brush name
	void SetIcon(const FHashKey& Name) { m_IconName = Name; m_CachedDesiredSize.MarkDirty(); }
	// Returns current text
	const FString& GetText() const { return m_Text; }
	// Returns current icon
	const FHashKey& GetIcon() const { return m_IconName; }

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	FString m_Text;
	FHashKey m_IconName;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
