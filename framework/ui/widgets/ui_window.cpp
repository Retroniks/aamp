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

			FCanvasRect LayoutRect = FCanvasRect::SizeConstruct(400, 300);//rArrangedWidget.GetLayoutRect(pStyleSheet);
			LayoutRect.Align(pAlignRelative->GetRect(), Style.m_HorizontalAlignment, Style.m_VerticalAlignment);
			rArrangedWidget.ArrangeChild(pStyleSheet, pTextProcessor, m_Child, LayoutRect);
		}
	}
}

// ----------------------------------------------------------------
// Function:	Show
// Description: N/A
// ----------------------------------------------------------------
void FWindow::Show(const FSharedPtr<FLayerLayout>& Layer, const FSharedPtr<FWidget>& AlignRelative)
{
	F_ASSERT(m_Layer == nullptr);
	m_Layer = Layer;
	m_AlignRelative = AlignRelative;
	Layer->PushLayer(GetThis());
}

// ----------------------------------------------------------------
// Function:	Hide
// Description: N/A
// ----------------------------------------------------------------
void FWindow::Hide()
{
	F_ASSERT(m_Layer != nullptr);
	FSharedPtr<FLayerLayout> Layer = m_Layer;
	m_Layer.Reset();
	Layer->PopLayer();
}
