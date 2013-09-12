// ----------------------------------------------------------------
// File: ui_menu.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/ui_stylesheet.h>
#include "ui_menu.h"

F_CLASS_REGISTER(FMenuButton);

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FMenuButton::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	FString MenuFile;
	
	if (Properties.GetValue("MENUFILE", MenuFile))
	{
		//FPath MenuFileFull = FWidget::GetLastCreateFromFilePath() + FPath::FilenameConstruct(MenuFile);

		//m_Window = FClassFactory::Create<FPopupWindow>();
		//m_Window->SetChild( FWidget::CreateFromFile(MenuFileFull) );
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnPaint
// Description: N/A
// ----------------------------------------------------------------
void FMenuButton::OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	if (m_bClicked)
	{
		pStyleSheet->PaintBrush(pCanvas, "MENUBUTTON.CLICKED", Rect);
	}
	else if (PaintFlags & FWidget::PAINTFLAG_HOVERED)
	{
		pStyleSheet->PaintBrush(pCanvas, "MENUBUTTON.HOVERED", Rect);
	}

	LSuperClass::OnPaint(pStyleSheet, pCanvas, Rect, PaintFlags);
}

// ----------------------------------------------------------------
// Function:	OnMouseLeave
// Description: N/A
// ----------------------------------------------------------------
void FMenuButton::OnMouseLeave(const FArrangedWidget&, const FInputState&)
{
	m_bClicked = false;
}

// ----------------------------------------------------------------
// Function:	OnMouseClick
// Description: N/A
// ----------------------------------------------------------------
bool FMenuButton::OnMouseClick(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
{
	const FArrangedWidget* pLayerArranged = ArrangedWidget.FindParent<FLayerLayout>();
	if (pLayerArranged)
	{
		FSharedPtr<FLayerLayout> Layer = pLayerArranged->GetWidget();
		//Layer->PushLayer(m_Menu);
		m_Window->Open(Layer, GetThis(), false);
	}

	m_bClicked = true;
	return true;
}

// ----------------------------------------------------------------
// Function:	OnMouseRelease
// Description: N/A
// ----------------------------------------------------------------
bool FMenuButton::OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button)
{
	m_bClicked = false;
	return true;
}
