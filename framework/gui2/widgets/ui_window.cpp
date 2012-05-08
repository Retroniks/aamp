// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_window.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/gui2/ui_compoundwidget.h>
#include <framework/gui2/ui_style.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWindow
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWindow : public FCompoundWidget
{
	F_CLASS_DECLARE(FWindow, FCompoundWidget);

public:
	// Construct button
	bool Construct(const FPropertyTreeHashKey&);
	// Paint button
	void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect);

private:
	// Set the child
	void AddChild(const FSharedPtr<FWidget>& Child, const FPropertyTreeHashKey&);

	// Child widget is usually a panel organizing the content inside the window
	FSharedPtr<FWidget> m_Child;
	// Caption text
	FString m_Caption;
};

F_CLASS_REGISTER(FWindow);

const uint32 ImageHashWindowForm = FHash32("WINDOW.FORM");

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FWindow::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Caption = Properties.GetValue<FString>("CAPTION", "<Window>");

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FWindow::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect)
{
	pStyle->PaintImage(pCanvas, ImageHashWindowForm, Rect);

	FCanvasRect ChildRect = Rect - GetPadding();
	m_Child->OnPaint(pStyle, pCanvas, ChildRect);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FWindow::AddChild(const FSharedPtr<FWidget>& Child, const FPropertyTreeHashKey&)
{
	F_ASSERT2(!m_Child, "Windows can only have one child")
	m_Child = Child;
}
