// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/render/canvas.h>
#include "guibutton.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CButton);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CButtonLook_Standard::Create(const CSkin *pSkin)
{
	static TScopePtr<CButtonLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("Button");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Container.GetValue("ButtonUp", ButtonUpRect);
		Container.GetValue("ButtonDown", ButtonDownRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = CSkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = CSkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButtonLook_Standard::Draw(CCanvas *pCanvas, CSkin *pSkin, CElement *pElement, uint32 Data)
{
	CButton *pButton = (CButton*)pElement;

	if (Data)
		pSkin->DrawTiled(pCanvas, m_SkinPart_ButtonDown, ivec2(0, 0), pElement->GetSize());
	else
		pSkin->DrawTiled(pCanvas, m_SkinPart_ButtonUp, ivec2(0, 0), pElement->GetSize());

	// Draw text
	const CFont &Font = pSkin->GetFont(FNT_DEFAULT);
	const ivec2 &Size = pButton->GetSize();
	const CString &Text = pButton->GetText();

	ivec2 TextPosition(Size.x / 2 - Font.GetTextWidth(Text) / 2, Size.y / 2 - Font.GetCharHeight() / 2);

	if (Data)
		pCanvas->DrawText(Font, TextPosition + ivec2(1, 1), Text);
	else
		pCanvas->DrawText(Font, TextPosition, Text);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CButtonLook_Toggle::Create(const CSkin *pSkin)
{
	static TScopePtr<CButtonLook_Toggle> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("ToggleButton");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Container.GetValue("ButtonUp", ButtonUpRect);
		Container.GetValue("ButtonDown", ButtonDownRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CButtonLook_Toggle);
		Look->m_SkinPart_ButtonUp = CSkinPart(ButtonUpRect, BorderSize);
		Look->m_SkinPart_ButtonDown = CSkinPart(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButtonLook_Toggle::Draw(CCanvas *pCanvas, CSkin *pSkin, CElement *pElement, uint32 Data)
{
	CButton *pButton = (CButton*)pElement;

	if (Data)
		pSkin->DrawTiled(pCanvas, m_SkinPart_ButtonDown, ivec2(0, 0), pElement->GetSize());
	else
		pSkin->DrawTiled(pCanvas, m_SkinPart_ButtonUp, ivec2(0, 0), pElement->GetSize());

	// Draw text
	const CFont &Font = pSkin->GetFont(FNT_DEFAULT);
	const ivec2 &Size = pButton->GetSize();
	const CString &Text = pButton->GetText();

	ivec2 TextPosition(24, Size.y / 2 - Font.GetCharHeight() / 2);

	pCanvas->DrawText(Font, TextPosition + ivec2(0, 1), Text);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CButtonLook_Tab::Create(const CSkin *pSkin)
{
	static TScopePtr<CButtonLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("TabButton");

		ivec4 ActiveRect;
		ivec4 InactiveRect;
		ivec2 BorderSize;

		Container.GetValue("Active", ActiveRect);
		Container.GetValue("Inactive", InactiveRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CButtonLook_Standard);
		Look->m_SkinPart_ButtonUp = CSkinPart(InactiveRect, BorderSize);
		Look->m_SkinPart_ButtonDown = CSkinPart(ActiveRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButtonLook_Tab::Draw(CCanvas *pCanvas, CSkin *pSkin, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		pSkin->DrawTiledH(pCanvas, m_SkinPart_ButtonDown, Position, Size.x);
	else
		pSkin->DrawTiledH(pCanvas, m_SkinPart_ButtonUp, Position, Size.x);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CButton::CButton(EType Type)
{
	m_Type = Type;
	m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::Initialize()
{
	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	int Type = -1;

	p.GetValue("Text", m_Text);
	p.GetValue("Type", Type);

	if (Type >= 0 && Type < MAX_TYPES)
	{
		m_Type = EType(Type);
		CreateLook();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::Draw()
{
	m_pLook->Draw(m_pCanvas, m_pSkin, this, m_bDown);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseClick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CButton::OnMouseClick(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		if (m_Type == TYPE_STANDARD && !m_bDown)
		{
			m_bDown = true;
		}
		else if (m_Type == TYPE_TOGGLE)
		{
			m_bDown = !m_bDown;
			Signal_OnClick( CButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
		else if (m_Type == TYPE_TAB && !m_bDown)
		{
			m_bDown = true;
			Signal_OnClick( CButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseRelease
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CButton::OnMouseRelease(const NInputKit::CMouseController &, int Button)
{
	if (Button == NInputKit::MB_LEFT && m_bDown)
	{
		if (m_Type == TYPE_STANDARD)
		{
			m_bDown = false;
			Signal_OnClick( CButtonEvent_Click(m_This.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::OnMouseLeave(const NInputKit::CMouseController &)
{
	if (m_bDown && m_Type == TYPE_STANDARD)
		m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CButton::CreateLook()
{
	if (m_Type == TYPE_STANDARD)
		m_pLook = CButtonLook_Standard::Create(m_pSkin);
	else if (m_Type == TYPE_TOGGLE)
		m_pLook = CButtonLook_Toggle::Create(m_pSkin);
	else if (m_Type == TYPE_TAB)
		m_pLook = CButtonLook_Tab::Create(m_pSkin);
	else
		m_pLook = 0x0;
}
