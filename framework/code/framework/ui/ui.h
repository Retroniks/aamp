// ----------------------------------------------------------------
// File: ui.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/mutex.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/types/delegate.h>
#include <framework/graphics/renderer/canvas.h>
#include <framework/app/cursor.h>
#include "ui_compoundwidget.h"
#include "ui_event.h"

class FApplication;
class FStyleSheet;
class FWindow;

// ----------------------------------------------------------------
// Class:		FUserInterface
// Description:	N/A
// ----------------------------------------------------------------
class FUserInterface
{
	struct LQueuedWidgetEvent
	{
		// Event delegate to invoke
		FWidgetEvent::LDelegate m_Delegate;
		// Event to dispatch
		FSharedPtr<FWidgetEvent> m_Event;
	};

	struct LDirtyRect
	{
		// Screen-space rectangle that needs repainting
		FCanvasRect m_Rect;
		// Counts down frames before the rect is cleared
		int m_FrameCounter;
	};

	struct LDragState
	{
		// Parent of the widget that initiated the drag
		FWeakPtr<FWidget> m_Parent;
		// Widget hovered at the time drag was armed (mouse button pressed)
		FWeakPtr<FWidget> m_StartWidget;
		// Widgets currently being dragged
		FArray<FSharedPtr<FWidget>> m_Widgets;
		// Offset from widget corner to cursor, computed at drag start
		FArray<ivec2> m_WidgetOffsets;
		// Mouse position at the time drag was armed (mouse button pressed)
		ivec2 m_StartPosition;
		// True if drag can be started (armed on mouse press, cleared on drag begin)
		bool m_bCanBegin = false;
	};

public:
	using LStyleSheetLoader = FDelegate<FStyleSheet*(int DisplayScale)>;

	FUserInterface();
	~FUserInterface();

	// Initialize with window, text processor and stylesheet loader
	bool Initialize(FWindow*, FTextProcessor*, LStyleSheetLoader StyleSheetLoader);
	// Removes all widgets
	void Clear();
	// Update and paint
	void UpdateAndPaint(FApplication*, FWindow*, FCanvas*, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo);

	// Request OS mouse cursor for this frame
	void RequestCursor(FSystemCursor Cursor);
	// Reload stylesheet for the current display scale and rearrange and repaint everything
	bool ReloadStyleSheet();

	// Override window display scale rounded to the nearest integer
	void SetDisplayScaleOverride(float32 Scale);
	// Convert a logical distance to pixels at the current display scale
	int ScaleToDisplay(int Value) const { return Value * m_DisplayScale; }
	// Convert pixels at the current display scale to a logical distance
	int ScaleFromDisplay(int Value) const { return Value / m_DisplayScale; }

	// Handle and dispatch input events
	void HandleInputEvent(const FInputState&, const FInputEvent&);
	// Handle file dropped by OS
	void HandleSystemDropFile(const FPath&);
	// Handle text dropped by OS
	void HandleSystemDropText(const FString&);

	// Invalidate a screen-space rectangle to force a repaint of that particular area
	void RepaintRect(const FCanvasRect&);
	// Invalidate entire screen to force a repaint of everything
	void RepaintAll();

	// Invoke event
	bool InvokeEvent(const FSharedPtr<FWidget>& Target, const FSharedPtr<FWidgetEvent>& Event);

	// Load a layout file
	bool LoadLayout(const FString& Filename);
	// Instance a previously loaded layout
	FSharedPtr<FWidget> InstanceLayout(const FStringHash& Name);
	// Instance a layout from memory
	FSharedPtr<FWidget> InstanceLayout(const FPropertyMapStringKey& Layout);
	// Instance a layout from disk
	FSharedPtr<FWidget> InstanceLayoutFile(const FString& Filename);

	// Lock focus to the specified widget
	[[nodiscard]] bool LockFocus(const FSharedPtr<FWidget>& Widget);
	// Unlock locked focus
	void UnlockFocus(const FSharedPtr<FWidget>& Widget);

	// Lock update and rendering mutex. This must be done if you are modifying widget states on other threads
	void LockMutex() { m_Mutex.Lock(); }
	// Unlock mutex
	void UnlockMutex() { m_Mutex.Unlock(); }

	// Sets the root widget
	void SetRootWidget(const FSharedPtr<FCompoundWidget>& Widget);
	// Sets the currently focused widget
	void SetFocusedWidget(const FSharedPtr<FWidget>& Widget);

	// Sets user settings
	void SetUserSettings(const FPropertyMapStringKey& UserSettings) { m_UserSettings = UserSettings; }
	// Collects all user settings
	void CollectUserSettings(FPropertyMapStringKey&) const;

	// Returns the root widget
	FSharedPtr<FCompoundWidget> GetRootWidget() const { return m_RootWidget; }
	// Returns the currently focused widget (thread-safe)
	FSharedPtr<FWidget> GetFocusedWidget() const;
	// Returns the previous focused widget (thread-safe)
	FSharedPtr<FWidget> GetPreviousFocusedWidget() const;
	// Returns the currently hovered widget (thread-safe)
	FSharedPtr<FWidget> GetHoveredWidget() const;
	// Returns the thread pool
	FThreadPool* GetThreadPool() { return &m_ThreadPool; }
	// Returns the UI thread identifier
	FThreadId GetThreadId() const { return m_ThreadId; }
	// Returns the stylesheet
	FStyleSheet* GetStyleSheet() const { return m_pStyleSheet; }
	// Returns the text processor
	FTextProcessor* GetTextProcessor() const { return m_pTextProcessor; }
	// Returns integer display scale
	int GetDisplayScale() const { return m_DisplayScale; }

private:
	// Rearrange every widget in the logical widget tree, including hidden ones
	void RearrangeRecursively(const FSharedPtr<FWidget>&);
	// Update
	void Update(FApplication*, const FCanvasRect& Viewport, const FInputState& InputState, const FStepInfo& StepInfo);
	// Paint
	void Paint(FCanvas*);
	// Update widgets
	void UpdateRecursively(FStyleSheet*, FWidget*, const FStepInfo&);
	// Arrange widgets recursively
	void ArrangeRecursively(FStyleSheet*, FTextProcessor*, const FCanvasRect& Viewport);
	// Paint widgets recursively
	void PaintRecursively(FStyleSheet*, FWidget*, FCanvas*, const FCanvasRect& DirtyRect);
	// Notify widgets that they are removed from this user interface
	void NotifyRemovedRecursively(const FSharedPtr<FWidget>&);
	// Recursive helper for CollectUserSettings
	void CollectUserSettingsRecursively(const FSharedPtr<FWidget>&, FPropertyMapStringKey&) const;

	// Set display scale and override state and reload the stylesheet if the scale changed
	void UpdateDisplayScale(int Scale, bool bOverride);
	// Returns the current integer display scale
	int GetDisplayScale(const FWindow* pWindow) const;

	// Calls event delegate function
	bool FireWidgetEvent(FWidgetEvent::LDelegate&, const FSharedPtr<FWidgetEvent>& Event);
	// Call or queue an event
	bool HandleWidgetEvent(FWidgetEventDelegate*, const FSharedPtr<FWidgetEvent>& Event);
	// Handle mouse move event
	void HandleMouseMove(const FInputState&);
	// Handle mouse wheel event
	void HandleMouseWheel(const FInputState&, int Value);
	// Handle mouse click event
	void HandleMouseClick(const FInputState&, int Button);
	// Handle mouse double click event
	void HandleMouseDbClick(const FInputState&, int Button);
	// Handle mouse release event
	void HandleMouseRelease(const FInputState&, int Button);
	// Handle mouse enter/leave event
	void HandleMouseEnterAndLeave(const FInputState&, const FSharedPtr<FWidget>& OldHoveredWidget, const FSharedPtr<FWidget>& NewHoveredWidget);
	// Handle keyboard type event
	void HandleKeyboardType(const FInputState&, const FInputEvent&, const FString&);
	// Handle keyboard scancode event
	void HandleKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&);
	// Handle drag event
	void HandleDrag(const FInputState&, FStyleSheet*);
	// Handle drop event
	void HandleDrop();
	// Clear current drag
	void ClearDrag();

	// Returns the hovered widget
	FSharedPtr<FWidget> FindHoveredWidget();
	// Recursive helper function
	FSharedPtr<FWidget> FindHoveredWidgetHelper(const FWidget*);

private:
	// Loaded layouts
	FFlatMap<FStringHash, FPropertyMapStringKey> m_Layouts;
	// Dirty rectangles
	FArray<LDirtyRect> m_DirtyRects;
	// Mutex for dirty rectangles requested from other threads
	FMutex m_DirtyRectsMutex;
	// Queued events from other threads
	FArray<LQueuedWidgetEvent> m_QueuedWidgetEvents;
	// Mutex for widget event queue and pending focused widget
	FMutex m_QueuedWidgetEventsMutex;
	// Focused widget
	FWeakPtr<FWidget> m_FocusedWidget;
	// Pending focused widget for next Update
	FWeakPtr<FWidget> m_PendingFocusedWidget;
	// Previously focused widget
	FWeakPtr<FWidget> m_PreviousFocusedWidget;
	// Hovered widget
	FWeakPtr<FWidget> m_HoveredWidget;
	// Locked focus widget
	FSharedPtr<FWidget> m_LockedFocusWidget;
	// Root widget
	FSharedPtr<FCompoundWidget> m_RootWidget;
	// User settings
	FPropertyMapStringKey m_UserSettings;
	// Viewport
	FCanvasRect m_Viewport;
	// Integer display scale
	int m_DisplayScale;
	// True if display scale is overridden
	bool m_bDisplayScaleOverride = false;
	// Thread pool for async events
	FThreadPool m_ThreadPool;
	// Thread ID
	FThreadId m_ThreadId;
	// Lock for thread safe handling of widgets
	FMutex m_Mutex;
	// Stylesheet
	FStyleSheet* m_pStyleSheet = nullptr;
	// Stylesheet loader invoked when the OS display scale changes
	LStyleSheetLoader m_StyleSheetLoader;
	// Text processor
	FTextProcessor* m_pTextProcessor = nullptr;
	// Mouse position
	ivec2 m_MousePosition;
	// Drag and drop state
	LDragState m_Drag;
	// Widget a following double click must land on to count as one
	FWeakPtr<FWidget> m_DoubleClickWidget;
	// Dirty rect clear counter
	int m_DirtyRectFrameCounter;
	// Cursor requested for this frame
	FSystemCursor m_RequestedCursor;
};
