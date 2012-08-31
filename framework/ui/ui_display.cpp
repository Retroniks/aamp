// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_display.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/input/inputdrv.h>
#include "ui_display.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FUIDisplay
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FUIDisplay::FUIDisplay()
{
	m_Allocator.Create(F_KILOBYTES(16));

	m_pFocusedWidgetArranged = 0x0;
	m_pHoveredWidgetArranged = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FUIDisplay
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FUIDisplay::~FUIDisplay()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateAndPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::UpdateAndPaint(FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo)
{
	F_SCOPE(FUIDisplay::UpdateAndPaint);

	ivec2 MousePosition = InputState.GetMousePosition();
	if (MousePosition != m_MousePosition)
	{
		HandleMouseMove(InputState);
		m_MousePosition = MousePosition;
	}

	if (m_RootWidget)
	{
		m_Allocator.Rewind();

		// Arrange widgets recursively
		{
			F_SCOPE(FUIDisplay::ArrangeRecursively);
			ArrangeRecursively(pStyleSheet, Viewport);
		}

		// Update arranged widgets
		{
			F_SCOPE(FUIDisplay::UpdateRecursively);
			UpdateRecursively(pStyleSheet, StepInfo, m_ArrangedWidgets);
		}

		// Find the widget hovered by the mouse cursor
		FSharedPtr<FWidget> NewHoveredWidget = FindHoveredWidget();
		FSharedPtr<FWidget> PrevHoveredWidget = m_HoveredWidget.Lock();

		m_pHoveredWidgetArranged = m_ArrangedWidgets.Find(NewHoveredWidget);
		m_pFocusedWidgetArranged = m_ArrangedWidgets.Find(m_FocusedWidget.Lock());

		if (NewHoveredWidget != PrevHoveredWidget)
		{
			m_HoveredWidget = NewHoveredWidget;

			if (PrevHoveredWidget)
			{
				// OnMouseLeave
				FArrangedWidget* pW = m_ArrangedWidgets.Find(PrevHoveredWidget);
				PrevHoveredWidget->OnMouseLeave(*pW, InputState);
			}
			if (NewHoveredWidget)
			{
				// OnMouseEnter
				NewHoveredWidget->OnMouseEnter(*m_pHoveredWidgetArranged, InputState);
			}
		}

		// Paint arranged widgets
		pCanvas->PushViewport(Viewport);
		PaintRecursively(pStyleSheet, pCanvas, m_ArrangedWidgets);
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

	if (InputEvent.IsScanCodeEvent())
	{
		const FInputEventScanCode& ScanCodeEvent = InputEvent.GetScanCodeEvent();

		// Mouse event
		if (ScanCodeEvent.IsMouseScanCode())
		{
			FInputScanCode ScanCode = ScanCodeEvent.GetScanCode();

			// Mouse wheel
			if (ScanCodeEvent.IsPress())
			{
				if (ScanCode == F_INPUT_MOUSE_WHEEL_POS)
					HandleMouseWheel(InputState, (int)ScanCodeEvent.GetValue());
				else if (ScanCode == F_INPUT_MOUSE_WHEEL_NEG)
					HandleMouseWheel(InputState, -(int)ScanCodeEvent.GetValue());
			}

			// Mouse button
			if (ScanCode >= F_INPUT_MOUSE_0 && ScanCode <= F_INPUT_MOUSE_7)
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
			FocusedWidget->OnKeyboardScanCode(*m_pFocusedWidgetArranged, InputState, InputEvent, ScanCodeEvent);
	}
	else if (InputEvent.IsCharEvent() && FocusedWidget)
		FocusedWidget->OnKeyboardType(*m_pFocusedWidgetArranged, InputState, InputEvent, InputEvent.GetCharEvent().GetCharAsString());
	else if (InputEvent.IsTextEvent() && FocusedWidget)
		FocusedWidget->OnKeyboardType(*m_pFocusedWidgetArranged, InputState, InputEvent, InputEvent.GetTextEvent().GetText());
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
// Function:	UpdateRecursively
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::UpdateRecursively(FStyleSheet* pStyleSheet, const FStepInfo& StepInfo, const FArrangedWidget& ArrangedWidget)
{
	FWidget* pWidget = ArrangedWidget.GetWidget();

	if (pWidget->GetFlags().IsSet(FWidget::FLAG_UPDATE_IN_FOCUS))
	{
		if (pWidget == m_FocusedWidget.Lock())
			pWidget->OnUpdate(ArrangedWidget, StepInfo);
	}
	else if (pWidget->GetFlags().IsSet(FWidget::FLAG_UPDATE))
		pWidget->OnUpdate(ArrangedWidget, StepInfo);

	int nChildren = ArrangedWidget.GetNumChildren();
	for (int i = 0; i < nChildren; i++)
		UpdateRecursively(pStyleSheet, StepInfo, ArrangedWidget.GetChild(i));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ArrangeRecursively
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::ArrangeRecursively(FStyleSheet* pStyleSheet, const FCanvasRect& Viewport)
{
	m_ArrangedWidgets.ArrangeRoot(pStyleSheet, m_Allocator, m_RootWidget, Viewport);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PaintRecursively
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::PaintRecursively(FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FArrangedWidget& ArrangedWidget)
{
	FWidget* pWidget = ArrangedWidget.GetWidget();
	int PaintFlags = 0;

	if (m_FocusedWidget.Lock() == pWidget)
		PaintFlags |= FWidget::PAINTFLAG_FOCUSED;
	if (m_HoveredWidget.Lock() == pWidget)
		PaintFlags |= FWidget::PAINTFLAG_HOVERED;

	pCanvas->PushViewport(ArrangedWidget.GetRect());

	pWidget->OnPaint(pStyleSheet, pCanvas, ArrangedWidget.GetRect(), PaintFlags);

	int nChildren = ArrangedWidget.GetNumChildren();
	for (int i = 0; i < nChildren; i++)
		PaintRecursively(pStyleSheet, pCanvas, ArrangedWidget.GetChild(i));

	pCanvas->PopViewport();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FindHoveredWidget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FWidget> FUIDisplay::FindHoveredWidget()
{
	if (m_ArrangedWidgets.GetWidget())
		return GetHoveredWidgetHelper(m_ArrangedWidgets);

	return FSharedPtr<FWidget>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetHoveredWidgetHelper
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FWidget> FUIDisplay::GetHoveredWidgetHelper(const FArrangedWidget& ArrangedWidget)
{
	if (ArrangedWidget.GetWidget()->OnHitTest(ArrangedWidget.GetRect(), m_MousePosition))
	{
		int nChildren = ArrangedWidget.GetNumChildren();
		for (int i = 0; i < nChildren; i++)
		{
			FSharedPtr<FWidget> Widget = GetHoveredWidgetHelper(ArrangedWidget.GetChild(i));
			if (Widget)
				return Widget;
		}

		return ArrangedWidget.GetWidget()->GetThis();
	}

	return FSharedPtr<FWidget>();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseMove(const FInputState& InputState)
{
	for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
	{
		if (pW->GetWidget()->OnMouseMove(*pW, InputState))
			return;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FUIDisplay::HandleMouseWheel(const FInputState& InputState, int Value)
{
	for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
	{
		if (pW->GetWidget()->OnMouseWheel(*pW, InputState, Value))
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

		for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
		{
			if (pW->GetWidget()->OnMouseClick(*pW, InputState, Button))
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
	for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
	{
		if (pW->GetWidget()->OnMouseRelease(*pW, InputState, Button))
			return;
	}
}
