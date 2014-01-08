// ----------------------------------------------------------------
// File: ui.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/conc/mutex.h>
#include <framework/base/conc/threadpool.h>
#include <framework/base/mem/allocator_linear.h>
#include <framework/graphics/raster/canvas.h>
#include "ui_event.h"

class FWidget;
class FStyleSheet;

// ----------------------------------------------------------------
// Class:		FUserInterface
// Description: N/A
// ----------------------------------------------------------------
class FUserInterface
{
	struct LQueuedWidgetEvent
	{
		FWidgetEvent::LDelegate m_Delegate;
		FSharedPtr<FWidgetEvent> m_Event;
		FStringHash m_Name;
	};

public:
	FUserInterface();
	~FUserInterface();

	// Removes all widgets
	void Clear();
	// Update and paint
	void UpdateAndPaint(FStyleSheet*, FCanvas*, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo);
	// Invalidate a screen-space rectangle to force a repaint of that particular area
	void InvalidateRect(const FCanvasRect&);
	// Invalidate entire screen to force a repaint of everything
	void InvalidateScreen();
	// Invoke event
	bool InvokeEvent(const FStringHash& EventName, const FSharedPtr<FWidget>& Source, FWidgetEvent* pEvent);

	// Handle and dispatch input events
	void HandleInputEvent(const FInputState&, const FInputEvent&);
	// Start text input
	void StartTextInput();
	// Stop text input
	void StopTextInput();

	// Load a layout file
	bool LoadLayout(const FString& Filename);
	// Returns a loaded layout
	const FPropertyTreeHashKey& GetLayout(const FStringHash& Name) const;

	// Lock focus to the specified widget
	void LockFocus(const FSharedPtr<FWidget>& Widget);
	// Unlock locked focus
	void UnlockFocus(const FSharedPtr<FWidget>& Widget);

	// Lock update and rendering mutex. This must be done if you are modifying widget states for other threads
	void LockMutex() { m_Mutex.Lock(); }
	// Unlock mutex
	void UnlockMutex() { m_Mutex.Unlock(); }

	// Sets the root widget
	void SetRootWidget(const FSharedPtr<FWidget>& Widget);
	// Sets the currently focused widget
	void SetFocusedWidget(const FSharedPtr<FWidget>& Widget);
	// Returns the root widget
	FSharedPtr<FWidget> GetRootWidget() const { return m_RootWidget; }
	// Returns the currently focused widget
	FSharedPtr<FWidget> GetFocusedWidget() const { return m_FocusedWidget.Lock(); }
	// Returns the previous focused widget
	FSharedPtr<FWidget> GetPreviousFocusedWidget() const { return m_PreviousFocusedWidget.Lock(); }
	// Returns the currently focused arranged widget
	const FArrangedWidget* GetFocusedArrangedWidget() const { return m_pFocusedWidgetArranged; }
	// Returns a pointer to the arranged form of a specific widget
	const FArrangedWidget* FindArrangedWidget(const FSharedPtr<FWidget>& Widget) const { return m_ArrangedWidgetRoot.FindArrangedForm(Widget); }

	// Returns the currently hovered widget
	FSharedPtr<FWidget> GetHoveredWidget() { return m_HoveredWidget.Lock(); }
	// Returns allocator used to allocate memory for arranged widgets
	FMemoryAllocatorLinear& GetAllocator() { return m_Allocator; }
	// Returns the thread pool
	FThreadPool* GetThreadPool() { return &m_ThreadPool; }
	// Returns the UI thread handle
	int64 GetThreadHandle() const { return m_hThreadHandle; }

private:
	// Update
	void Update(FStyleSheet*, FTextProcessor* pTextProcessor, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo);
	// Paint
	void Paint(FStyleSheet*, FCanvas*, const FCanvasRect& Viewport);

	// Update widgets
	void UpdateRecursively(FStyleSheet*, const FStepInfo&, const FArrangedWidget&);
	// Arrange widgets recursively
	void ArrangeRecursively(FStyleSheet*, FTextProcessor*, const FCanvasRect& Viewport);
	// Paint widgets recursively
	void PaintRecursively(FStyleSheet*, FCanvas*, const FArrangedWidget&);
	// Notify widgets that they are removed from this user interface
	void NotifyRemovedRecursively(const FSharedPtr<FWidget>&);

	// TBA
	bool FireWidgetEvent(const FStringHash& EventName, FWidgetEvent::LDelegate&, const FSharedPtr<FWidgetEvent>& Event);
	// TBA
	bool HandleWidgetEvent(const FStringHash& EventName, FWidgetEventDelegate*, const FSharedPtr<FWidgetEvent>& Event);
	// Handle mouse move event
	void HandleMouseMove(const FInputState&);
	// Handle mouse wheel event
	void HandleMouseWheel(const FInputState&, int Value);
	// Handle mouse click event
	void HandleMouseClick(const FInputState&, int Button);
	// Handle mouse release event
	void HandleMouseRelease(const FInputState&, int Button);
	// Handle drag event
	void HandleDrag(const FInputState&, FStyleSheet*);
	// Handle drop event
	void HandleDrop();
	// Handle ESC key event
	void HandleEscape();

	// Returns the hovered widget
	FSharedPtr<FWidget> FindHoveredWidget();
	// Recursive helper function
	FSharedPtr<FWidget> GetHoveredWidgetHelper(const FArrangedWidget& ArrangedWidget);

private:
	// Returns true if the 
	bool IsRectInvalidiated(const FCanvasRect&);

private:
	// Loaded layouts
	FMap<FStringHash, FPropertyTreeHashKey> m_Layouts;
	// List of all dirty rectangles
	FArrayPOD<FCanvasRect> m_InvalidatedRects;
	// Queued events from other threads
	FArray<LQueuedWidgetEvent> m_QueuedWidgetEvents;
	// Root widget
	FSharedPtr<FWidget> m_RootWidget;
	// Focused widget
	FWeakPtr<FWidget> m_FocusedWidget;
	// Focused widget
	FWeakPtr<FWidget> m_PreviousFocusedWidget;
	// Hovered widget
	FWeakPtr<FWidget> m_HoveredWidget;
	// Locked focus widget
	FSharedPtr<FWidget> m_LockedFocusWidget;
	// Widget currently being dragged
	FArray<FSharedPtr<FWidget>> m_DragWidgets;
	// Offset from widget corner
	FArray<ivec2> m_DragWidgetOffsets;
	// Arranged form of focused widget
	FArrangedWidget* m_pFocusedWidgetArranged;
	// Arranged form of hovered widget
	FArrangedWidget* m_pHoveredWidgetArranged;
	// Arranged widget structure
	FArrangedWidget m_ArrangedWidgetRoot;
	// Memory allocator for allocation of arranged widgets
	FMemoryAllocatorLinear m_Allocator;
	// Thread pool for async events
	FThreadPool m_ThreadPool;
	// Lock for thread safe handling of widgets
	FMutexReentrant m_Mutex;
	// Mouse position
	ivec2 m_MousePosition;
	// Thread handle
	int64 m_hThreadHandle;
	// Dirty rect clear counter
	int m_InvalidatedFrameCounter;
	// True if drag and drop should can be started
	bool m_bCanBeginDrag;
};
