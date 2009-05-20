// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/scoped_ptr.h>
#include "guirenderadapter.h"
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
	static TScopedPtr<CButtonLook_Standard> Look;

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
		Look->m_ButtonUpImage = CSkin::CImage(ButtonUpRect, BorderSize);
		Look->m_ButtonDownImage = CSkin::CImage(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButtonLook_Standard::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		m_ButtonDownImage.DrawTiled(pRenderAdapter, Position, Size);
	else
		m_ButtonUpImage.DrawTiled(pRenderAdapter, Position, Size);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CButtonLook_Toggle::Create(const CSkin *pSkin)
{
	static TScopedPtr<CButtonLook_Standard> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("ToggleButton");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Container.GetValue("ButtonUp", ButtonUpRect);
		Container.GetValue("ButtonDown", ButtonDownRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CButtonLook_Standard);
		Look->m_ButtonUpImage = CSkin::CImage(ButtonUpRect, BorderSize);
		Look->m_ButtonDownImage = CSkin::CImage(ButtonDownRect, BorderSize);
	}

	return Look.GetPtr();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CButtonLook_Tab::Create(const CSkin *pSkin)
{
	static TScopedPtr<CButtonLook_Standard> Look;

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
		Look->m_ButtonUpImage = CSkin::CImage(InactiveRect, BorderSize);
		Look->m_ButtonDownImage = CSkin::CImage(ActiveRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButtonLook_Tab::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		m_ButtonDownImage.DrawTiledH(pRenderAdapter, Position, Size.x);
	else
		m_ButtonUpImage.DrawTiledH(pRenderAdapter, Position, Size.x);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	N/A
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CButton::CButton()
{
	m_Type = TYPE_STANDARD;
	m_bDown = false;
	m_ClickTextOffset = ivec2(1, 1);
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
	m_pLook->Draw(m_pRenderAdapter, ivec2(0, 0), m_Size, m_bDown);

	// Draw text
	const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	ivec2 TextPosition(m_Size.x / 2 - Font.GetTextWidth(m_Text) / 2, m_Size.y / 2 - Font.GetCharHeight() / 2);

	if (m_bDown)
		m_pRenderAdapter->DrawText(Font, TextPosition + m_ClickTextOffset, m_Text);
	else
		m_pRenderAdapter->DrawText(Font, TextPosition, m_Text);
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
			Signal_OnClick( CButtonEvent_Click(m_WeakThis.Lock(), m_bDown) );
		}
		else if (m_Type == TYPE_TAB && !m_bDown)
		{
			m_bDown = true;
			Signal_OnClick( CButtonEvent_Click(m_WeakThis.Lock(), m_bDown) );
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
			Signal_OnClick( CButtonEvent_Click(m_WeakThis.Lock(), m_bDown) );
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
