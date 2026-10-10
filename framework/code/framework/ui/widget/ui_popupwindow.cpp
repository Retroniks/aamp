// ----------------------------------------------------------------
// File: ui_popupwindow.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/input/inputdrv.h>
#include "ui_popupwindow.h"

F_CLASS_REGISTER(FPopupWindow);

// ----------------------------------------------------------------
// Function:	FPopupWindow
// Description:	N/A
// ----------------------------------------------------------------
FPopupWindow::FPopupWindow()
{
	m_ReturnCode = RETURNCODE_DISMISS;
}

// ----------------------------------------------------------------
// Function:	~FPopupWindow
// Description:	N/A
// ----------------------------------------------------------------
FPopupWindow::~FPopupWindow()
{
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FPopupWindow::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	//m_Caption = Properties.GetValue<FString>("CAPTION", "<Window>");

	return true;
}

// ----------------------------------------------------------------
// Function:	OpenWindow
// Description:	N/A
// ----------------------------------------------------------------
void FPopupWindow::OpenWindow(const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative, FLayer::LLayerSizeRule SizeRule, int LayerFlags, bool bBlocking)
{
	m_LayerLayout = LayerLayout;
	m_Layer = LayerLayout->AddLayer(GetThis(), AlignRelative, SizeRule, LayerFlags);

	if (bBlocking)
		m_CloseEvent.Wait();
}

// ----------------------------------------------------------------
// Function:	CloseWindow
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FPopupWindow::OnRemoved()
{
	LSuperClass::OnRemoved();

	CloseWindow(RETURNCODE_REMOVED);
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool FPopupWindow::OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode& ScanCodeEvent)
{
	if (ScanCodeEvent.IsPress() && ScanCodeEvent.GetScanCode() == F_INPUT_KEY_ESC)
		CloseWindow(RETURNCODE_DISMISS);

	return true;
}
