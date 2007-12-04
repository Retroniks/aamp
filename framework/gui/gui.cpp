// ----------------------------------------------------------------
// File: gui.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputkit.h>
#include <framework/graphics/graphics.h>
#include "skin.h"
#include "gui.h"
#include "components.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGUI::CComponent::CComponent()
{
	m_pParent = 0x0;
	m_pComponent = 0x0;
	m_Visible = true;
	m_Hot = false;
	m_ID = -1;
	m_pGUI = 0x0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGUI::CComponent::~CComponent()
{
	m_ChildComponenets.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		AddComponent
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::AddComponent(CComponent *pComponent)
{
	Assert(m_pGUI != 0x0);

	pComponent->m_pGUI = m_pGUI;
	pComponent->m_pParent = this;
	pComponent->Prepare(*m_pGUI->GetSkin());
	m_ChildComponenets.InsertLast(pComponent);
}

// ----------------------------------------------------------------
// Name:		GetFocusedComponent
// Description: None
// ----------------------------------------------------------------
CGUI::CComponent* CGUI::CComponent::GetFocusedComponent(const ivec2 &MousePosition, ivec2 ScreenPosition)
{
	if (!IsPointInside(MousePosition - ScreenPosition))
		return 0x0;

	for (int i = 0; i < m_ChildComponenets.GetLength(); i++)
	{
		CComponent *pComponent = m_ChildComponenets[i]->GetFocusedComponent(MousePosition, ScreenPosition + m_Position);

		if (pComponent)
			return pComponent;
	}

    return this;	
}

// ----------------------------------------------------------------
// Name:		PostEvent
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::PostEvent(int Event, int32 Param)
{
	if (m_pGUI && m_pGUI->m_pEventCallback)
		m_pGUI->m_pEventCallback->OnEvent(m_ID, Event, Param);
}

// ----------------------------------------------------------------
// Name:		DrawHierarchy
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::DrawHierarchy(const CSkin &Skin, ivec2 ScreenPosition)
{
	if (!m_Visible)
		return;

	NGraphics::PushTransform();
	NGraphics::Translate(ScreenPosition);

	Draw(Skin);

	NGraphics::PopTransform();

	for (int i = 0; i < m_ChildComponenets.GetLength(); i++)
		m_ChildComponenets[i]->DrawHierarchy(Skin, ScreenPosition + m_Position);
}

// ----------------------------------------------------------------
// Name:		DrawTextHierarchy
// Description: None
// ----------------------------------------------------------------
void CGUI::CComponent::DrawTextHierarchy(const CSkin &Skin, ivec2 ScreenPosition)
{
	if (!m_Visible)
		return;

	NGraphics::PushTransform();
	NGraphics::Translate(ScreenPosition);

	DrawText(Skin);

	NGraphics::PopTransform();

	for (int i = 0; i < m_ChildComponenets.GetLength(); i++)
		m_ChildComponenets[i]->DrawTextHierarchy(Skin, ScreenPosition + m_Position);
}





// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGUI::CGUI()
{
	m_Flags = 0;
	m_pEventCallback = 0x0;
	m_pLockedComponent = 0x0;
	m_pFocusedComponent = 0x0;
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
	m_MousePosition = ivec2(NGraphics::GetContext()->GetWidth() / 2, NGraphics::GetContext()->GetHeight() / 2);

	return true;
}

// ----------------------------------------------------------------
// Name:		AddComponenet
// Description: None
// ----------------------------------------------------------------
void CGUI::AddComponenet(CGUI::CComponent *pComponent)
{
	pComponent->SetGUI(this);
	pComponent->Prepare(*m_pSkin);
	m_Components.InsertLast(pComponent);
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
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CGUI::Update()
{
//	m_MouseDelta.x = CInputKit::GetInstance().GetMouse().GetMovementX();
//	m_MouseDelta.y = CInputKit::GetInstance().GetMouse().GetMovementY();

	if (!m_pLockedComponent)
	{
		for (int i = m_Components.GetLength() - 1; i >= 0; i--)
			if (UpdateComponent(m_Components[i]))
				break;
	}
	else
		UpdateLockedComponent();

	if (!(m_Flags & FLAG_LOCK_MOUSE_X))
		m_MousePosition.x += m_MouseDelta.x;
	if (!(m_Flags & FLAG_LOCK_MOUSE_Y))
		m_MousePosition.y += m_MouseDelta.y;
}

// ----------------------------------------------------------------
// Name:		UpdateComponent
// Description: None
// ----------------------------------------------------------------
bool CGUI::UpdateComponent(CGUI::CComponent *pComponent)
{
	if (!pComponent->IsVisible())
		return false;

	CGUI::CComponent *pFocusedComponent = pComponent->GetFocusedComponent(m_MousePosition);

	if (pFocusedComponent == 0x0)
	{
		m_pFocusedComponent = 0x0;
		return false;
	}

	if (m_pFocusedComponent && pFocusedComponent != m_pFocusedComponent && m_pFocusedComponent->IsHot())
	{
		m_pFocusedComponent->m_Hot = false;
		m_pFocusedComponent->OnMouseLeave();
		m_pFocusedComponent->PostEvent(EVENT_MOUSE_LEAVE);
	}

	if (pFocusedComponent)
	{
		if (!pFocusedComponent->IsHot())
		{
			pFocusedComponent->m_Hot = true;
			pFocusedComponent->OnMouseEnter();
			pFocusedComponent->PostEvent(EVENT_MOUSE_ENTER);
		}

		/*
		const CInputKit::CMouse &Mouse = CInputKit::GetInstance().GetMouse();

		// Mouse Down
		if (Mouse.IsButtonPressed(MB_LEFT))
			pFocusedComponent->OnMouseDown(m_MousePosition, 0);
		else if (Mouse.IsButtonPressed(MB_RIGHT))
			pFocusedComponent->OnMouseDown(m_MousePosition, 1);

		// Mouse Up
		if (Mouse.IsButtonReleased(MB_LEFT))
			pFocusedComponent->OnMouseUp(m_MousePosition, 0);
		else if (Mouse.IsButtonReleased(MB_RIGHT))
			pFocusedComponent->OnMouseUp(m_MousePosition, 1);

		// Mouse Move
		if (pFocusedComponent->m_Hot && (m_MouseDelta.x != 0 || m_MouseDelta.y != 0))
			pFocusedComponent->OnMouseMove(m_MouseDelta, m_MousePosition);
			*/
	}

	m_pFocusedComponent = pFocusedComponent;

	return true;
}

// ----------------------------------------------------------------
// Name:		UpdateLockedComponent
// Description: None
// ----------------------------------------------------------------
void CGUI::UpdateLockedComponent()
{
	/*
	if (CInputKit::GetInstance().GetMouse().HasMoved())
		m_pLockedComponent->OnMouseMove(m_MouseDelta, m_MousePosition);

	// Mouse Up
	if (CInputKit::GetInstance().GetMouse().IsButtonReleased(MB_LEFT))
		m_pLockedComponent->OnMouseUp(m_MousePosition, 0);
	else if (CInputKit::GetInstance().GetMouse().IsButtonReleased(MB_RIGHT))
		m_pLockedComponent->OnMouseUp(m_MousePosition, 1);
	*/
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGUI::Draw()
{
	NGraphics::SetColor(255, 255, 255);

	m_pSkin->PerpareToDraw();

	for (int i = 0; i < m_Components.GetLength(); i++)
		if (m_Components[i]->m_Visible)
			m_Components[i]->DrawHierarchy(*m_pSkin);

	m_pSkin->PerpareToPrint();
	NGraphics::SetColor(0, 0, 0);

	for (int i = 0; i < m_Components.GetLength(); i++)
		if (m_Components[i]->m_Visible)
			m_Components[i]->DrawTextHierarchy(*m_pSkin);

	NGraphics::SetColor(255, 255, 255);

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

// ----------------------------------------------------------------
// Name:		SpawnMessageBox
// Description: None
// ----------------------------------------------------------------
void CGUI::SpawnMessageBox(const char *pText, const char *pCaption)
{
	int w = 300;
	int h = 100;
	int x = (NGraphics::GetContext()->GetWidth() - w) / 2;
	int y = (NGraphics::GetContext()->GetHeight() - h) / 2;

	CWindow *pWindow = new CWindow(pCaption, x, y, w, h);
	CButton *pOK = new CButton("Cancel", w - 65, h - 30, 50);
	CButton *pCancel = new CButton("OK", w - 120, h - 30, 50);
	CLabel *pLabel = new CLabel(pText, 20, 25);

	AddComponenet(pWindow);
	pWindow->AddComponent(pOK);
	pWindow->AddComponent(pCancel);
	pWindow->AddComponent(pLabel);
}
