// ----------------------------------------------------------------
// File: ui_window.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_window.h"

// ----------------------------------------------------------------
// Function:	FPopupWindow
// Description: N/A
// ----------------------------------------------------------------
FPopupWindow::FPopupWindow()
{
	m_ReturnCode = RETURNCODE_DISMISS;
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
bool FPopupWindow::Construct(const FPropertyTreeStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	//m_Caption = Properties.GetValue<FString>("CAPTION", "<Window>");

	return true;
}

// ----------------------------------------------------------------
// Function:	OpenWindow
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::OpenWindow(FUserInterface* pUI, const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative, FLayer::LLayerSizeRule SizeRule, int LayerFlags, bool bBlocking)
{
	CreateContent(pUI);

	m_LayerLayout = LayerLayout;
	m_Layer = LayerLayout->AddLayer(GetThis(), AlignRelative, SizeRule, LayerFlags);

	if (bBlocking)
		m_CloseEvent.Wait();
}

// ----------------------------------------------------------------
// Function:	CloseWindow
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::CloseWindow(LReturnCode ReturnCode)
{
	FSharedPtr<FLayerLayout> LayerLayout = m_LayerLayout.Lock();
	if (LayerLayout)
	{
		LayerLayout->RemoveLayer(m_Layer);
		m_LayerLayout.Reset();
		m_Layer.Reset();
	}

	m_ReturnCode = ReturnCode;
	m_CloseEvent.Signal();
}

// ----------------------------------------------------------------
// Function:	OnRemoved
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::OnRemoved(FUserInterface*)
{
	CloseWindow(RETURNCODE_REMOVED);
}
