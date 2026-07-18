// ----------------------------------------------------------------
// File: ui_layerlayout.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/ui/layout/ui_filllayout.h>

// ----------------------------------------------------------------
// Class:		FLayerLayout
// Description:	N/A
// ----------------------------------------------------------------
class FLayer : public FFillLayout
{
	friend class FLayerLayout;

public:
	enum LLayerSizeRule
	{
		LAYERSIZERULE_FILL,				// Layer fills entire space
		LAYERSIZERULE_DESIRED,			// Use the widgets desired size
	};

	enum LLayerFlags
	{
		FLAG_MODAL			= F_BIT(0),
		FLAG_ANIMATE		= F_BIT(1),
		FLAG_DIM_BACKGROUND = F_BIT(2),
		FLAG_PASS_THROUGH	= F_BIT(3),
	};

	FLayer();
	~FLayer() { }

	// Changes color for fading
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Arrange child
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Hit-test only the child when pass-through is enabled
	virtual bool OnHitTest(const ivec2& Position) const override;
	// Reverts color change
	virtual void OnPostPaintChildren(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

private:
	// Utility function to animate and align the arranged rectangle. Returns true if an animation is ongoing
	bool AnimateAndAlignRect(const FStyleSheet* pStyleSheet, FCanvasRect& LayerRect);

	FWeakPtr<FWidget> m_AlignRelative;
	FWeakPtr<FWidget> m_FocusBeforeOpen;
	FFlagField<LLayerFlags> m_LayerFlags;
	LLayerSizeRule m_LayerSizeRule;
	FTime m_AddedTime;
};

// ----------------------------------------------------------------
// Class:		FLayerLayout
// Description:	N/A
// ----------------------------------------------------------------
class FLayerLayout : public FCompoundWidget
{
	F_CLASS_DECLARE(FLayerLayout, FCompoundWidget);

public:
	// Arrange children
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Adds a child from a declaration
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties) override;
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const override;

	// Adds a new layer to the stack and returns a handle to it [thread-safe]
	FSharedPtr<FLayer> AddLayer(const FSharedPtr<FWidget>& Widget, const FSharedPtr<FWidget>& AlignRelative, FLayer::LLayerSizeRule SizeRule, int LayerFlags);
	// Removes the specified layer [thread-safe]
	bool RemoveLayer(const FSharedPtr<FLayer>&);
	// Returns true if the specified layer is the last [thread-safe]
	bool IsLastLayer(const FSharedPtr<FLayer>&) const;

	// Utility function for finding the first parent layer to a widget
	static FSharedPtr<FLayerLayout> FindParentLayerLayout(FUserInterface*, const FSharedPtr<FWidget>&);

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	// Layer array
	FArray<FSharedPtr<FLayer>> m_Layers;
	// Layers are usually access from multiple thread so we need to lock
	FMutex m_Mutex;
};
