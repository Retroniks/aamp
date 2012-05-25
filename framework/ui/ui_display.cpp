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
void FUIDisplay::HandleInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	FSharedPtr<FWidget> FocusedWidget = m_FocusedWidget.Lock();

	if (InputEvent.IsScanCodeEvent())
	{
		const FInputEventScanCode& ScanCodeEvent = InputEvent.GetScanCodeEvent();

		// Mouse event
		if (ScanCodeEvent.IsMouseScanCode())
		{
			FInputScanCode ScanCode = ScanCodeEvent.GetScanCode();

			// Mouse wheel
			if (ScanCode == F_INPUT_MOUSE_WHEEL_POS)
				HandleMouseWheel(InputState, (int)ScanCodeEvent.GetValue());
			else if (ScanCode == F_INPUT_MOUSE_WHEEL_NEG)
				HandleMouseWheel(InputState, -(int)ScanCodeEvent.GetValue());

			// Mouse button
			else if (ScanCode >= F_INPUT_MOUSE_0 && ScanCode <= F_INPUT_MOUSE_7)
			{
				//BringOnTop(HotElement);

				if (ScanCodeEvent.IsPress())
					HandleMouseClick(InputState, ScanCode);
				else if (ScanCodeEvent.IsRelease())
					HandleMouseRelease(InputState, ScanCode);
			}
		}

		// Keyboard event
		if (ScanCodeEvent.IsKeyboardScanCode() && FocusedWidget)
			FocusedWidget->OnKeyboardScanCode(this, InputState, InputEvent, ScanCodeEvent);
	}
	else if (InputEvent.IsCharEvent() && FocusedWidget)
		FocusedWidget->OnKeyboardType(this, InputState, InputEvent, InputEvent.GetCharEvent().GetCharAsString());
	else if (InputEvent.IsTextEvent() && FocusedWidget)
		FocusedWidget->OnKeyboardType(this, InputState, InputEvent, InputEvent.GetTextEvent().GetText());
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
// Function:	UpdateHoveredPath
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::UpdateHoveredPath()
{
	m_HoveredPath.Clear();

	if (m_ArrangedWidget.m_pWidget && UpdateHoveredPathHelper(m_ArrangedWidget))
		m_HoveredPath.PushBack(&m_ArrangedWidget);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateHoveredPathHelper
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FUIDisplay::UpdateHoveredPathHelper(const FArrangedWidget& ArrangedWidget)
{
	int nChildren = ArrangedWidget.m_Children.GetLength();
  	if (nChildren == 0)
		return ArrangedWidget.m_pWidget->OnHitTest(ArrangedWidget.m_Rect, m_MousePosition);

	for (int i = 0; i < nChildren; i++)
	{
		if (UpdateHoveredPathHelper(ArrangedWidget.m_Children[i]))
		{
			m_HoveredPath.PushBack(&ArrangedWidget.m_Children[i]);
			return true;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseMove(const FInputState& InputState)
{
	for (int i = 0; i < m_HoveredPath.GetLength(); i++)
		if (m_HoveredPath[i]->m_pWidget->OnMouseMove(this, InputState))
			return;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseWheel(const FInputState& InputState, int Value)
{
	for (int i = 0; i < m_HoveredPath.GetLength(); i++)
		if (m_HoveredPath[i]->m_pWidget->OnMouseWheel(this, InputState, Value))
			return;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseClick(const FInputState& InputState, int Button)
{
	if (m_HoveredPath.GetLength() > 0)
	{
		SetFocusedWidget(m_HoveredPath.GetFirst()->m_pWidget->m_This.Lock());

		for (int i = 0; i < m_HoveredPath.GetLength(); i++)
			if (m_HoveredPath[i]->m_pWidget->OnMouseClick(this, InputState, Button))
				return;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseRelease(const FInputState& InputState, int Button)
{
	for (int i = 0; i < m_HoveredPath.GetLength(); i++)
		if (m_HoveredPath[i]->m_pWidget->OnMouseRelease(this, InputState, Button))
			return;
}
