// ----------------------------------------------------------------
// File: ui_button.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/time.h>
#include <framework/base/adt/string.h>
#include <framework/base/adt/delegate.h>
#include <framework/ui/ui_widget.h>

// ----------------------------------------------------------------
// Class:		FButton
// Description: N/A
// ----------------------------------------------------------------
class FButton : public FWidget
{
	F_CLASS_DECLARE(FButton, FWidget);

public:
	enum LType
	{
		TYPE_STANDARD,
		TYPE_TOGGLE,
		TYPE_TAB,
	};

	enum LStatus
	{
		STATUS_UP,
		STATUS_DOWN,
	};

	FButton() : m_Type(TYPE_STANDARD), m_Status(STATUS_UP) { }

	// Construct button
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Update toggle button status
	virtual void OnUpdate(const FArrangedWidget&, const FStepInfo&);
	// Paint button
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Mouse click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Mouse release event
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);
	// Mouse leave event
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&);

	// Set button text
	void SetText(const FString& Text);
	// Set button type
	void SetType(LType Type) { m_Type = Type; }
	// Set button status
	void SetStatus(LStatus Status) { m_Status = Status; }
	// Sets the event to invoke when clicking this button
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Returns the button text
	const FString& GetText() const { return m_Text; }

	// Begin hint flashing
	void BeginHintFlash() { m_FlashTimestamp.Snapshot(); }

	// A delegate that return true if a toggle button is pressed
	FDelegate0<bool> m_pfnIsTogglePressed;

protected:
	// Calculates the buttons desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;

private:
	FString m_Text;
	FStringHash m_Event;
	FTimestamp m_FlashTimestamp;

	LType m_Type;
	LStatus m_Status;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
