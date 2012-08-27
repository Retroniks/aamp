// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/string.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_util.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FButton : public FWidget
{
	F_CLASS_DECLARE(FButton, FWidget);

public:
	enum LType
	{
		TYPE_STANDARD,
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
	// Paint button
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	//
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	//
	virtual bool OnMouseRelease(const FArrangedWidget&, const FInputState&, int Button);
	//
	virtual void OnMouseLeave(const FArrangedWidget&, const FInputState&);

	// Set button text
	void SetText(const FString& Text);
	// Set button type
	void SetType(LType Type) { m_Type = Type; }
	// Set button status
	void SetStatus(LStatus Status) { m_Status = Status; }
	// Sets the event to invoke when clicking this button
	void SetClickEvent(const FStringHash& Event) { m_ClickEvent = Event; }

protected:
	// Calculates the buttons desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const;

private:
	FString m_Text;
	FStringHash m_ClickEvent;

	LType m_Type;
	LStatus m_Status;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
