// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_button.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/graphics/text/textprocessor.h>
#include <framework/ui/ui_display.h>
#include <framework/ui/ui_widget.h>
#include <framework/ui/ui_style.h>
#include <framework/ui/ui_eventimpl.h>
#include <framework/ui/ui_eventcontext.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FButton : public FWidget
{
	F_CLASS_DECLARE(FButton, FWidget);

public:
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
	virtual ivec2 GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const;

private:
	FString m_Text;
	FStringHash m_ClickEvent;

	bool m_bDown;
};

F_CLASS_REGISTER(FButton);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_Text = Properties.GetValue<FString>("TEXT", "<Button>");
	m_ClickEvent = Properties.GetValue<FString>("CLICKEVENT", "");

	m_bDown = false;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnPaint(FUIStyle* pStyle, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags)
{
	if (m_bDown)
		pStyle->PaintImage(pCanvas, "BUTTON.DOWN", Rect);
	else
		pStyle->PaintImage(pCanvas, "BUTTON.UP", Rect);

	if (PaintFlags & PAINTFLAG_HOVERED)
		pStyle->PaintImage(pCanvas, "HIGHLIGHT", Rect);

	FFont Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	const FColor32& TextColor = pStyle->GetColor(F_UI_COLOR_TEXT);

	if (m_bDown)
		pCanvas->PaintText(Rect + ivec2(1), m_Text, Font, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
	else
		pCanvas->PaintText(Rect, m_Text, Font, TextColor, F_TEXTSTYLE_ALIGN_H_CENTER | F_TEXTSTYLE_ALIGN_V_CENTER);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::OnMouseClick(FEventContext& rEventContext, const FInputState&, int Button)
{
	m_bDown = true;
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FButton::OnMouseRelease(FEventContext& rEventContext, const FInputState&, int Button)
{
	if (m_bDown)
	{
		rEventContext.InvokeEvent(m_ClickEvent, FNew FUIEventClick(m_This.Lock(), true));
		m_bDown = false;
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FButton::OnMouseLeave(FEventContext&, const FInputState&)
{
	m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetDesiredSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FButton::GetDesiredSize(FUIStyle* pStyle, const ivec2& LayoutSize) const
{
	const FFont& Font = pStyle->GetFont(F_UI_TYPEFACE_DEFAULT);
	ivec2 Measure = FTextProcessor::Measure(m_Text, Font);

	return ivec2(FMax(70, Measure.x + 32), Measure.y * 3);
}
