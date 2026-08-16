// ----------------------------------------------------------------
// File: ui_checkbox.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_event.h>

// ----------------------------------------------------------------
// Class:		FCheckBox
// Description:	N/A
// ----------------------------------------------------------------
class FCheckBox : public FWidget
{
	F_CLASS_DECLARE(FCheckBox, FWidget);

public:
	enum LStatus
	{
		STATUS_CHECKED,
		STATUS_UNCHECKED,
	};

	using LEventClass = FWidgetEvent_Parameter<FCheckBox::LStatus>;

	FCheckBox() : m_Status(STATUS_UNCHECKED) { }

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Save the current status
	virtual void SaveUserSettings(FPropertyMapStringKey&) const override;
	// Paint check box
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Called when a mouse button is clicked. Returns true if handled otherwise false
	virtual bool OnMouseClick(const FInputState&, int Button) override;

	// Set text
	void SetText(const FString& Text) { m_Text = Text; }
	// Set event to trigger when status is changed
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Set current status
	void SetStatus(LStatus Status);
	// Returns the current status
	LStatus GetStatus() const { return m_Status; }

private:
	LStatus m_Status;
	FString m_Text;
	FStringHash m_Event;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
