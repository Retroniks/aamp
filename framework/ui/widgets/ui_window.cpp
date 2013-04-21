// ----------------------------------------------------------------
// File: ui_window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_window.h"

F_CLASS_REGISTER(FWindow);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FWindow::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	//m_Caption = Properties.GetValue<FString>("CAPTION", "<Window>");

	return true;
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FWindow::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	if (m_Child)
	{
		const FUserInterface* pUI = rArrangedWidget.GetUserInterface();
		const FArrangedWidget* pAlignRelative = pUI->FindArrangedWidget(m_AlignRelative);

		if (pAlignRelative)
		{
			const FStyle& Style = GetStyle(pStyleSheet);
			const FCanvasRect& LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

			ivec2 DesiredSize = m_Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions());
			FCanvasRect ContentRect = FCanvasRect::SizeConstruct(DesiredSize);
			FTime TimeSinceOpen = m_OpenTime;

			// Animate
			if (TimeSinceOpen < 0.25 && pStyleSheet->GetFlags().IsSet(F_UI_STYLEFLAG_ANIMATE))
			{
				fp32 AnimTime = FMath::SinStep(0.0f, 0.25f, (fp32)TimeSinceOpen);
				//ContentRect.SetWidth( FMath::RoundInt(ContentRect.GetWidth() * AnimTime) );
				ContentRect.SetHeight( FMath::RoundInt(ContentRect.GetHeight() * AnimTime) );
			}

			ContentRect.Align(pAlignRelative->GetRect(), Style.m_HorizontalAlignment, Style.m_VerticalAlignment);
			rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Child, ContentRect);
		}
	}
}

// ----------------------------------------------------------------
// Function:	OpenWindow
// Description: N/A
// ----------------------------------------------------------------
void FWindow::OpenWindow(const FSharedPtr<FLayerLayout>& Layer, const FSharedPtr<FWidget>& AlignRelative)
{
	m_Layer = Layer;
	m_AlignRelative = AlignRelative;
	m_OpenTime.Snapshot();
	Layer->PushLayer(GetThis());
}

// ----------------------------------------------------------------
// Function:	CloseWindow
// Description: N/A
// ----------------------------------------------------------------
void FWindow::CloseWindow()
{
	FSharedPtr<FLayerLayout> Layer = m_Layer.Lock();
	if (Layer)
		Layer->PopLayer();

	OnCloseWindow();
}

// ----------------------------------------------------------------
// Function:	OnFocus
// Description: N/A
// ----------------------------------------------------------------
void FWindow::OnFocus()
{
	// This might look odd but when we get here it means that the window content no longer have focus
	CloseWindow();
}
