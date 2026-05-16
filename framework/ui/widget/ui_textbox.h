// ----------------------------------------------------------------
// File: ui_textbox.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/string.h>
#include <framework/base/time/time.h>
#include <framework/ui/ui_widget.h>

class FUIBrush;

// ----------------------------------------------------------------
// Class:		FTextBox
// Description:	N/A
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
	~FTextBox() = default;

	// Setup text box
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint text box
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Click event
	virtual bool OnMouseClick(const FInputState&, int Button) override;
	// Mouse release event
	virtual bool OnMouseRelease(const FInputState&, int Button) override;
	// Mouse move event
	virtual bool OnMouseMove(const FInputState&) override;
	// Type event
	virtual bool OnKeyboardType(const FInputState&, const FInputEvent& Event, const FString& Text) override;
	// Scancode event
	virtual bool OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&) override;

	// Set text
	void SetText(const FString&);
	// Set suffix text
	void SetSuffix(const FString&);
	// Set usage text to show when no text have been inputed
	void SetUsageText(const FString&);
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
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;
	// Returns the inner rectangle holding the text
	FCanvasRect GetTextRect(const FStyleSheet*, const FUIBrush* pBorderBrush, const FCanvasRect& Rect) const;
	// Returns the text style
	int GetTextStyle(const FStyleSheet*) const;

private:
	// Returns the byte position of the word boundary to the left
	int FindWordBoundaryLeft(int iPosition) const;
	// Returns the byte position of the word boundary to the right
	int FindWordBoundaryRight(int iPosition) const;

	FString m_Text;
	FString m_Suffix;
	FString m_UsageText;
	FStringHash m_TypeEvent;
	FFlagField<LTextBoxFlag> m_TextBoxFlags;

	FTime m_CaretBlinkStart;

	int32 m_CaretPosition;
	int32 m_SelectionStart;

	bool m_bDoSelect;
	bool m_bMouseSelecting;

	mutable bool m_bTextClippedLastPaint;
	mutable FCachedDesiredSize m_CachedDesiredSize;
};
