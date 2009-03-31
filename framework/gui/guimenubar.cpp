// ----------------------------------------------------------------
// File: guimenubar.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/rtc.h>
#include <framework/base/basicfunctors.h>
#include "guirenderadapter.h"
#include "guimenubar.h"

using namespace NFramework;
using namespace NGui;

FW_RTC_REGISTER(CMenuBar);

// ----------------------------------------------------------------
// Function:	CMenuBar
// Description: None
// ----------------------------------------------------------------
NFramework::NGui::CMenuBar::CMenuBar()
{
	m_SelectedMenu = -1;
}

// ----------------------------------------------------------------
// Function:	~CMenuBar
// Description: None
// ----------------------------------------------------------------
NFramework::NGui::CMenuBar::~CMenuBar()
{
	TDeleteFunctor<CMenu*> DeleteFunctor;
	m_Menus.ApplyFunctor(DeleteFunctor);
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: None
// ----------------------------------------------------------------
void CMenuBar::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("MenuBar");

	ivec4 Coords;
	ivec2 BorderSize;

	Container.GetValue("Coords", Coords);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CSkin::CImage(Coords, BorderSize);
	m_Size.y = m_Image.GetHeight();
}

// ----------------------------------------------------------------
// Function:	SetProperties
// Description: None
// ----------------------------------------------------------------
void CMenuBar::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);
	m_Size.y = m_Image.GetHeight();
}

// ----------------------------------------------------------------
// Function:	Draw
// Description: None
// ----------------------------------------------------------------
void CMenuBar::Draw()
{
	const bool bHot = IsHot();
	const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	m_Image.DrawTiledH(m_pRenderAdapter, ivec2(0, 0), m_Size.x);

	ivec2 TextOffset(m_Margin.x, m_Margin.y + 4);

	for (int i = 0; i < m_Menus.GetSize(); i++)
	{
		const CMenu *pMenu = m_Menus[i];
		const CString &Caption = pMenu->GetCaption();

		if (bHot && m_SelectedMenu == i)
			m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));
		else
			m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));

		m_pRenderAdapter->DrawText(Font, m_Position + TextOffset, Caption);
	}

	m_pRenderAdapter->SetAdditiveColor(ivec4(0, 0, 0, 0));
}

// ----------------------------------------------------------------
// Function:	OnMouseMove
// Description: None
// ----------------------------------------------------------------
bool NFramework::NGui::CMenuBar::OnMouseMove(const NInputKit::CMouseController &Mouse)
{
	ivec2 MousePosition = GetRelativePosition(Mouse.GetCursorPosition());

	m_SelectedMenu = 0;

	return true;
}

// ----------------------------------------------------------------
// Function:	AddMenu
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CMenuBar::AddMenu(CMenu *pMenu)
{
	m_Menus.PushBack(pMenu);
}
