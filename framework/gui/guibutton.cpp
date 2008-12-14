// ----------------------------------------------------------------
// File: guibutton.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/scoped_ptr.h>
#include <framework/base/classfactory.h>
#include "guirenderadapter.h"
#include "guibutton.h"

using namespace NFramework;
using namespace NGui;

REGISTER_CLASS(CButton);

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CElementLook* CStandardButtonLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CStandardButtonLook> Look = 0x0;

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

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CStandardButtonLook::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		m_ButtonDownImage.DrawTiled(pRenderAdapter, Position, Size);
	else
		m_ButtonUpImage.DrawTiled(pRenderAdapter, Position, Size);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CElementLook* CToggleButtonLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CStandardButtonLook> Look = 0x0;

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

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CElementLook* CTabButtonLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CStandardButtonLook> Look = 0x0;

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

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CTabButtonLook::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	if (Data)
		m_ButtonDownImage.DrawTiledH(pRenderAdapter, Position, Size.x);
	else
		m_ButtonUpImage.DrawTiledH(pRenderAdapter, Position, Size.x);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CButton::CButton()
{
	m_Type = TYPE_STANDARD;
	m_DownFlag = false;
	m_ClickTextOffset = ivec2(1, 1);
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void CButton::Initialize()
{
	CreateLook();
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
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

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CButton::Draw()
{
	m_pLook->Draw(m_pRenderAdapter, ivec2(0, 0), m_Size, m_DownFlag);

	// Draw text
	const CBitmapFont &Font = m_pSkin->GetFont("Regular");

	int tx = m_Size.x / 2 - Font.GetStringWidth(m_Text) / 2;
	int ty = m_Size.y / 2 - Font.GetCharHeight() / 2;

	if (m_DownFlag)
		m_pRenderAdapter->DrawText(Font, tx+m_ClickTextOffset.x, ty+m_ClickTextOffset.y, m_Text);
	else
		m_pRenderAdapter->DrawText(Font, tx, ty, m_Text);
}

// ----------------------------------------------------------------
// Name:		OnMouseDown
// Description: None
// ----------------------------------------------------------------
bool CButton::OnMouseDown(const NInputKit::CMouseController &Mouse, int Button)
{
	if (Button == NInputKit::MB_LEFT)
	{
		if (m_Type == TYPE_STANDARD && !m_DownFlag)
		{
			m_DownFlag = true;
		}
		else if (m_Type == TYPE_TOGGLE)
		{
			m_DownFlag = !m_DownFlag;
			ClickSignal( CButtonEvent(m_WeakThis.Lock(), m_DownFlag) );
		}
		else if (m_Type == TYPE_TAB && !m_DownFlag)
		{
			m_DownFlag = true;
			ClickSignal( CButtonEvent(m_WeakThis.Lock(), m_DownFlag) );
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseUp
// Description: None
// ----------------------------------------------------------------
bool CButton::OnMouseUp(const NInputKit::CMouseController &, int Button)
{
	if (Button == NInputKit::MB_LEFT && m_DownFlag)
	{
		if (m_Type == TYPE_STANDARD)
		{
			m_DownFlag = false;
			ClickSignal( CButtonEvent(m_WeakThis.Lock(), m_DownFlag) );
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		OnMouseEnter
// Description: None
// ----------------------------------------------------------------
void CButton::OnMouseEnter(const NInputKit::CMouseController &)
{
}

// ----------------------------------------------------------------
// Name:		OnMouseLeave
// Description: None
// ----------------------------------------------------------------
void CButton::OnMouseLeave(const NInputKit::CMouseController &)
{
	if (m_DownFlag && m_Type == TYPE_STANDARD)
		m_DownFlag = false;
}

// ----------------------------------------------------------------
// Name:		CreateLook
// Description: None
// ----------------------------------------------------------------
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
