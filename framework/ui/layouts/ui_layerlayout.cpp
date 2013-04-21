// ----------------------------------------------------------------
// File: ui_layerlayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "ui_layerlayout.h"

F_CLASS_REGISTER(FLayerLayout);

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);

	const FCanvasRect& LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	for (int i = 0; i < m_Layers.GetLength(); i++)
		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Layers[i], LayoutRect);
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	PushLayer(Widget);
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);
	rArray = m_Layers;
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FLayerLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	return LayoutSize;
}

// ----------------------------------------------------------------
// Function:	PushLayer
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::PushLayer(const FSharedPtr<FWidget>& Widget)
{
	F_ASSERT(Widget != nullptr);
	F_SCOPE_LOCK_MUTEX(m_Mutex);
	m_Layers.PushBack(Widget);
}

// ----------------------------------------------------------------
// Function:	PopLayer
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::PopLayer()
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);
	m_Layers.PopBack();
}
