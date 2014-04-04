// ----------------------------------------------------------------
// File: ui.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/time/timer.h>
#include <framework/base/debug/profile.h>
#include <framework/base/adt/propertyutil.h>
#include <framework/input/inputdrv.h>
#include "widgets/ui_selectablewidget.h" // TODO: Promote FSelectableWidget to outside widgets/?
#include "ui_compoundwidget.h"
#include "ui_stylesheet.h"
#include "ui.h"

const int UI_INVALIDATE_FRAMES	= 3;
const int UI_THREAD_POOL_SIZE	= 2;

// ----------------------------------------------------------------
// Class:		FFireAsyncEventJob
// Description: N/A
// ----------------------------------------------------------------
class FFireAsyncEventJob : public FThreadPoolJob
{
public:
	// Construct job
	FFireAsyncEventJob(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event, FWidgetEvent::LDelegate Delegate) : m_pUI(pUI), m_Event(Event), m_Delegate(Delegate) { }
	// Run job
	virtual void operator () ()	{ m_Delegate(m_pUI, m_Event); }

	FUserInterface* m_pUI;
	FSharedPtr<FWidgetEvent> m_Event;
	FWidgetEvent::LDelegate m_Delegate;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FUserInterface
// Description: N/A
// ----------------------------------------------------------------
FUserInterface::FUserInterface() : m_ThreadPool("UIEvent", UI_THREAD_POOL_SIZE)
{
	m_hThreadHandle = FSystem::ThreadGetCallingHandle();
	m_pFocusedWidgetArranged = nullptr;
	m_pHoveredWidgetArranged = nullptr;
	m_InvalidatedFrameCounter = 0;
	m_bCanBeginDrag = false;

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
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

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

	// Fire queued events
	m_QueuedWidgetEventsMutex.Lock();
	if (m_QueuedWidgetEvents.GetLength() > 0)
	{
		for (int i = 0; i < m_QueuedWidgetEvents.GetLength(); i++)
			FireWidgetEvent(m_QueuedWidgetEvents[i].m_Name, m_QueuedWidgetEvents[i].m_Delegate, m_QueuedWidgetEvents[i].m_Event);

		m_QueuedWidgetEvents.Clear();
	}
	m_QueuedWidgetEventsMutex.Unlock();

	if (m_RootWidget)
	{
		// Arrange widgets recursively
		ArrangeRecursively(pStyleSheet, pTextProcessor, Viewport);

		// Update arranged widgets
		UpdateRecursively(pStyleSheet, StepInfo, m_ArrangedWidgetRoot);

		// FindArrangedForm the widget hovered by the mouse cursor
		FSharedPtr<FWidget> NewHoveredWidget = FindHoveredWidget();
		FSharedPtr<FWidget> PrevHoveredWidget = m_HoveredWidget.Lock();
		FSharedPtr<FWidget> FocusedWidget = m_FocusedWidget.Lock();

		if (m_LockedFocusWidget)
		{
			FocusedWidget = m_LockedFocusWidget;
			NewHoveredWidget = m_LockedFocusWidget;
		}

		m_pHoveredWidgetArranged = m_ArrangedWidgetRoot.FindArrangedForm(NewHoveredWidget);
		m_pFocusedWidgetArranged = m_ArrangedWidgetRoot.FindArrangedForm(FocusedWidget);

		if (NewHoveredWidget != PrevHoveredWidget)
		{
			m_HoveredWidget = NewHoveredWidget;

			if (PrevHoveredWidget)
			{
				// OnMouseLeave
				FArrangedWidget* pWidget = m_ArrangedWidgetRoot.FindArrangedForm(PrevHoveredWidget);
				if (pWidget)
					PrevHoveredWidget->OnMouseLeave(*pWidget, InputState);
			}
			if (NewHoveredWidget)
			{
				// OnMouseEnter
				NewHoveredWidget->OnMouseEnter(*m_pHoveredWidgetArranged, InputState);
			}
		}

		const ivec2 MousePosition = InputState.GetMousePosition();
		if (MousePosition != m_MousePosition)
		{
			m_MousePosition = MousePosition;

			// OnDrag and OnDrop
			HandleDrag(InputState, pStyleSheet);
			// OnMouseMove
			HandleMouseMove(InputState);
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

	pCanvas->PushViewport(Viewport);
	
	// Paint arranged widgets
	PaintRecursively(pStyleSheet, pCanvas, m_ArrangedWidgetRoot);

	// Paint drop highlights
	if (m_DragWidgets.IsNonEmpty() && m_pHoveredWidgetArranged)
	{
		FSharedPtr<FWidget> HoveredWidget = m_HoveredWidget.Lock();
		const ivec2 DropPosition = m_pHoveredWidgetArranged->GetLocalPosition(m_MousePosition);
		bool bCanDrop = true;

		for (int i = 0; i < m_DragWidgets.GetLength(); i++)
			bCanDrop &= HoveredWidget->OnDrop(*m_pHoveredWidgetArranged, m_DragWidgets[i], DropPosition, true);

		const FColor32& Color = pStyleSheet->GetColor(bCanDrop ? F_UI_COLOR_DROPTARGET_VALID : F_UI_COLOR_DROPTARGET_INVALID);
		pCanvas->PaintRect(m_pHoveredWidgetArranged->GetRect(), Color);
	}

	//// Debug
	//if (m_pHoveredWidgetArranged)
	//{
	//	pCanvas->PaintInnerMargin(m_pHoveredWidgetArranged->GetRect(), FCanvasMargin(1), FColor32(255, 0, 255, 255));
	//}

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
bool FUserInterface::InvokeEvent(const FStringHash& EventName, const FSharedPtr<FWidget>& Source, FWidgetEvent* pEvent)
{
	FSharedPtr<FWidgetEvent> Event;
	Event.Reset(pEvent ? pEvent : new FWidgetEvent);
	Event->SetSource(Source);

	// Acquire mutex
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	// Find the first event handler by searching upwards
	const FArrangedWidget* pArrangedWidget = FindArrangedWidget(Source);
	while (pArrangedWidget)
	{
		FWidgetEventHandler* pEventHandler = pArrangedWidget->GetWidget()->GetEventHandler();
		if (pEventHandler && HandleWidgetEvent(EventName, pEventHandler->FindDelegate(EventName), Event))
			return true;

		pArrangedWidget = pArrangedWidget->GetParent();
	}

#ifdef F_CONFIG_DEBUG
	FLog::Print("[UI] Unhandled event '%s'\n", EventName.GetString().GetPtr());
#endif

	return false;
}

// ----------------------------------------------------------------
// Function:	HandleWidgetEvent
// Description: N/A
// ----------------------------------------------------------------
bool FUserInterface::HandleWidgetEvent(const FStringHash& EventName, FWidgetEventDelegate* pEventDelegate, const FSharedPtr<FWidgetEvent>& Event)
{
	if (pEventDelegate)
	{
		if (pEventDelegate->m_bAsync)
		{
			// Call asynchronous
			FFireAsyncEventJob* pJob = new FFireAsyncEventJob(this, Event, pEventDelegate->m_Delegate);
			m_ThreadPool.ScheduleJob(pJob);

			return true;
		}
		else if (FSystem::ThreadGetCallingHandle() != m_hThreadHandle)
		{
			F_CRITICAL_SECTION_SCOPE(FMutex, m_QueuedWidgetEventsMutex);

			// Called synchronus event from worker thread. Queue for UI thread to fire
			LQueuedWidgetEvent QueuedEvent;
			QueuedEvent.m_Delegate = pEventDelegate->m_Delegate;
			QueuedEvent.m_Event = Event;
			QueuedEvent.m_Name = EventName;
			m_QueuedWidgetEvents.PushBack(QueuedEvent);

			return true;
		}
		else
		{
			return FireWidgetEvent(EventName, pEventDelegate->m_Delegate, Event);
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	FireWidgetEvent
// Description: N/A
// ----------------------------------------------------------------
bool FUserInterface::FireWidgetEvent(const FStringHash& EventName, FWidgetEvent::LDelegate& Delegate, const FSharedPtr<FWidgetEvent>& Event)
{
#ifndef F_CONFIG_RELEASE
	const fp32 TimeThresholdMsec = 10.0f;
	FTimer Timer;
	Timer.Start();
#endif

	// Call immediately
	bool bReturnValue = Delegate(this, Event);

#ifndef F_CONFIG_RELEASE
	const fp32 ElapsedMsec = (fp32)Timer.Stop() * 1000.0f;
	if (ElapsedMsec > TimeThresholdMsec)
		FLog::Print("[UI] Event '%s' took %f ms to execute, consider making the event asynchronous\n", EventName.GetString().GetPtr(), ElapsedMsec);
#endif

	return bReturnValue;
}

// ----------------------------------------------------------------
// Function:	HandleInputEvent
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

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
		if (ScanCodeEvent.IsKeyboardScanCode() && m_pFocusedWidgetArranged)
		{
			FocusedWidget->OnKeyboardScanCode(*m_pFocusedWidgetArranged, InputState, InputEvent, ScanCodeEvent);

			if (ScanCodeEvent.IsPress() && ScanCodeEvent.GetScanCode() == F_INPUT_KEY_ESC)
				HandleEscape();
		}
	}
	else if (InputEvent.IsTextEvent() && m_pFocusedWidgetArranged)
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
// Function:	LoadLayout
// Description: N/A
// ----------------------------------------------------------------
bool FUserInterface::LoadLayout(const FString& Filename)
{
	FPropertyTreeHashKey Properties;

	if (FPropertyUtil::ReadText(Filename, Properties))
	{
		FPath Path = FPath::FilenameConstruct(Filename);
		FStringHash Key = Path.GetFilenameWithoutExtension();

		F_ASSERT(!m_Layouts.IsKeyUsed(Key));

		m_Layouts[Key] = Properties;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetLayout
// Description: N/A
// ----------------------------------------------------------------
const FPropertyTreeHashKey& FUserInterface::GetLayout(const FStringHash& Name) const
{
	auto It = m_Layouts.Find(Name);
	F_ASSERT2(It.IsValid(), "Layout was not found");
	return *It;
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

	const int nChildren = ArrangedWidget.GetNumChildren();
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

	for (int i = 0; i < m_DragWidgets.GetLength(); i++)
	{
		ivec2 DesiredSize = m_DragWidgets[i]->GetDesiredSize(pStyleSheet, pTextProcessor, Viewport.GetDimensions());
		FCanvasRect Rect = FCanvasRect::SizeConstruct(m_MousePosition - m_DragWidgetOffsets[i], DesiredSize);

		m_ArrangedWidgetRoot.ArrangeChild(pStyleSheet, pTextProcessor, m_DragWidgets[i], Rect);
	}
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
		const bool bNoClip = pWidget->GetFlags().IsSet(FWidget::FLAG_NO_CLIP);

		int PaintFlags = 0;
		if (m_FocusedWidget.Lock() == pWidget)
			PaintFlags |= FWidget::PAINTFLAG_FOCUSED;
		if (m_HoveredWidget.Lock() == pWidget)
			PaintFlags |= FWidget::PAINTFLAG_HOVERED;

		if (!bNoClip)
			pCanvas->PushViewport(WidgetRect);

		pWidget->OnPaint(pStyleSheet, pCanvas, WidgetRect, PaintFlags);

		// Paint children
		const int nChildren = ArrangedWidget.GetNumChildren();
		for (int i = 0; i < nChildren; i++)
			PaintRecursively(pStyleSheet, pCanvas, ArrangedWidget.GetChild(i));

		pWidget->OnPostPaintChildren(pStyleSheet, pCanvas, WidgetRect, PaintFlags);

		if (!bNoClip)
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
			FArrayInplace<FSharedPtr<FWidget>, 32, true> Children;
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
			const FArrangedWidget& Child = ArrangedWidget.GetChild(i);
			if (m_DragWidgets.Find(Child.GetWidget()) != -1)
				continue;

			FSharedPtr<FWidget> Widget = GetHoveredWidgetHelper(Child);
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
			break;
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
			break;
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
				break;
		}
	}

	m_bCanBeginDrag = true;
}

// ----------------------------------------------------------------
// Function:	HandleMouseRelease
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleMouseRelease(const FInputState& InputState, int Button)
{
	HandleDrop();

	for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
	{
		if (pW->GetWidget()->OnMouseRelease(*pW, InputState, Button))
			break;
	}
}

// ----------------------------------------------------------------
// Function:	HandleDrag
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleDrag(const FInputState& InputState, FStyleSheet* pStyleSheet)
{
	if (InputState.IsDown(F_INPUT_MOUSE_0) && m_DragWidgets.IsEmpty() && !m_LockedFocusWidget)
	{
		// Begin drag
		if (m_bCanBeginDrag && m_pHoveredWidgetArranged)
		{
			FSharedPtr<FWidget> HoveredWidget = m_HoveredWidget.Lock();
			
			FCanvasRect Rect = m_pHoveredWidgetArranged->GetRect();
			Rect += HoveredWidget->GetMargin(pStyleSheet);

			// Call OnDrag
			for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
			{
				m_DragWidgets = pW->GetWidget()->OnDrag(); 
				if (m_DragWidgets.IsNonEmpty())
					break;
			}

			// FindArrangedForm offsets used to paint drag widgets
			m_DragWidgetOffsets.SetLength(m_DragWidgets.GetLength());

			for (int i = 0; i < m_DragWidgets.GetLength(); i++)
			{
				const FArrangedWidget* pArrangedWidget = FindArrangedWidget(m_DragWidgets[i]);
				pArrangedWidget->GetLocalPosition(m_MousePosition);

				F_ASSERT(pArrangedWidget != nullptr);

				if (pArrangedWidget)
					m_DragWidgetOffsets[i] = pArrangedWidget->GetLocalPosition(m_MousePosition);
			}
		}

		m_bCanBeginDrag = false;
	}
	else if (m_DragWidgets.IsNonEmpty())
	{
		// Dragging
		for (const FArrangedWidget* pW = m_pHoveredWidgetArranged; pW; pW = pW->GetParent())
		{
			if (pW->GetWidget()->OnDragOver(*pW, InputState))
				break;
		}
	}
}

// ----------------------------------------------------------------
// Function:	HandleDrop
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleDrop()
{
	for (int i = 0; i < m_DragWidgets.GetLength(); i++)
	{
		FSharedPtr<FWidget> HoveredWidget = m_HoveredWidget.Lock();
		if (HoveredWidget)
		{
			F_ASSERT(m_pHoveredWidgetArranged != nullptr);

			// De-select
			FSelectableWidget::Select(this, m_DragWidgets[i], F_WIDGET_SELECT_MODE_REMOVE);

			// Drop
			const ivec2 DropPosition = m_pHoveredWidgetArranged->GetLocalPosition(m_MousePosition);
			HoveredWidget->OnDrop(*m_pHoveredWidgetArranged, m_DragWidgets[i], DropPosition, false);
		}
	}

	m_DragWidgets.Clear();
}

// ----------------------------------------------------------------
// Function:	HandleEscape
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::HandleEscape()
{
	m_DragWidgets.Clear();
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
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	m_RootWidget = Widget;
}

// ----------------------------------------------------------------
// Function:	SetFocusedWidget
// Description: N/A
// ----------------------------------------------------------------
void FUserInterface::SetFocusedWidget(const FSharedPtr<FWidget>& Widget)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_Mutex);

	FSharedPtr<FWidget> PreviousFocusedWidget = m_FocusedWidget.Lock();
	if (PreviousFocusedWidget != Widget)
	{
		FArrangedWidget* pPreviousFocusedWidgetArranged = m_pFocusedWidgetArranged;

		m_PreviousFocusedWidget = m_FocusedWidget;
		m_FocusedWidget = Widget;
		m_pFocusedWidgetArranged = m_ArrangedWidgetRoot.FindArrangedForm(Widget);

		// Call OnFocusChanged for previous focused widget
		if (pPreviousFocusedWidgetArranged)
		{
			PreviousFocusedWidget->OnFocusChanged(*pPreviousFocusedWidgetArranged, false);

			// Call OnChildFocusChanged
			const FArrangedWidget* pParent = pPreviousFocusedWidgetArranged->GetParent();
			while (pParent)
			{
				pParent->GetWidget()->OnChildFocusChanged(*pParent, *pPreviousFocusedWidgetArranged, false);
				pParent = pParent->GetParent();
			}
		}

		// Call OnFocus
		if (m_pFocusedWidgetArranged)
		{
			Widget->OnFocusChanged(*m_pFocusedWidgetArranged, true);

			// Call OnChildFocusChanged
			const FArrangedWidget* pParent = m_pFocusedWidgetArranged->GetParent();
			while (pParent)
			{
				pParent->GetWidget()->OnChildFocusChanged(*pParent, *m_pFocusedWidgetArranged, true);
				pParent = pParent->GetParent();
			}
		}
	}
}
