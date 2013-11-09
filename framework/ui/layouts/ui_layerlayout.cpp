// ----------------------------------------------------------------
// File: ui_layerlayout.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_layerlayout.h"

F_CLASS_REGISTER(FLayerLayout);

// ----------------------------------------------------------------
// Function:	FLayer
// Description: N/A
// ----------------------------------------------------------------
FLayer::FLayer()
{
	m_Flags.Add(FWidget::FLAG_NO_CLIP);
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FLayer::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	FColor32 Color = F_COLOR_WHITE;

	const bool bAnimateEnabled = pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE);
	const FStyle& Style = GetChild()->GetStyle(pStyleSheet);

	if (bAnimateEnabled && Style.m_Animation.IsSet(FStyle::ANIMATION_FADE))
	{
		FTime TimeSinceOpen = m_AddedTime;
		if (TimeSinceOpen < 0.2 && pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE))
			Color.SetAlphaF32(fp32(TimeSinceOpen) * 5.0f);

		pCanvas->PushColor(Color);
	}

	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);
}

// ----------------------------------------------------------------
// Function:	OnPostPaintChildren
// Description: N/A
// ----------------------------------------------------------------
void FLayer::OnPostPaintChildren(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const bool bAnimateEnabled = pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE);
	const FStyle& Style = GetChild()->GetStyle(pStyleSheet);
	
	if (bAnimateEnabled && Style.m_Animation.IsSet(FStyle::ANIMATION_FADE))
	{
		pCanvas->PopColor();
	}
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);

	const FCanvasRect& LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

	for (int i = 0; i < m_Layers.GetLength(); i++)
	{
		const FSharedPtr<FLayer>& Layer = m_Layers[i];
		const FStyle& Style = Layer->GetChild()->GetStyle(pStyleSheet);

		FCanvasRect LayerRect = LayoutRect;

		if (Layer->m_SizeRule == FLayer::SIZERULE_DESIRED)
		{
			const ivec2 DesiredSize = Layer->GetChild()->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions());
			LayerRect = FCanvasRect::SizeConstruct(DesiredSize);
		}

		// Animate
		const bool bAnimateEnabled = pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE);
		if (bAnimateEnabled && Style.m_Animation.IsAnySet(FStyle::ANIMATION_WIDTH | FStyle::ANIMATION_HEIGHT))
		{
			FTime TimeSinceOpen = Layer->m_AddedTime;
			if (TimeSinceOpen < 0.2)
			{
				fp32 AnimTime = FMath::SinStep(0.0f, 0.2f, (fp32)TimeSinceOpen);
				if (Style.m_Animation.IsSet(FStyle::ANIMATION_WIDTH))
					LayerRect.SetWidth( FMath::RoundInt(LayerRect.GetWidth() * AnimTime) );
				if (Style.m_Animation.IsSet(FStyle::ANIMATION_HEIGHT))
					LayerRect.SetHeight( FMath::RoundInt(LayerRect.GetHeight() * AnimTime) );
			}
		}

		// Align
		if (Layer->m_AlignRelative)
		{
			const FUserInterface* pUI = rArrangedWidget.GetUserInterface();
			const FArrangedWidget* pAlignRelative = pUI->FindArrangedWidget(Layer->m_AlignRelative);
			LayerRect.Align(pAlignRelative->GetRect(), Style.m_HorizontalAlignment, Style.m_VerticalAlignment);
		}

		rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, Layer, LayerRect);
	}
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	AddLayer(Widget, FSharedPtr<FWidget>(), FLayer::SIZERULE_FULLSCREEN, false);
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FLayerLayout::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);
	for (int i = 0; i < m_Layers.GetLength(); i++)
		rArray.PushBack(m_Layers[i]);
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
// Function:	AddLayer
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FLayer> FLayerLayout::AddLayer(const FSharedPtr<FWidget>& Widget, const FSharedPtr<FWidget>& AlignRelative, FLayer::LSizeRule SizeRule, bool bAnimate)
{
	F_ASSERT(Widget != nullptr);
	F_SCOPE_LOCK_MUTEX(m_Mutex);

	FSharedPtr<FLayer> Layer = FClassFactory::Create<FLayer>();
	Layer->SetChild(Widget);
	Layer->m_SizeRule = SizeRule;
	Layer->m_AlignRelative = AlignRelative;
	
	if (bAnimate)
		Layer->m_AddedTime.Snapshot();

	m_Layers.PushBack(Layer);

	return Layer;
}

// ----------------------------------------------------------------
// Function:	RemoveLayer
// Description: N/A
// ----------------------------------------------------------------
bool FLayerLayout::RemoveLayer(const FSharedPtr<FLayer>& Layer)
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);
	return m_Layers.Remove(Layer);
}

// ----------------------------------------------------------------
// Function:	IsLastLayer
// Description: N/A
// ----------------------------------------------------------------
bool FLayerLayout::IsLastLayer(const FSharedPtr<FLayer>& Layer) const
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);
	if (m_Layers.IsNonEmpty())
		return m_Layers.GetLast() == Layer;
	else
		return false;
}
