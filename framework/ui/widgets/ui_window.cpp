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
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
void FPopupWindow::Open(const FSharedPtr<FLayerLayout>& LayerLayout, const FSharedPtr<FWidget>& AlignRelative, FLayer::LLayerSizeRule SizeRule, int LayerFlags, bool bBlockUntilClose)
{
	m_LayerLayout = LayerLayout;
	m_AlignRelative = AlignRelative;

	m_Layer = LayerLayout->AddLayer(GetThis(), AlignRelative, SizeRule, LayerFlags);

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
		m_Layer.Reset();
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
