// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_display.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/input/inputdrv.h>
#include "ui_display.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Paint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::Paint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Viewport)
{
	pCanvas->PushViewport(Viewport);

	if (m_RootWidget)
	{
		ArrangeRecursively(pStyle, Viewport);
		PaintRecursively(pStyle, pCanvas, m_ArrangedWidget);
	}

	pCanvas->PopViewport();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::Update(const FStepInfo& StepInfo, const FInputState& InputState)
{
	m_MousePosition = InputState.GetMousePosition();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleInputEvent(const FInputState&, const FInputEvent&)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StartTextInput
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::StartTextInput()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	StopTextInput
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::StopTextInput()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeRecursively
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::ArrangeRecursively(FUIStyle* pStyle, const FCanvasRect& Viewport)
{
	m_ArrangedWidget.m_Rect = Viewport;
	m_ArrangedWidget.m_pWidget = m_RootWidget;
	m_ArrangedWidget.m_Children.Clear();

	m_RootWidget->OnArrange(pStyle, m_ArrangedWidget);

	UpdateHoveredPath();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintRecursively
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::PaintRecursively(FUIStyle* pStyle, FCanvas* pCanvas, const FArrangedWidget& ArrangedWidget)
{
	int PaintFlags = 0;

	if (m_HoveredPath.GetLength() > 0 && m_HoveredPath.GetFirst() == &ArrangedWidget)
		PaintFlags |= FWidget::PAINTFLAG_HOVERED;

	pCanvas->PushViewport(ArrangedWidget.m_Rect);

	ArrangedWidget.m_pWidget->OnPaint(pStyle, pCanvas, ArrangedWidget.m_Rect, PaintFlags);

	int nChildren = ArrangedWidget.m_Children.GetLength();
	for (int i = 0; i < nChildren; i++)
		PaintRecursively(pStyle, pCanvas, ArrangedWidget.m_Children[i]);

	pCanvas->PopViewport();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateHovered
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FUIDisplay::UpdateHovered(const FArrangedWidget& ArrangedWidget)
{
	int nChildren = ArrangedWidget.m_Children.GetLength();
  	if (nChildren == 0)
		return ArrangedWidget.m_pWidget->OnHitTest(ArrangedWidget.m_Rect, m_MousePosition);

	for (int i = 0; i < nChildren; i++)
	{
		if (UpdateHovered(ArrangedWidget.m_Children[i]))
		{
			m_HoveredPath.PushBack(&ArrangedWidget.m_Children[i]);
			return true;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateHoveredPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::UpdateHoveredPath()
{
	m_HoveredPath.Clear();

	if (m_ArrangedWidget.m_pWidget && UpdateHovered(m_ArrangedWidget))
		m_HoveredPath.PushBack(&m_ArrangedWidget);
}
