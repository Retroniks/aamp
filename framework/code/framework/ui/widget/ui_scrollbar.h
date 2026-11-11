// ----------------------------------------------------------------
// File: ui_scrollbar.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_event.h>

class FButton;

// ----------------------------------------------------------------
// Class:		FScrollBar
// Description:	N/A
// ----------------------------------------------------------------
class FScrollBar : public FCompoundWidget
{
	F_CLASS_DECLARE(FScrollBar, FCompoundWidget);

public:
	FScrollBar();
	~FScrollBar();

	// Construct
	virtual void Construct() override;
	// Setup scroll bar
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Update smooth scrolling
	virtual void Update(const FStepInfo&) override;
	// Arrange arrow buttons
	virtual void Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor) override;
	// Returns the arrow buttons
	virtual void GetChildren(FArray<FSharedPtr<FWidget>>&) const override;
	// Returns the UI event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }
	// Scroll event
	virtual bool OnMouseWheel(const FInputState&, int Delta) override;
	// Move event
	virtual bool OnMouseMove(const FInputState&) override;
	// Click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Release event
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Mouse leave event
	virtual void OnMouseLeave(const FInputState&) override;

	// Cancel captured interaction when focus is lost
	virtual void OnFocusLost(const FSharedPtr<FWidget>&) override;
	// Cancel captured interaction when removed
	virtual void OnRemoved() override;

	// Scroll n units
	void Scroll(float32 Amount);
	// Set scroll sensitivity
	void SetSensitivity(float32 Sensitivity) { m_Sensitivity = Sensitivity; }
	// Set current window and virtual height
	void SetContentHeight(int WindowHeight, int ContentHeight, bool bKeepWindowAtEnd);
	// Set the position of the thumb anywhere within the virtual height
	void SetWindowPosition(int WindowPosition);
	// Returns the visible window height
	int GetWindowHeight() const { return m_WindowHeight; }
	// Returns the visible window top position
	int GetWindowPosition() const;
	// Returns the scroll speed
	float32 GetScrollSpeed() const { return m_Speed; }

protected:
	// Up, pressed and disabled brushes of the back and forward arrow buttons
	using LArrowBrushes = FHashKey[2][3];

	// Returns the rectangle of the thumb
	virtual FCanvasRect GetThumbRect(const FCanvasRect& ScrollRect) const pure;
	// Returns the scroll axis as a vector index, 0 for horizontal and 1 for vertical
	virtual int GetScrollAxis() const pure;
	// Returns the brushes of the arrow buttons
	virtual const LArrowBrushes& GetArrowBrushes() const pure;

	// Returns true if the arrow can scroll in this direction
	bool CanScrollArrow(int Direction) const;
	// Release captured mouse interaction
	void StopInteraction();
	// Set scroll velocity to zero
	void StopScrolling();
	// Cancel a hold its button no longer arms and synchronize the disabled state of the arrow buttons
	void UpdateArrowButtons();
	// Stop repeating the held arrow and release its button
	void StopArrowRepeat();

	// Returns the track with optional arrow buttons excluded
	FCanvasRect GetTrackRect(const FCanvasRect&) const;
	// Returns the number of arrow buttons that fit at each end of the rectangle and their length along the scroll axis
	int GetNumEndArrows(const FCanvasRect&, int& rArrowLength) const;

	// When pressing an arrow button
	bool Event_PressArrow(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

protected:
	// Back and forward arrow buttons at the start followed by those at the end. Single arrows use the first and the last
	FSharedPtr<FButton> m_aArrowButtons[4];
	// For listening on arrow button events
	FWidgetEventHandler m_EventHandler;
	// Time until the next held arrow scroll
	FDuration m_RepeatTime;

	// Current scroll speed
	float32 m_Speed = 0.0f;
	// Current error in scroll speed when truncating to integer
	float32 m_Error = 0.0f;
	// Scroll sensitivity
	float32 m_Sensitivity = 5.0f;
	// The height within m_ContentHeight that are visible
	int m_WindowHeight = 0;
	// The starting position of the window within m_ContentHeight
	int m_WindowPosition = 0;
	// Height of content to scroll
	int m_ContentHeight = 0;
	// Index of the arrow button held by the mouse or -1
	int m_iHeldArrow = -1;
	// Offset from thumb where the user clicked. We want to maintain this offset
	int m_ThumbClickOffset = 0;
	// True if user click and hold on the thumb
	bool m_bDraggingThumb = false;
};

// ----------------------------------------------------------------
// Class:		FScrollBarVertical
// Description:	N/A
// ----------------------------------------------------------------
class FScrollBarVertical : public FScrollBar
{
	F_CLASS_DECLARE(FScrollBarVertical, FScrollBar);

public:
	// Paints a vertical scroll bar
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

protected:
	// Returns the rectangle of the thumb
	virtual FCanvasRect GetThumbRect(const FCanvasRect& ScrollRect) const override;
	// Returns the vertical scroll axis
	virtual int GetScrollAxis() const override { return 1; }
	// Returns the up and down arrow brushes
	virtual const LArrowBrushes& GetArrowBrushes() const override;
};
