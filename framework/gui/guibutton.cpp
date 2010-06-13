// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guibutton.h"

F_CLASS_REGISTER(CGTK_Button);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_ButtonLook_Standard::Create(const CGTK_Skin *pSkin)
{
	static FScopePtr<CGTK_ButtonLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		const FRegistry<> &Container = pSkin->GetElementContainer("Button");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Container.GetValue("ButtonUp", ButtonUpRect);
		Container.GetValue("ButtonDown", ButtonDownRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew CGTK_ButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = CGTK_SkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = CGTK_SkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ButtonLook_Standard::Draw(FCanvas *pCanvas, CGTK_Skin *pSkin, CGTK_Element *pElement, uint32 Data)
{
	CGTK_Button *pButton = (CGTK_Button*)pElement;

	if (Data)
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonDown, ivec2(0, 0), pElement->GetSize());
	else
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonUp, ivec2(0, 0), pElement->GetSize());

	// Draw text
	int FontSize = pElement->GetDefaultFontSize();
	FFont *pFont = pElement->GetDefaultFont();
	const ivec2 &Size = pButton->GetSize();
	const FString &Text = pButton->GetText();

	ivec2 TextPosition(Size.x / 2 - pCanvas->MeasureText(pFont, FontSize, Text) / 2, Size.y / 2 - pFont->GetHeight(FontSize) / 2);

	if (Data)
		pCanvas->PaintText(pFont, TextPosition + ivec2(1, 1), pSkin->GetColor(GTK_COLOR_TEXT), Text, FontSize);
	else
		pCanvas->PaintText(pFont, TextPosition, pSkin->GetColor(GTK_COLOR_TEXT), Text, FontSize);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_ButtonLook_Toggle::Create(const CGTK_Skin *pSkin)
{
	static FScopePtr<CGTK_ButtonLook_Toggle> Look;

	if (Look.IsNullPtr())
	{
		const FRegistry<> &Container = pSkin->GetElementContainer("ToggleButton");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Container.GetValue("ButtonUp", ButtonUpRect);
		Container.GetValue("ButtonDown", ButtonDownRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew CGTK_ButtonLook_Toggle);
		Look->m_SkinPart_ButtonUp = CGTK_SkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = CGTK_SkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ButtonLook_Toggle::Draw(FCanvas *pCanvas, CGTK_Skin *pSkin, CGTK_Element *pElement, uint32 Data)
{
	CGTK_Button *pButton = (CGTK_Button*)pElement;

	if (Data)
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonDown, ivec2(0, 0), pElement->GetSize());
	else
		pSkin->PaintTile(pCanvas, m_SkinPart_ButtonUp, ivec2(0, 0), pElement->GetSize());

	// Draw text
	int FontSize = pElement->GetDefaultFontSize();
	FFont *pFont = pElement->GetDefaultFont();
	const ivec2 &Size = pButton->GetSize();
	const FString &Text = pButton->GetText();

	ivec2 TextPosition(12, Size.y / 2 - pFont->GetHeight(FontSize) / 2);

	pCanvas->PaintText(pFont, TextPosition + ivec2(0, 1), pSkin->GetColor(GTK_COLOR_TEXT), Text, FontSize);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_ButtonLook_Tab::Create(const CGTK_Skin *pSkin)
{
	static FScopePtr<CGTK_ButtonLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		const FRegistry<> &Container = pSkin->GetElementContainer("TabButton");

		ivec4 ActiveRect;
		ivec4 InactiveRect;
		ivec2 BorderSize;

		Container.GetValue("Active", ActiveRect);
		Container.GetValue("Inactive", InactiveRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew CGTK_ButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = CGTK_SkinPart(InactiveRect, BorderSize);
		Look->m_SkinPart_ButtonDown = CGTK_SkinPart(ActiveRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_ButtonLook_Tab::Draw(FCanvas *pCanvas, CGTK_Skin *pSkin, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		pSkin->PaintTileH(pCanvas, m_SkinPart_ButtonDown, Position, Size.x);
	else
		pSkin->PaintTileH(pCanvas, m_SkinPart_ButtonUp, Position, Size.x);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_Button
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_Button::CGTK_Button(EType Type)
{
	m_Type = Type;
	m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Button::Initialize()
{
	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Button::SetProperties(const FRegistry<> &Reg)
{
	CGTK_Element::SetProperties(Reg);

	int Type = -1;

	Reg.GetValue("Text", m_Text);
	Reg.GetValue("Type", Type);

	if (Type >= 0 && Type < MAX_TYPES)
	{
		m_Type = EType(Type);
		CreateLook();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Button::OnPaint(FCanvas* pCanvas)
{
	m_pLook->Draw(pCanvas, m_pSkin, this, m_bDown);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Button::OnMouseClick(const CMouse &Mouse, int Button)
{
	if (Button == MOUSEBUTTON_LEFT)
	{
		if (m_Type == TYPE_STANDARD && !m_bDown)
		{
			m_bDown = true;
		}
		else if (m_Type == TYPE_TOGGLE)
		{
			m_bDown = !m_bDown;
			Signal_OnClick( CGTK_ButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
		else if (m_Type == TYPE_TAB && !m_bDown)
		{
			m_bDown = true;
			Signal_OnClick( CGTK_ButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Button::OnMouseRelease(const CMouse &, int Button)
{
	if (Button == MOUSEBUTTON_LEFT && m_bDown)
	{
		if (m_Type == TYPE_STANDARD)
		{
			m_bDown = false;
			Signal_OnClick( CGTK_ButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Button::OnMouseEnter(const CMouse &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Button::OnMouseLeave(const CMouse &)
{
	if (m_bDown && m_Type == TYPE_STANDARD)
		m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Button::CreateLook()
{
	if (m_Type == TYPE_STANDARD)
		m_pLook = CGTK_ButtonLook_Standard::Create(m_pSkin);
	else if (m_Type == TYPE_TOGGLE)
		m_pLook = CGTK_ButtonLook_Toggle::Create(m_pSkin);
	else if (m_Type == TYPE_TAB)
		m_pLook = CGTK_ButtonLook_Tab::Create(m_pSkin);
	else
		m_pLook = 0x0;
}
