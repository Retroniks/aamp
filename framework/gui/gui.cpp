// ----------------------------------------------------------------
// File: gui.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputkit.h>
#include <framework/opengl/opengl.h>
#include "skin.h"
#include "gui.h"
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		PostEvent
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::PostEvent(int Event, int32 Param)
{
	if (m_pGUI && m_pGUI->m_pEventCallback)
		m_pGUI->m_pEventCallback->OnGotEvent(m_ID, Event, Param);
}

// ----------------------------------------------------------------
// Name:		DrawHierarchy
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::DrawHierarchy(const CSkin &Skin)
{
	if (!m_Visible)
		return;

	Draw(Skin);

	for (int i = 0; i < m_SubComponenets.GetLength(); i++)
		m_SubComponenets[i]->Draw(Skin);
}

// ----------------------------------------------------------------
// Name:		DrawTextHierarchy
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::DrawTextHierarchy(const CSkin &Skin)
{
	if (!m_Visible)
		return;

	DrawText(Skin);

	for (int i = 0; i < m_SubComponenets.GetLength(); i++)
		m_SubComponenets[i]->DrawText(Skin);
}

// ----------------------------------------------------------------
// Name:		DrawSubComponents
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::DrawSubComponents(const CSkin &Skin)
{
	for (int i = 0; i < m_SubComponenets.GetLength(); i++)
		m_SubComponenets[i]->Draw(Skin);
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGUI::CGUI()
{
	m_Flags = 0;
	m_MousePosition = ivec2(NOpenGL::GetScreenWidth() / 2, NOpenGL::GetScreenHeight() / 2);
	m_pEventCallback = 0x0;
	m_pLockedComponent = 0x0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGUI::~CGUI()
{
	m_Components.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CGUI::Initialize(CSkin &rSkin)
{
	if (!rSkin.IsLoaded())
		return false;

	m_pSkin = &rSkin;
	m_pMouseCursor = m_pSkin->GetComponent("mousecursor");

	return true;
}

// ----------------------------------------------------------------
// Name:		AddComponenet
// Description: None
// ----------------------------------------------------------------
void CGUI::AddComponenet(CGUI::CComponent *pComponent)
{
	m_Components.InsertLast(pComponent);

	pComponent->SetGUI(this);
	pComponent->Prepare();
}

// ----------------------------------------------------------------
// Name:		LockComponent
// Description: None
// ----------------------------------------------------------------
void CGUI::LockComponent(CGUI::CComponent *pComponent)
{
	if (!pComponent)
		m_pLockedComponent = 0x0;
	else if (pComponent->IsHot())
		m_pLockedComponent = pComponent;
}

// ----------------------------------------------------------------
// Name:		AddWindow
// Description: None
// ----------------------------------------------------------------
CWindow* CGUI::AddWindow(const int8 *pText, int x, int y, int w, int h)
{
	CWindow *pWindow = new CWindow(pText, x, y, w, h);

	m_Components.InsertLast(pWindow);

	pWindow->SetGUI(this);
	pWindow->Prepare();

	return pWindow;
}

// ----------------------------------------------------------------
// Name:		AddButton
// Description: None
// ----------------------------------------------------------------
CButton* CGUI::AddButton(const int8 *pText, int x, int y, int w)
{
	CButton *pButton = new CButton(pText, x, y, w);

	m_Components.InsertLast(pButton);

	pButton->SetGUI(this);
	pButton->Prepare();

	return pButton;
}

// ----------------------------------------------------------------
// Name:		AddSwitchButton
// Description: None
// ----------------------------------------------------------------
CSwitchButton* CGUI::AddSwitchButton(const int8 *pText, int x, int y, int w)
{
	CSwitchButton *pButton = new CSwitchButton(pText, x, y, w);

	m_Components.InsertLast(pButton);

	pButton->SetGUI(this);
	pButton->Prepare();

	return pButton;
}

// ----------------------------------------------------------------
// Name:		AddArrowButton
// Description: None
// ----------------------------------------------------------------
CArrowButton* CGUI::AddArrowButton(int x, int y)
{
	CArrowButton *pButton = new CArrowButton(x, y);

	m_Components.InsertLast(pButton);

	pButton->SetGUI(this);
	pButton->Prepare();

	return pButton;
}

// ----------------------------------------------------------------
// Name:		AddListView
// Description: None
// ----------------------------------------------------------------
CListView* CGUI::AddListView(int x, int y, int w, int h)
{
	CListView *pListView = new CListView(x, y, w, h);

	m_Components.InsertLast(pListView);

	pListView->SetGUI(this);
	pListView->Prepare();

	return pListView;
}

// ----------------------------------------------------------------
// Name:		AddVScrollBar
// Description: None
// ----------------------------------------------------------------
CVScrollBar* CGUI::AddVScrollBar(int x, int y, int h)
{
	CVScrollBar *pScroll = new CVScrollBar(x, y, h);

	m_Components.InsertLast(pScroll);

	pScroll->SetGUI(this);
	pScroll->Prepare();

	return pScroll;
}

// ----------------------------------------------------------------
// Name:		AddHScrollBar
// Description: None
// ----------------------------------------------------------------
CHScrollBar* CGUI::AddHScrollBar(int x, int y, int w)
{
	CHScrollBar *pScroll = new CHScrollBar(x, y, w);

	m_Components.InsertLast(pScroll);

	pScroll->SetGUI(this);
	pScroll->Prepare();

	return pScroll;
}

// ----------------------------------------------------------------
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CGUI::Update()
{
	// Mouse
	if (!(m_Flags & FLAG_LOCK_MOUSE_X))
		m_MousePosition.x += CInputKit::GetInstance().GetMouse().GetMovementX();

	if (!(m_Flags & FLAG_LOCK_MOUSE_Y))
		m_MousePosition.y += CInputKit::GetInstance().GetMouse().GetMovementY();

	m_MousePosition.x = Clamp(m_MousePosition.x, 0, NOpenGL::GetScreenWidth());
	m_MousePosition.y = Clamp(m_MousePosition.y, 0, NOpenGL::GetScreenHeight());


	if (!m_pLockedComponent)
	{
		for (int i = 0; i < m_Components.GetLength(); i++)
			UpdateComponent(m_Components[i]);
	}
	else
		UpdateLockedComponent();

	m_OldMousePosition = m_MousePosition;
}

// ----------------------------------------------------------------
// Name:		UpdateComponent
// Description: None
// ----------------------------------------------------------------
void CGUI::UpdateComponent(CGUI::CComponent *pComponent)
{
	if (!pComponent->IsVisible())
		return;

	if (pComponent->IsPointInside(m_MousePosition))
	{
		if (!pComponent->IsHot())
		{
			pComponent->m_Hot = true;
			pComponent->OnMouseEnter();
			pComponent->PostEvent(EVENT_MOUSE_ENTER);
		}

		// Mouse Down
		if (CInputKit::GetInstance().GetMouse().IsButtonPressed(EMouseButton_Left))
			pComponent->OnMouseDown(m_MousePosition, 0);
		else if (CInputKit::GetInstance().GetMouse().IsButtonPressed(EMouseButton_Right))
			pComponent->OnMouseDown(m_MousePosition, 1);

		// Mouse Up
		if (CInputKit::GetInstance().GetMouse().IsButtonReleased(EMouseButton_Left))
			pComponent->OnMouseUp(m_MousePosition, 0);
		else if (CInputKit::GetInstance().GetMouse().IsButtonReleased(EMouseButton_Right))
			pComponent->OnMouseUp(m_MousePosition, 1);
	}
	else
	{
		if (pComponent->IsHot())
		{
			pComponent->m_Hot = false;
			pComponent->OnMouseLeave();
			pComponent->PostEvent(EVENT_MOUSE_LEAVE);
		}
	}

	if (pComponent->m_Hot && CInputKit::GetInstance().GetMouse().HasMoved())
		pComponent->OnMouseMove(m_MousePosition);
}

// ----------------------------------------------------------------
// Name:		UpdateLockedComponent
// Description: None
// ----------------------------------------------------------------
void CGUI::UpdateLockedComponent()
{
	if (CInputKit::GetInstance().GetMouse().HasMoved())
		m_pLockedComponent->OnMouseMove(m_MousePosition);

	// Mouse Up
	if (CInputKit::GetInstance().GetMouse().IsButtonReleased(EMouseButton_Left))
		m_pLockedComponent->OnMouseUp(m_MousePosition, 0);
	else if (CInputKit::GetInstance().GetMouse().IsButtonReleased(EMouseButton_Right))
		m_pLockedComponent->OnMouseUp(m_MousePosition, 1);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGUI::Draw()
{
	NOpenGL::SetColor(255, 255, 255);

	m_pSkin->PerpareToDraw();

	for (int i = 0; i < m_Components.GetLength(); i++)
		if (m_Components[i]->m_Visible)
			m_Components[i]->DrawHierarchy(*m_pSkin);

	m_pSkin->PerpareToPrint();
	NOpenGL::SetColor(0, 0, 0);

	for (int i = 0; i < m_Components.GetLength(); i++)
		if (m_Components[i]->m_Visible)
			m_Components[i]->DrawTextHierarchy(*m_pSkin);

	NOpenGL::SetColor(255, 255, 255);

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
	{
		m_pSkin->PerpareToDraw();
		m_pSkin->DrawComponent(m_pMouseCursor, 0, m_MousePosition);
	}
}

// ----------------------------------------------------------------
// Name:		IsPointInside
// Description: None
// ----------------------------------------------------------------
bool CGUI::CComponent::IsPointInside(const ivec2 &p) const
{
	return	p.x >= m_Position.x && p.x < m_Position.x + m_Size.x &&
			p.y >= m_Position.y && p.y < m_Position.y + m_Size.y;
}
