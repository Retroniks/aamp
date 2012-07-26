// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_textbox.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/adt/string.h>
#include <framework/ui/ui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTextBox
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTextBox : public FWidget
{
	F_CLASS_DECLARE(FTextBox, FWidget);

	enum
	{
		TEXTBOXFLAG_READONLY	= F_BIT(0),
		TEXTBOXFLAG_MULTILINE	= F_BIT(1),
	};

public:
	FTextBox();
	~FTextBox() { }

	// Construct text box
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint text box
	virtual void OnPaint(const FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	//
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	//
	virtual void OnKeyboardType(const FArrangedWidget&, const FInputState&, const FInputEvent& Event, const FString& Text);
	//
	virtual void OnKeyboardScanCode(const FArrangedWidget&, const FInputState&, const FInputEvent&, const FInputEventScanCode&);

	// Sets the cursor position
	void SetCursorPosition(int Position);
	// Set text
	void SetText(const FString&);
	// Returns the active text
	const FString& GetText() const { return m_Text; }

protected:
	// Calculates the desired size
	virtual ivec2 GetLocalDesiredSize(const FUIStyle* pStyle, const FCanvasRect& LayoutRect) const;

	// Removes the selection
	void ClearSelection();
	// Deletes all characters inside the selection
	void DeleteSelection();

private:
	FString m_Text;
	FStringHash m_TypeEvent;
	FFlagField32 m_TextBoxFlags;

	fp64 m_CursorBlinkStart;

	int32 m_CursorPosition;
	int32 m_SelectionStart;

	bool m_bDoSelect;
};
