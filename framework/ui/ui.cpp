// ----------------------------------------------------------------
// File: ui.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/debug/profile.h>
#include <framework/input/inputdrv.h>
#include "ui_compoundwidget.h"
#include "ui_stylesheet.h"
#include "ui.h"

const int UI_INVALIDATE_FRAMES	= 3;
const int UI_THREAD_POOL_SIZE	= 2;

// ----------------------------------------------------------------
// Function:	FUserInterface
// Description: N/A
// ----------------------------------------------------------------
FUserInterface::FUserInterface() : m_ThreadPool("UIEvent", UI_THREAD_POOL_SIZE)
{
	m_Allocator.Create(F_KIBIBYTES(16));

	m_hThreadHandle = FSystem::ThreadGetCallingHandle();
	m_pFocusedWidgetArranged = nullptr;
	m_pHoveredWidgetArranged = nullptr;

	InvalidateScreen();
}

// ----------------------------------------------------------------
// Function:	~FUserInterface
// Description: N/A
// ----------------------------------------------------------------
FUserInterface::~FUserInterface()
{
	Clear();
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::Clear()
{
	NotifyRemovedRecursively(m_RootWidget);

	m_RootWidget.Reset();
	m_LockedFocusWidget.Reset();
	m_ArrangedWidgetRoot.Clear();
	m_pFocusedWidgetArranged = nullptr;
	m_pHoveredWidgetArranged = nullptr;
}

// ----------------------------------------------------------------
// Function:	UpdateAndPaint
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::UpdateAndPaint(FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo)
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);

	Update(pStyleSheet, &pCanvas->GetTextProcessor(), Viewport, InputState, StepInfo);
	Paint(pStyleSheet, pCanvas, Viewport);
}

// ----------------------------------------------------------------
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::Update(FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo)
{
	F_PROFILER_SCOPE();

	if (m_RootWidget)
	{
		m_Allocator.Rewind();

		// Arrange widgets recursively
		ArrangeRecursively(pStyleSheet, pTextProcessor, Viewport);

		// Update arranged widgets
		UpdateRecursively(pStyleSheet, StepInfo, m_ArrangedWidgetRoot);

		// Find the widget hovered by the mouse cursor
		FSharedPtr<FWidget> NewHoveredWidget = FindHoveredWidget();
		FSharedPtr<FWidget> PrevHoveredWidget = m_HoveredWidget.Lock();
		FSharedPtr<FWidget> FocusedWidget = m_FocusedWidget.Lock();

		if (m_LockedFocusWidget)
		{
			FocusedWidget = m_LockedFocusWidget;
			NewHoveredWidget = m_LockedFocusWidget;
		}

		m_pHoveredWidgetArranged = m_ArrangedWidgetRoot.Find(NewHoveredWidget);
		m_pFocusedWidgetArranged = m_ArrangedWidgetRoot.Find(m_FocusedWidget.Lock());

		ivec2 MousePosition = InputState.GetMousePosition();
		if (MousePosition != m_MousePosition)
		{
			HandleMouseMove(InputState);
			m_MousePosition = MousePosition;
		}

		if (NewHoveredWidget != PrevHoveredWidget)
		{
			m_HoveredWidget = NewHoveredWidget;

			if (PrevHoveredWidget)
			{
				// OnMouseLeave
				FArrangedWidget* pWidget = m_ArrangedWidgetRoot.Find(PrevHoveredWidget);
				if (pWidget)
					PrevHoveredWidget->OnMouseLeave(*pWidget, InputState);
			}
			if (NewHoveredWidget)
			{
				// OnMouseEnter
				NewHoveredWidget->OnMouseEnter(*m_pHoveredWidgetArranged, InputState);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	Paint
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::Paint(FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Viewport)
{
	F_PROFILER_SCOPE();

	// Paint arranged widgets
	pCanvas->PushViewport(Viewport);
	PaintRecursively(pStyleSheet, pCanvas, m_ArrangedWidgetRoot);
	pCanvas->PopViewport();

	// Clear invalidated rects
	if (m_InvalidatedFrameCounter > 0)
	{
		if (--m_InvalidatedFrameCounter == 0)
			m_InvalidatedRects.Clear();
	}
}

// ----------------------------------------------------------------
// Function:	InvalidateRect
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::InvalidateRect(const FCanvasRect& Rect)
{
	m_InvalidatedRects.PushBack(Rect);
	m_InvalidatedFrameCounter = UI_INVALIDATE_FRAMES;
}

// ----------------------------------------------------------------
// Function:	InvalidateScreen
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::InvalidateScreen()
{
	InvalidateRect(FCanvasRect(F_INT32_MIN, F_INT32_MIN, F_INT32_MAX, F_INT32_MAX));
}

// ----------------------------------------------------------------
// Function:	InvokeEvent
// Description: N/A
// ----------------------------------------------------------------
bool FUserInterface::InvokeEvent(const FStringHash& NameHash, const FSharedPtr<FWidget>& Source, FWidgetEvent* pEvent)
{
	FSharedPtr<FWidgetEvent> Event;
	Event.Reset(pEvent ? pEvent : FNew FWidgetEvent);
	Event->SetSource(Source);

	// Acquire mutex
	F_SCOPE_LOCK_MUTEX(m_Mutex);

	// Find the first event handler by searching upwards
	const FArrangedWidget* pArrangedWidget = FindArrangedWidget(Source);
	while (pArrangedWidget)
	{
		FWidgetEventHandler* pEventHandler = pArrangedWidget->GetWidget()->GetEventHandler();

		if (pEventHandler && pEventHandler->Invoke(this, NameHash, Event))
			return true; // Successfully invoked the event

		pArrangedWidget = pArrangedWidget->GetParent();
	}

#ifdef F_CONFIG_DEBUG
	FTraceMessage("[UI] Unhandled event '%s'\n", NameHash.GetString().GetPtr());
#endif

	return false;
}

// ----------------------------------------------------------------
// Function:	HandleInputEvent
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);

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

// ----------------------------------------------------------------
// Function:	StartTextInput
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::StartTextInput()
{
}

// ----------------------------------------------------------------
// Function:	StopTextInput
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::StopTextInput()
{
}

// ----------------------------------------------------------------
// Function:	LockFocus
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::LockFocus(const FSharedPtr<FWidget>& Widget)
{
	if (!m_LockedFocusWidget)
		m_LockedFocusWidget = Widget;
}

// ----------------------------------------------------------------
// Function:	UnlockFocus
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::UnlockFocus(const FSharedPtr<FWidget>& Widget)
{
	if (Widget == m_LockedFocusWidget)
		m_LockedFocusWidget.Reset();
}

// ----------------------------------------------------------------
// Function:	UpdateRecursively
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::UpdateRecursively(FStyleSheet* pStyleSheet, const FStepInfo& StepInfo, const FArrangedWidget& ArrangedWidget)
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

// ----------------------------------------------------------------
// Function:	ArrangeRecursively
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::ArrangeRecursively(FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const FCanvasRect& Viewport)
{
	m_ArrangedWidgetRoot.ArrangeRoot(this, pStyleSheet, pTextProcessor, m_RootWidget, Viewport);
}

// ----------------------------------------------------------------
// Function:	PaintRecursively
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::PaintRecursively(FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FArrangedWidget& ArrangedWidget)
{
	const FWidget* pWidget = ArrangedWidget.GetWidget();
	const FCanvasRect& WidgetRect = ArrangedWidget.GetRect();
	const FStyle& WidgetStyle = pWidget->GetStyle(pStyleSheet);

	if (WidgetStyle.m_ShadowBrushName)
	{
		pStyleSheet->PaintBrush(pCanvas, WidgetStyle.m_ShadowBrushName, WidgetRect);
	}

	if (IsRectInvalidiated(ArrangedWidget.GetRect()))
	{
		int PaintFlags = 0;

		if (m_FocusedWidget.Lock() == pWidget)
			PaintFlags |= FWidget::PAINTFLAG_FOCUSED;
		if (m_HoveredWidget.Lock() == pWidget)
			PaintFlags |= FWidget::PAINTFLAG_HOVERED;

		pCanvas->PushViewport(WidgetRect);
		pWidget->OnPaint(pStyleSheet, pCanvas, WidgetRect, PaintFlags);

		// Paint children
		const int nChildren = ArrangedWidget.GetNumChildren();
		for (int i = 0; i < nChildren; i++)
			PaintRecursively(pStyleSheet, pCanvas, ArrangedWidget.GetChild(i));

		pCanvas->PopViewport();
	}
}

// ----------------------------------------------------------------
// Function:	NotifyRemovedRecursively
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::NotifyRemovedRecursively(const FSharedPtr<FWidget>& Widget)
{
	if (Widget)
	{
		if (Widget->IsClass<FCompoundWidget>())
		{
			FArrayInplace<FSharedPtr<FWidget>, 32> Children(true);
			Widget->SafeCast<FCompoundWidget>()->GetChildren(Children);

			for (int i = 0; i < Children.GetLength(); i++)
				NotifyRemovedRecursively(Children[i]);
		}

		Widget->OnRemoved(this);
	}
}

// ----------------------------------------------------------------
// Function:	FindHoveredWidget
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FUserInterface::FindHoveredWidget()
{
	if (m_ArrangedWidgetRoot.GetWidget())
		return GetHoveredWidgetHelper(m_ArrangedWidgetRoot);

	return FSharedPtr<FWidget>();
}

// ----------------------------------------------------------------
// Function:	GetHoveredWidgetHelper
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWidget> FUserInterface::GetHoveredWidgetHelper(const FArrangedWidget& ArrangedWidget)
{
	if (ArrangedWidget.GetWidget()->OnHitTest(ArrangedWidget.GetRect(), m_MousePosition))
	{
		int nChildren = ArrangedWidget.GetNumChildren();
		for (int i = nChildren; i--;)
		{
			FSharedPtr<FWidget> Widget = GetHoveredWidgetHelper(ArrangedWidget.GetChild(i));
			if (Widget)
				return Widget;
		}

		return ArrangedWidget.GetWidget()->GetThis();
	}

	return FSharedPtr<FWidget>();
}

// ----------------------------------------------------------------
// Function:	HandleMouseMove
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleMouseMove(const FInputState& InputState)
{
	for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
	{
		if (pW->GetWidget()->OnMouseMove(*pW, InputState))
			return;
	}
}

// ----------------------------------------------------------------
// Function:	HandleMouseWheel
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleMouseWheel(const FInputState& InputState, int Value)
{
	for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
	{
		if (pW->GetWidget()->OnMouseWheel(*pW, InputState, Value))
			return;
	}
}

// ----------------------------------------------------------------
// Function:	HandleMouseClick
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleMouseClick(const FInputState& InputState, int Button)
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

// ----------------------------------------------------------------
// Function:	HandleMouseRelease
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleMouseRelease(const FInputState& InputState, int Button)
{
	for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
	{
		if (pW->GetWidget()->OnMouseRelease(*pW, InputState, Button))
			return;
	}
}

// ----------------------------------------------------------------
// Function:	IsRectInvalidiated
// Description: N/A
// ----------------------------------------------------------------
bool FUserInterface::IsRectInvalidiated(const FCanvasRect& Rect)
{
	return true; // Until fixed
	for (int i = m_InvalidatedRects.GetLength(); i--;)
	{
		if (m_InvalidatedRects[i].Overlaps(Rect))
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetRootWidget
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::SetRootWidget(const FSharedPtr<FWidget>& Widget)
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);

	m_RootWidget = Widget;
}

// ----------------------------------------------------------------
// Function:	SetFocusedWidget
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::SetFocusedWidget(const FSharedPtr<FWidget>& Widget)
{
	F_SCOPE_LOCK_MUTEX(m_Mutex);

	FSharedPtr<FWidget> FocusedWidget = m_FocusedWidget.Lock();
	if (FocusedWidget != Widget)
	{
		// Call OnFocusLost
		if (FocusedWidget)
			FocusedWidget->OnFocusLost();

		m_FocusedWidget = Widget;

		// Call OnFocus
		if (Widget)
			Widget->OnFocus();
	}
}
