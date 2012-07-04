// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_display.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/input/inputdrv.h>
#include "ui_eventcontext.h"
#include "ui_display.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateAndPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::UpdateAndPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo)
{
	m_MousePosition = InputState.GetMousePosition();

	if (m_RootWidget)
	{
		// Arrange widgets recursively
		ArrangeRecursively(pStyle, Viewport);

		// Update the widget hovered by the mouse cursor
		FSharedPtr<FWidget> NewHoveredWidget = GetHoveredWidget();
		FSharedPtr<FWidget> PrevHoveredWidget = m_HoveredWidget.Lock();;

		m_pHoveredWidgetArranged = m_ArrangedWidgets.Find(NewHoveredWidget);
		m_pFocusedWidgetArranged = m_ArrangedWidgets.Find(m_FocusedWidget.Lock());

		if (NewHoveredWidget != PrevHoveredWidget)
		{
			m_HoveredWidget = NewHoveredWidget;

			if (PrevHoveredWidget)
			{
				// OnMouseLeave
				FEventContext EventContext(m_ArrangedWidgets.Find(PrevHoveredWidget));
				PrevHoveredWidget->OnMouseLeave(EventContext, InputState);
			}
			if (NewHoveredWidget)
			{
				// OnMouseEnter
				FEventContext EventContext(m_pHoveredWidgetArranged);
				NewHoveredWidget->OnMouseEnter(EventContext, InputState);
			}
		}

		// Paint arranged widgets
		pCanvas->PushViewport(Viewport);
		PaintRecursively(pStyle, pCanvas, m_ArrangedWidgets);
		pCanvas->PopViewport();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	FSharedPtr<FWidget> FocusedWidget = m_FocusedWidget.Lock();
	FEventContext FocusedEventContext(m_pFocusedWidgetArranged);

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
			FocusedWidget->OnKeyboardScanCode(FocusedEventContext, InputState, InputEvent, ScanCodeEvent);
	}
	else if (InputEvent.IsCharEvent() && FocusedWidget)
		FocusedWidget->OnKeyboardType(FocusedEventContext, InputState, InputEvent, InputEvent.GetCharEvent().GetCharAsString());
	else if (InputEvent.IsTextEvent() && FocusedWidget)
		FocusedWidget->OnKeyboardType(FocusedEventContext, InputState, InputEvent, InputEvent.GetTextEvent().GetText());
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
	m_ArrangedWidgets.m_Rect = Viewport;
	m_ArrangedWidgets.m_pWidget = m_RootWidget;
	m_ArrangedWidgets.m_Children.Clear();

	m_RootWidget->OnArrange(pStyle, m_ArrangedWidgets);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintRecursively
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::PaintRecursively(FUIStyle* pStyle, FCanvas* pCanvas, const FArrangedWidget& ArrangedWidget)
{
	int PaintFlags = 0;

	if (m_FocusedWidget.Lock() == ArrangedWidget.m_pWidget)
		PaintFlags |= FWidget::PAINTFLAG_FOCUSED;
	if (m_HoveredWidget.Lock() == ArrangedWidget.m_pWidget)
		PaintFlags |= FWidget::PAINTFLAG_HOVERED;

	pCanvas->PushViewport(ArrangedWidget.m_Rect);

	ArrangedWidget.m_pWidget->OnPaint(pStyle, pCanvas, ArrangedWidget.m_Rect, PaintFlags);

	int nChildren = ArrangedWidget.m_Children.GetLength();
	for (int i = 0; i < nChildren; i++)
		PaintRecursively(pStyle, pCanvas, ArrangedWidget.m_Children[i]);

	pCanvas->PopViewport();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetHoveredWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FWidget> FUIDisplay::GetHoveredWidget()
{
	if (m_ArrangedWidgets.m_pWidget)
		return GetHoveredWidgetHelper(m_ArrangedWidgets);

	return FSharedPtr<FWidget>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetHoveredWidgetHelper
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FWidget> FUIDisplay::GetHoveredWidgetHelper(const FArrangedWidget& ArrangedWidget)
{
	int nChildren = ArrangedWidget.m_Children.GetLength();
  	if (nChildren == 0)
	{
		if (ArrangedWidget.m_pWidget->OnHitTest(ArrangedWidget.m_Rect, m_MousePosition))
			return ArrangedWidget.m_pWidget->m_This.Lock();
	}

	FSharedPtr<FWidget> Widget;

	for (int i = 0; i < nChildren; i++)
	{
		Widget = GetHoveredWidgetHelper(ArrangedWidget.m_Children[i]);
		if (Widget)
			return Widget;
	}

	return Widget;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseMove(const FInputState& InputState)
{
	for (FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->m_pParent)
	{
		FEventContext EventContext(pW);
		if (pW->m_pWidget->OnMouseMove(EventContext, InputState))
			return;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseWheel(const FInputState& InputState, int Value)
{
	for (FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->m_pParent)
	{
		FEventContext EventContext(pW);
		if (pW->m_pWidget->OnMouseWheel(EventContext, InputState, Value))
			return;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseClick(const FInputState& InputState, int Button)
{
	FSharedPtr<FWidget> HoveredWidget = m_HoveredWidget.Lock();
	if (HoveredWidget)
	{
		SetFocusedWidget(HoveredWidget);

		for (FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->m_pParent)
		{
			FEventContext EventContext(pW);
			if (pW->m_pWidget->OnMouseClick(EventContext, InputState, Button))
				return;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseRelease(const FInputState& InputState, int Button)
{
	for (FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->m_pParent)
	{
		FEventContext EventContext(pW);
		if (pW->m_pWidget->OnMouseRelease(EventContext, InputState, Button))
			return;
	}
}
