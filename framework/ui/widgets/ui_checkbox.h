// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_checkbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/string.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_event.h>
#include <framework/ui/ui_util.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FCheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FCheckBox : public FWidget
{
	F_CLASS_DECLARE(FCheckBox, FWidget);

public:
	enum LStatus
	{
		STATUS_CHECKED,
		STATUS_UNCHECKED,
	};

	FCheckBox() : m_Status(STATUS_UNCHECKED) { }

	// Construct
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint check box
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, const FCanvasRect& LayoutRect) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);

	// Set text
	void SetText(const FString& Text) { m_Text = Text; }
	// Set event to trigger when status is changed
	void SetEvent(const FStringHash& Event) { m_Event = Event; }
	// Set current status
	void SetStatus(LStatus Status) { m_Status = Status; }
	// Returns the current status
	LStatus GetStatus() const { return m_Status; }

private:
	LStatus m_Status;
	FString m_Text;
	FStringHash m_Event;
	mutable FCachedDesiredSize m_CachedDesiredSize;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FWidgetEvent_CheckBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FWidgetEvent_CheckBox : public FWidgetEvent
{
	F_CLASS_DECLARE(FWidgetEvent_CheckBox, FWidgetEvent);

public:
	FWidgetEvent_CheckBox(const FSharedPtr<FWidget>& Source, FCheckBox::LStatus Status) : FWidgetEvent(Source), m_Status(Status) { }

	// Returns the new check box status
	FCheckBox::LStatus GetStatus() const { return m_Status; }

private:
	FCheckBox::LStatus m_Status;
};
