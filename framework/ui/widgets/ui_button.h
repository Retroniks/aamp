// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/adt/string.h>
#include <framework/ui/ui_widget.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FButton : public FWidget
{
	F_CLASS_DECLARE(FButton, FWidget);

public:
	FButton() : m_bDown(false) { }

	// Construct button
	virtual bool Construct(const FPropertyTreeHashKey&);
	// Paint button
	virtual void OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags);
	//
	virtual bool OnMouseClick(FEventContext&, const FInputState&, int Button);
	//
	virtual bool OnMouseRelease(FEventContext&, const FInputState&, int Button);
	//
	virtual void OnMouseLeave(FEventContext&, const FInputState&);
	// Calculates the buttons desired size
	virtual ivec2 GetDesiredSize(FUIStyle* pStyle) const;

	// Sets the button text
	void SetText(const FString& Text) { m_Text = Text; }

private:
	FString m_Text;
	FStringHash m_ClickEvent;

	bool m_bDown;
};
