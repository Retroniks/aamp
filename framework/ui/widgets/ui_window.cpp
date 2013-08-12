// ----------------------------------------------------------------
// File: ui_window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui.h>
#include "ui_window.h"

F_CLASS_REGISTER(FPopupWindow);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FPopupWindow::Construct(const FPropertyTreeHashKey& Properties)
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
void FPopupWindow::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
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
			if (TimeSinceOpen < 0.25 && pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE))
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
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::Open(const FSharedPtr<FLayerLayout>& Layer, const FSharedPtr<FWidget>& AlignRelative, bool bBlockUntilClose)
{
	m_Layer = Layer;
	m_AlignRelative = AlignRelative;
	m_OpenTime.Snapshot();
	Layer->PushLayer(GetThis());

	if (bBlockUntilClose)
		m_CloseEvent.Wait();
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::Close(LReturnCode ReturnCode)
{
	FSharedPtr<FLayerLayout> Layer = m_Layer.Lock();
	if (Layer)
		Layer->PopLayer();

	m_ReturnCode = ReturnCode;
	m_CloseEvent.Signal();
}

// ----------------------------------------------------------------
// Function:	OnFocus
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::OnFocus(const FArrangedWidget& ArrangedWidget)
{
	LSuperClass::OnFocus(ArrangedWidget);

	// This might look odd but when we get here it means that the window content no longer have focus
	Close(RETURNCODE_CANCEL);
}

// ----------------------------------------------------------------
// Function:	OnRemoved
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::OnRemoved(FUserInterface*)
{
	Close(RETURNCODE_REMOVED);
}
