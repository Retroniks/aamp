// ----------------------------------------------------------------
// File: ui_textbox.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/string.h>
#include <framework/ui/ui_widget.h>

class FUIBrush;

// ----------------------------------------------------------------
// Class:		FTextBox
// Description: N/A
// ----------------------------------------------------------------
class FTextBox : public FWidget
{
	F_CLASS_DECLARE(FTextBox, FWidget);

public:
	enum LTextBoxFlag
	{
		TEXTBOXFLAG_READONLY	= F_BIT(0),		// Text can not be edited
		TEXTBOXFLAG_MULTILINE	= F_BIT(1),		// Allows editing of multiple lines
		TEXTBOXFLAG_COMPACT		= F_BIT(2),		// Do not paint borders
	};

	FTextBox();
	~FTextBox() { }

	// Construct text box
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint text box
	virtual void OnPaint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const;
	// Click event
	virtual bool OnMouseClick(const FArrangedWidget&, const FInputState&, int Button);
	// Type event
	virtual void OnKeyboardType(const FArrangedWidget&, const FInputState&, const FInputEvent& Event, const FString& Text);
	// Scancode event
	virtual void OnKeyboardScanCode(const FArrangedWidget&, const FInputState&, const FInputEvent&, const FInputEventScanCode&);

	// Set text
	void SetText(const FString&);
	// Insert text at caret position
	void InsertText(const FString&);
	// Removes the selection
	void RemoveSelection();
	// Erases all selected characters and clear selection
	void EraseSelection();
	// Set caret position
	void SetCaretPosition(int Position);

	// Set type event
	void SetTypeEvent(const FStringHash& TypeEvent) { m_TypeEvent = TypeEvent; }
	// Returns all text
	const FString& GetText() const { return m_Text; }
	// Returns selected text
	FString GetSelectedText() const;
	// Returns the text box specific flags
	const FFlagField<LTextBoxFlag>& GetTextBoxFlags() const { return m_TextBoxFlags; }
	// Returns the text box specific flags
	FFlagField<LTextBoxFlag>& GetTextBoxFlagsRef() { return m_TextBoxFlags; }
	// Returns true if the text was clipped to the rectangle during the last paint
	bool GetTextClippedLastPaint() const { return m_bTextClippedLastPaint; }

protected:
	// Calculates the desired size
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const;
	// Returns the inner rectangle holding the text
	FCanvasRect GetTextRect(const FStyleSheet*, const FUIBrush* pBorderBrush, const FCanvasRect& Rect) const;
	// Returns the text style
	int GetTextStyle(const FStyleSheet*) const;

private:
	FString m_Text;
	FStringHash m_TypeEvent;
	FFlagField<LTextBoxFlag> m_TextBoxFlags;
	mutable FCachedDesiredSize m_CachedDesiredSize;

	fp64 m_CaretBlinkStart;

	int32 m_CaretPosition;
	int32 m_SelectionStart;

	bool m_bDoSelect;
	mutable bool m_bTextClippedLastPaint;
};
