// ----------------------------------------------------------------
// File: ui_layerlayout.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/layouts/ui_layout.h>

// ----------------------------------------------------------------
// Class:		FLayerLayout
// Description: N/A
// ----------------------------------------------------------------
class FLayerLayout : public FLayout
{
	F_CLASS_DECLARE(FLayerLayout, FLayout);

public:
	// Arrange children
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Adds a child from a declaration
	virtual void AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties);
	// Returns all children
	virtual void GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const;

	// Pushes a new layer to the stack
	void PushLayer(const FSharedPtr<FWidget>& Widget);
	// Pops a layer from the stack
	void PopLayer();

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	// Layer array
	FArray< FSharedPtr<FWidget> > m_Layers;
	// Layers are usually access from multiple thread so we need to lock
	FMutexReentrant m_Mutex;
};
