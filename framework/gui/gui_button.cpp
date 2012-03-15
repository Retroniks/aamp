// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_button.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "gui_button.h"

F_CLASS_REGISTER(FGUIButton);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElementLook* FGUIButtonLook_Standard::Create(const FGUISkin* pSkin)
{
	static FScopePtr<FGUIButtonLook_Standard> Look;

	if (!Look)
	{
		const FPropertyTreeHashKey& Properties = pSkin->GetElementProperties("Button");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Properties.GetValue("ButtonUp", ButtonUpRect);
		Properties.GetValue("ButtonDown", ButtonDownRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGUIButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = FGUISkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = FGUISkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButtonLook_Standard::OnPaint(FCanvas* pCanvas, FGUISkin* pSkin, FGUIElement* pElement, uint32 Data)
{
	FGUIButton* pButton = (FGUIButton*)pElement;

	if (Data)
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonDown, ivec2(0, 0), pElement->GetSize());
	else
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonUp, ivec2(0, 0), pElement->GetSize());

	// Paint text
	int FontSize = pElement->GetDefaultFontSize();
	FFont* pFont = pElement->GetDefaultFont();
	const ivec2& Size = pButton->GetSize();
	const FString& Text = pButton->GetText();

	ivec2 TextPosition(Size.x / 2 - pCanvas->MeasureText(pFont, FontSize, Text) / 2, Size.y / 2 - pFont->GetHeight(FontSize) / 2);

	if (Data)
		pCanvas->PaintText(pFont, TextPosition + ivec2(1, 1), pSkin->GetColor(F_GUI_COLOR_TEXT), Text, FontSize);
	else
		pCanvas->PaintText(pFont, TextPosition, pSkin->GetColor(F_GUI_COLOR_TEXT), Text, FontSize);

	pCanvas->PaintLine(TextPosition, TextPosition + ivec2(40, 0), F_COLOR_BLACK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElementLook* FGUIButtonLook_Toggle::Create(const FGUISkin* pSkin)
{
	static FScopePtr<FGUIButtonLook_Toggle> Look;

	if (!Look)
	{
		const FPropertyTreeHashKey& Properties = pSkin->GetElementProperties("ToggleButton");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Properties.GetValue("ButtonUp", ButtonUpRect);
		Properties.GetValue("ButtonDown", ButtonDownRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGUIButtonLook_Toggle);
		Look->m_SkinPart_ButtonUp = FGUISkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = FGUISkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButtonLook_Toggle::OnPaint(FCanvas* pCanvas, FGUISkin* pSkin, FGUIElement* pElement, uint32 Data)
{
	FGUIButton* pButton = (FGUIButton*)pElement;

	if (Data)
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonDown, ivec2(0, 0), pElement->GetSize());
	else
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonUp, ivec2(0, 0), pElement->GetSize());

	// Paint text
	int FontSize = pElement->GetDefaultFontSize();
	FFont* pFont = pElement->GetDefaultFont();
	const ivec2& Size = pButton->GetSize();
	const FString& Text = pButton->GetText();

	ivec2 TextPosition(12, Size.y / 2 - pFont->GetHeight(FontSize) / 2);

	pCanvas->PaintText(pFont, TextPosition + ivec2(0, 1), pSkin->GetColor(F_GUI_COLOR_TEXT), Text, FontSize);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElementLook* FGUIButtonLook_Tab::Create(const FGUISkin* pSkin)
{
	static FScopePtr<FGUIButtonLook_Standard> Look;

	if (!Look)
	{
		const FPropertyTreeHashKey& Properties = pSkin->GetElementProperties("TabButton");

		ivec4 ActiveRect;
		ivec4 InactiveRect;
		ivec2 BorderSize;

		Properties.GetValue("Active", ActiveRect);
		Properties.GetValue("Inactive", InactiveRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGUIButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = FGUISkinPart(InactiveRect, BorderSize);
		Look->m_SkinPart_ButtonDown = FGUISkinPart(ActiveRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButtonLook_Tab::OnPaint(FCanvas* pCanvas, FGUISkin* pSkin, const ivec2& Position, const ivec2& Size, uint32 Data)
{
	if (Data)
		pSkin->PaintTileH(pCanvas, m_SkinPart_ButtonDown, Position, Size.x);
	else
		pSkin->PaintTileH(pCanvas, m_SkinPart_ButtonUp, Position, Size.x);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIButton::FGUIButton(LType Type)
{
	m_Type = Type;
	m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButton::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButton::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

	int Type = -1;

	Properties.GetValue("Text", m_Text);
	Properties.GetValue("Type", Type);

	if (Type >= 0 && Type < MAX_TYPES)
	{
		m_Type = LType(Type);
		CreateLook();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButton::OnPaint(FCanvas* pCanvas)
{
	m_pLook->OnPaint(pCanvas, m_pSkin, this, m_bDown);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIButton::OnMouseClick(const FInputState& InputState, int Button)
{
	if (Button == F_INPUT_MOUSE_0)
	{
		if (m_Type == TYPE_STANDARD && !m_bDown)
		{
			m_bDown = true;
		}
		else if (m_Type == TYPE_TOGGLE)
		{
			m_bDown = !m_bDown;
			m_Signal_OnClick( FGUIButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
		else if (m_Type == TYPE_TAB && !m_bDown)
		{
			m_bDown = true;
			m_Signal_OnClick( FGUIButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIButton::OnMouseRelease(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0 && m_bDown)
	{
		if (m_Type == TYPE_STANDARD)
		{
			m_bDown = false;
			m_Signal_OnClick( FGUIButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButton::OnMouseEnter(const FInputState&)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButton::OnMouseLeave(const FInputState&)
{
	if (m_bDown && m_Type == TYPE_STANDARD)
		m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIButton::CreateLook()
{
	if (m_Type == TYPE_STANDARD)
		m_pLook = FGUIButtonLook_Standard::Create(m_pSkin);
	else if (m_Type == TYPE_TOGGLE)
		m_pLook = FGUIButtonLook_Toggle::Create(m_pSkin);
	else if (m_Type == TYPE_TAB)
		m_pLook = FGUIButtonLook_Tab::Create(m_pSkin);
	else
		m_pLook = 0x0;
}
