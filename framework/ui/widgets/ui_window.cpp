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
// Function:	FPopupWindow
// Description: N/A
// ----------------------------------------------------------------
FPopupWindow::FPopupWindow()
{
	m_ReturnCode = RETURNCODE_CANCEL;
}

// ----------------------------------------------------------------
// Function:	~FPopupWindow
// Description: N/A
// ----------------------------------------------------------------
FPopupWindow::~FPopupWindow()
{
}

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
			const FStyle& Style = m_Child->GetStyle(pStyleSheet);
			const FCanvasRect& LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);

			ivec2 DesiredSize = m_Child->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions());
			FCanvasRect ContentRect = FCanvasRect::SizeConstruct(DesiredSize);
			FTime TimeSinceOpen = m_OpenTime;

			// Animate
			if (TimeSinceOpen < 0.2 && pStyleSheet->GetFlagField().IsSet(F_UI_STYLEFLAG_ANIMATE))
			{
				fp32 AnimTime = FMath::SinStep(0.0f, 0.2f, (fp32)TimeSinceOpen);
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
void FPopupWindow::Open(const FSharedPtr<FLayerLayout>& Layer, const FSharedPtr<FWidget>& AlignRelative, bool bBlockUntilClose, bool bAnimate)
{
	m_LayerLayout = Layer;
	m_AlignRelative = AlignRelative;

	if (bAnimate)
		m_OpenTime.Snapshot();

	m_Layer = Layer->AddLayer(GetThis(), FSharedPtr<FWidget>(), FLayer::SIZERULE_FULLSCREEN, false);

	if (bBlockUntilClose)
		m_CloseEvent.Wait();
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::Close(LReturnCode ReturnCode)
{
	FSharedPtr<FLayerLayout> Layer = m_LayerLayout.Lock();
	if (Layer)
	{
		Layer->RemoveLayer(m_Layer);
		m_Layer.Reset();;
	}

	m_ReturnCode = ReturnCode;
	m_CloseEvent.Signal();
}

// ----------------------------------------------------------------
// Function:	OnFocusChanged
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::OnFocusChanged(const FArrangedWidget& ArrangedWidget, bool bHaveFocus)
{
	LSuperClass::OnFocusChanged(ArrangedWidget, bHaveFocus);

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
