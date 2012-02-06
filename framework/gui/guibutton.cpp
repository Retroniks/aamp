// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guibutton.h"

F_CLASS_REGISTER(FGTKButton);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKElementLook* FGTKButtonLook_Standard::Create(const FGTKSkin* pSkin)
{
	static FScopePtr<FGTKButtonLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		const FPropertyTree<>& Properties = pSkin->GetElementProperties("Button");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Properties.GetValue("ButtonUp", ButtonUpRect);
		Properties.GetValue("ButtonDown", ButtonDownRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGTKButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = FGTKSkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = FGTKSkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButtonLook_Standard::OnPaint(FCanvas* pCanvas, FGTKSkin* pSkin, FGTKElement* pElement, uint32 Data)
{
	FGTKButton* pButton = (FGTKButton*)pElement;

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
		pCanvas->PaintText(pFont, TextPosition + ivec2(1, 1), pSkin->GetColor(GTK_COLOR_TEXT), Text, FontSize);
	else
		pCanvas->PaintText(pFont, TextPosition, pSkin->GetColor(GTK_COLOR_TEXT), Text, FontSize);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKElementLook* FGTKButtonLook_Toggle::Create(const FGTKSkin* pSkin)
{
	static FScopePtr<FGTKButtonLook_Toggle> Look;

	if (Look.IsNullPtr())
	{
		const FPropertyTree<>& Properties = pSkin->GetElementProperties("ToggleButton");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Properties.GetValue("ButtonUp", ButtonUpRect);
		Properties.GetValue("ButtonDown", ButtonDownRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGTKButtonLook_Toggle);
		Look->m_SkinPart_ButtonUp = FGTKSkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = FGTKSkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButtonLook_Toggle::OnPaint(FCanvas* pCanvas, FGTKSkin* pSkin, FGTKElement* pElement, uint32 Data)
{
	FGTKButton* pButton = (FGTKButton*)pElement;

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

	pCanvas->PaintText(pFont, TextPosition + ivec2(0, 1), pSkin->GetColor(GTK_COLOR_TEXT), Text, FontSize);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKElementLook* FGTKButtonLook_Tab::Create(const FGTKSkin* pSkin)
{
	static FScopePtr<FGTKButtonLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		const FPropertyTree<>& Properties = pSkin->GetElementProperties("TabButton");

		ivec4 ActiveRect;
		ivec4 InactiveRect;
		ivec2 BorderSize;

		Properties.GetValue("Active", ActiveRect);
		Properties.GetValue("Inactive", InactiveRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGTKButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = FGTKSkinPart(InactiveRect, BorderSize);
		Look->m_SkinPart_ButtonDown = FGTKSkinPart(ActiveRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButtonLook_Tab::OnPaint(FCanvas* pCanvas, FGTKSkin* pSkin, const ivec2& Position, const ivec2& Size, uint32 Data)
{
	if (Data)
		pSkin->PaintTileH(pCanvas, m_SkinPart_ButtonDown, Position, Size.x);
	else
		pSkin->PaintTileH(pCanvas, m_SkinPart_ButtonUp, Position, Size.x);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKButton::FGTKButton(EType Type)
{
	m_Type = Type;
	m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButton::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButton::OnProperties(const FPropertyTree<>& Properties)
{
	FGTKElement::OnProperties(Properties);

	int Type = -1;

	Properties.GetValue("Text", m_Text);
	Properties.GetValue("Type", Type);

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
void FGTKButton::OnPaint(FCanvas* pCanvas)
{
	m_pLook->OnPaint(pCanvas, m_pSkin, this, m_bDown);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKButton::OnMouseClick(const FInputState& InputState, int Button)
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
			m_Signal_OnClick( FGTKButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
		else if (m_Type == TYPE_TAB && !m_bDown)
		{
			m_bDown = true;
			m_Signal_OnClick( FGTKButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKButton::OnMouseRelease(const FInputState&, int Button)
{
	if (Button == F_INPUT_MOUSE_0 && m_bDown)
	{
		if (m_Type == TYPE_STANDARD)
		{
			m_bDown = false;
			m_Signal_OnClick( FGTKButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButton::OnMouseEnter(const FInputState&)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButton::OnMouseLeave(const FInputState&)
{
	if (m_bDown && m_Type == TYPE_STANDARD)
		m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKButton::CreateLook()
{
	if (m_Type == TYPE_STANDARD)
		m_pLook = FGTKButtonLook_Standard::Create(m_pSkin);
	else if (m_Type == TYPE_TOGGLE)
		m_pLook = FGTKButtonLook_Toggle::Create(m_pSkin);
	else if (m_Type == TYPE_TAB)
		m_pLook = FGTKButtonLook_Tab::Create(m_pSkin);
	else
		m_pLook = 0x0;
}
