// ----------------------------------------------------------------
// File: ui_layerlayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include <framework/base/system/system.h>
#include "ui_layerlayout.h"

F_CLASS_REGISTER(FLayerLayout);

// ----------------------------------------------------------------
// Function:	FLayer
// Description:	N/A
// ----------------------------------------------------------------
FLayer::FLayer()
{
	m_Flags.Add(FWidget::FLAG_NO_CLIP);
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void FLayer::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	FColor32 Color = F_COLOR_WHITE;

	const bool bAnimateEnabled = m_LayerFlags.IsSet(FLAG_ANIMATE) && pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE);
	const FStyle& Style = GetChild()->GetStyle(pStyleSheet);

	if (bAnimateEnabled && Style.m_Animation.IsSet(FStyle::ANIMATION_FADE))
	{
		const FDuration TimeSinceOpen = FPlatform::GetMonotonicTime() - m_AddedTime;
		if (TimeSinceOpen < Style.m_AnimDuration && pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE))
		{
			Color.SetAlphaF32(float32(TimeSinceOpen.ToSecondsF64() / Style.m_AnimDuration.ToSecondsF64()));
			Repaint(); // Keep repainting
		}

		pCanvas->PushColor(Color);
	}

	if (m_LayerFlags.IsSet(FLAG_DIM_BACKGROUND))
		pCanvas->PaintRect(Rect, FColor32(0, 0, 0, 64));

	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FLayer::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	if (m_Child)
	{
		FCanvasRect LayerRect = m_Arranged.GetLayoutRect(pStyleSheet);

		if (m_LayerSizeRule == LAYERSIZERULE_DESIRED && m_LayerFlags.IsSet(FLAG_MODAL))
		{
			// LAYERSIZERULE_DESIRED && FLAG_MODAL
			const ivec2 DesiredSize = m_Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayerRect.GetDimensions());
			LayerRect = FCanvasRect::SizeConstruct(DesiredSize);

			if (AnimateAndAlignRect(pStyleSheet, LayerRect))
				Rearrange();
		}

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Child, LayerRect);
	}
}

// ----------------------------------------------------------------
// Function:	OnHitTest
// Description:	N/A
// ----------------------------------------------------------------
bool FLayer::OnHitTest(const ivec2& Position) const
{
	if (!m_LayerFlags.IsSet(FLAG_PASS_THROUGH))
		return LSuperClass::OnHitTest(Position);

	return m_Child && m_Child->OnHitTest(Position);
}

// ----------------------------------------------------------------
// Function:	OnPostPaintChildren
// Description:	N/A
// ----------------------------------------------------------------
void FLayer::OnPostPaintChildren(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& /*Rect*/, int /*PaintFlags*/) const
{
	const bool bAnimateEnabled = m_LayerFlags.IsSet(FLAG_ANIMATE) && pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE);
	const FStyle& Style = GetChild()->GetStyle(pStyleSheet);

	if (bAnimateEnabled && Style.m_Animation.IsSet(FStyle::ANIMATION_FADE))
	{
		pCanvas->PopColor();
	}
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
bool FLayer::AnimateAndAlignRect(const FStyleSheet* pStyleSheet, FCanvasRect& LayerRect)
{
	float32 AnimTime = 1.0f;

	// Animate
	const FStyle& Style = m_Child->GetStyle(pStyleSheet);
	const bool bAnimateEnabled = m_LayerFlags.IsSet(FLAG_ANIMATE) && pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE);
	if (bAnimateEnabled && Style.m_Animation.IsAnySet(FStyle::ANIMATION_WIDTH | FStyle::ANIMATION_HEIGHT))
	{
		const FDuration TimeSinceOpen = FPlatform::GetMonotonicTime() - m_AddedTime;
		AnimTime = FMath::SinStep(0.0f, float32(Style.m_AnimDuration.ToSecondsF64()), float32(TimeSinceOpen.ToSecondsF64()));

		if (Style.m_Animation.IsSet(FStyle::ANIMATION_WIDTH))
			LayerRect.SetWidth( FMath::RoundToInt32(LayerRect.GetWidth() * AnimTime) );
		if (Style.m_Animation.IsSet(FStyle::ANIMATION_HEIGHT))
			LayerRect.SetHeight( FMath::RoundToInt32(LayerRect.GetHeight() * AnimTime) );
	}

	// Align
	FSharedPtr<FWidget> AlignRelative = m_AlignRelative.Lock();
	if (AlignRelative)
	{
		const FArrangedWidget& AlignRelativeArranged = AlignRelative->GetArranged();
		LayerRect.Align(AlignRelativeArranged.GetRect(), Style.m_HorizontalAlignment, Style.m_VerticalAlignment);
	}

	return AnimTime < 1.0f;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Arrange
// Description:	N/A
// ----------------------------------------------------------------
void FLayerLayout::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	const FCanvasRect& LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);

	for (int i = 0; i < m_Layers.GetNum(); i++)
	{
		const FSharedPtr<FLayer>& Layer = m_Layers[i];

		FCanvasRect LayerRect = LayoutRect;

		if (Layer->m_LayerSizeRule == FLayer::LAYERSIZERULE_DESIRED && !Layer->m_LayerFlags.IsSet(FLayer::FLAG_MODAL))
		{
			// LAYERSIZERULE_DESIRED && !FLAG_MODAL
			const ivec2 DesiredSize = Layer->GetChild()->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions());
			LayerRect = FCanvasRect::SizeConstruct(DesiredSize);
			if (Layer->AnimateAndAlignRect(pStyleSheet, LayerRect))
				Rearrange();
		}

		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, Layer, LayerRect);
	}
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description:	N/A
// ----------------------------------------------------------------
void FLayerLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& /*Properties*/)
{
	AddLayer(Widget, nullptr, FLayer::LAYERSIZERULE_FILL, 0);
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description:	N/A
// ----------------------------------------------------------------
void FLayerLayout::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	for (int i = 0; i < m_Layers.GetNum(); i++)
		rArray.PushBack(m_Layers[i]);
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FLayerLayout::CalculateDesiredSize(const FStyleSheet*, FTextProcessor*, const ivec2& LayoutSize) const
{
	return LayoutSize;
}

// ----------------------------------------------------------------
// Function:	AddLayer
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FLayer> FLayerLayout::AddLayer(const FSharedPtr<FWidget>& Widget, const FSharedPtr<FWidget>& AlignRelative, FLayer::LLayerSizeRule SizeRule, int LayerFlags)
{
	F_ASSERT(Widget != nullptr);
	FUserInterface* pUI = GetUserInterface();
	pUI->LockMutex();

	FSharedPtr<FLayer> Layer = New<FLayer>();
	{
		F_CRITICAL_SECTION_SCOPE(m_Mutex);

		Layer->SetChild(Widget);
		Layer->m_LayerSizeRule = SizeRule;
		Layer->m_LayerFlags = FLayer::LLayerFlags(LayerFlags);
		Layer->m_AlignRelative = AlignRelative;
		Layer->m_AddedTime = FPlatform::GetMonotonicTime();
		Layer->m_FocusBeforeOpen = pUI->GetFocusedWidget();

		m_Layers.PushBack(Layer);

		// Move focus to the new layer
		pUI->SetFocusedWidget(Widget);

		Rearrange();
	}
	pUI->UnlockMutex();

	return Layer;
}

// ----------------------------------------------------------------
// Function:	RemoveLayer
// Description:	N/A
// ----------------------------------------------------------------
bool FLayerLayout::RemoveLayer(const FSharedPtr<FLayer>& Layer)
{
	FUserInterface* pUI = GetUserInterface();
	pUI->LockMutex();

	bool bRemoved;
	{
		F_CRITICAL_SECTION_SCOPE(m_Mutex);

		// Restore focus to what it was before this layer was opened
		const FSharedPtr<FWidget> FocusedWidget = pUI->GetFocusedWidget();
		const FSharedPtr<FWidget> FocusBeforeOpen = Layer->m_FocusBeforeOpen.Lock();
		if (FocusBeforeOpen && (FocusedWidget == nullptr || Layer->GetArranged().FindChild(FocusedWidget.GetPtr())))
			pUI->SetFocusedWidget(FocusBeforeOpen);

		Rearrange();
		bRemoved = m_Layers.Remove(Layer);
	}
	pUI->UnlockMutex();

	return bRemoved;
}

// ----------------------------------------------------------------
// Function:	IsLastLayer
// Description:	N/A
// ----------------------------------------------------------------
bool FLayerLayout::IsLastLayer(const FSharedPtr<FLayer>& Layer) const
{
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	if (m_Layers.IsNonEmpty())
		return m_Layers.GetLast() == Layer;
	else
		return false;
}

// ----------------------------------------------------------------
// Function:	FindParentLayerLayout
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FLayerLayout> FLayerLayout::FindParentLayerLayout(FUserInterface* pUI, const FSharedPtr<FWidget>& Widget)
{
	pUI->LockMutex();

	const auto Layer = Widget->FindParent<FLayerLayout>();

	pUI->UnlockMutex();

	return Layer;
}
