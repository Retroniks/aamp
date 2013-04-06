// ----------------------------------------------------------------
// File: ui_window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/layouts/ui_layout.h>
#include <framework/ui/ui_stylesheet.h>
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
// Function:	Show
// Description: N/A
// ----------------------------------------------------------------
void FWindow::Show(const FSharedPtr<FLayerLayout>& Layer)
{
	F_ASSERT(m_Layer == nullptr);
	m_Layer = Layer;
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
