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

FW_RTC_REGISTER(CButton);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CStandardButtonLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CStandardButtonLook> Look;

	if (!Look)
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("Button");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Container.GetValue("ButtonUp", ButtonUpRect);
		Container.GetValue("ButtonDown", ButtonDownRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CStandardButtonLook);
		Look->m_ButtonUpImage = CSkin::CImage(ButtonUpRect, BorderSize);
		Look->m_ButtonDownImage = CSkin::CImage(ButtonDownRect, BorderSize);
	}

	return Look.Get();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CStandardButtonLook::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		m_ButtonDownImage.DrawTiled(pRenderAdapter, Position, Size);
	else
		m_ButtonUpImage.DrawTiled(pRenderAdapter, Position, Size);
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CToggleButtonLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CStandardButtonLook> Look;

	if (!Look)
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("ToggleButton");

		ivec4 ButtonUpRect;
		ivec4 ButtonDownRect;
		ivec2 BorderSize;

		Container.GetValue("ButtonUp", ButtonUpRect);
		Container.GetValue("ButtonDown", ButtonDownRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CStandardButtonLook);
		Look->m_ButtonUpImage = CSkin::CImage(ButtonUpRect, BorderSize);
		Look->m_ButtonDownImage = CSkin::CImage(ButtonDownRect, BorderSize);
	}

	return Look.Get();
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CTabButtonLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CStandardButtonLook> Look;

	if (!Look)
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("TabButton");

		ivec4 ActiveRect;
		ivec4 InactiveRect;
		ivec2 BorderSize;

		Container.GetValue("Active", ActiveRect);
		Container.GetValue("Inactive", InactiveRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CStandardButtonLook);
		Look->m_ButtonUpImage = CSkin::CImage(InactiveRect, BorderSize);
		Look->m_ButtonDownImage = CSkin::CImage(ActiveRect, BorderSize);
	}

	return Look.Get();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CTabButtonLook::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		m_ButtonDownImage.DrawTiledH(pRenderAdapter, Position, Size.x);
	else
		m_ButtonUpImage.DrawTiledH(pRenderAdapter, Position, Size.x);
}

//////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	None
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CButton::CButton()
{
	m_Type = TYPE_STANDARD;
	m_bDown = false;
	m_ClickTextOffset = ivec2(1, 1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::Initialize()
{
	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: None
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
// Description: None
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
// Function:	OnMouseDown
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CButton::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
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
			OnClickSignal( CButtonEvent(m_WeakThis.Lock(), m_bDown) );
		}
		else if (m_Type == TYPE_TAB && !m_bDown)
		{
			m_bDown = true;
			OnClickSignal( CButtonEvent(m_WeakThis.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseUp
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CButton::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	if (Button == NInputKit::MB_LEFT && m_bDown)
	{
		if (m_Type == TYPE_STANDARD)
		{
			m_bDown = false;
			OnClickSignal( CButtonEvent(m_WeakThis.Lock(), m_bDown) );
		}
	}

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseEnter
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnMouseLeave
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CButton::OnMouseLeave(const NInputKit::CMouseController &)
{
	if (m_bDown && m_Type == TYPE_STANDARD)
		m_bDown = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CButton::CreateLook()
{
	if (m_Type == TYPE_STANDARD)
		m_pLook = CStandardButtonLook::Create(m_pSkin);
	else if (m_Type == TYPE_TOGGLE)
		m_pLook = CToggleButtonLook::Create(m_pSkin);
	else if (m_Type == TYPE_TAB)
		m_pLook = CTabButtonLook::Create(m_pSkin);
	else
		m_pLook = 0x0;
}
