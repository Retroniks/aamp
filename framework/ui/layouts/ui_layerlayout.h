// ----------------------------------------------------------------
// File: ui_layerlayout.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layouts/ui_filllayout.h>

// ----------------------------------------------------------------
// Class:		FLayerLayout
// Description: N/A
// ----------------------------------------------------------------
class FLayer : public FFillLayout
{
	friend class FLayerLayout;

public:
	enum LSizeRule
	{
		SIZERULE_FULLSCREEN,
		SIZERULE_DESIRED
	};

	FLayer();
	~FLayer() { }

	// Changes color for fading
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Reverts color change
	virtual void OnPostPaintChildren(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;

private:
	FSharedPtr<FWidget> m_AlignRelative;
	LSizeRule m_SizeRule;
	FTimestamp m_AddedTime;
};

// ----------------------------------------------------------------
// Class:		FLayerLayout
// Description: N/A
// ----------------------------------------------------------------
class FLayerLayout : public FCompoundWidget
{
	F_CLASS_DECLARE(FLayerLayout, FCompoundWidget);

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Adds a child from a declaration
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const;

	// Adds a new layer to the stack and returns a handle to it [thread-safe]
	FSharedPtr<FLayer> AddLayer(const FSharedPtr<FWidget>& Widget, const FSharedPtr<FWidget>& AlignRelative, FLayer::LSizeRule SizeRule, bool bAnimate);
	// Removes the specified layer [thread-safe]
	bool RemoveLayer(const FSharedPtr<FLayer>&);
	// Returns true if the specified layer is the last [thread-safe]
	bool IsLastLayer(const FSharedPtr<FLayer>&) const;

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	// Layer array
	FArray<FSharedPtr<FLayer>> m_Layers;
	// Layers are usually access from multiple thread so we need to lock
	FMutexReentrant m_Mutex;
};
