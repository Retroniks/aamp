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
	m_pSkin = 0x0;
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
	Finalize();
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

	Enable();

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGUI::Finalize()
{
	Disable();
	m_Components.DeleteAndClear();
}

// ----------------------------------------------------------------
// Name:		Enable
// Description: None
// ----------------------------------------------------------------
void NFramework::CGUI::Enable()
{
	m_Enabled = true;

	NInputKit::AddController(&m_Mouse);
}

// ----------------------------------------------------------------
// Name:		Disable
// Description: None
// ----------------------------------------------------------------
void NFramework::CGUI::Disable()
{
	m_Enabled = false;

	NInputKit::RemoveController(&m_Mouse);
}

// ----------------------------------------------------------------
// Name:		AddComponenet
// Description: None
// ----------------------------------------------------------------
void CGUI::AddComponenet(CGUI::CComponent *pComponent)
{
	if (m_pSkin)
	{
		pComponent->SetOwner(this);
		pComponent->Prepare(*m_pSkin);
		m_Components.InsertLast(pComponent);
	}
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
	if (!m_Enabled)
		return;

	m_MouseDelta.x = m_Mouse.GetMovementX();
	m_MouseDelta.y = m_Mouse.GetMovementY();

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

		// Mouse Down
		if (m_Mouse.IsButtonPressed(NInputKit::MB_LEFT))
			pFocusedComponent->OnMouseDown(m_MousePosition, 0);
		else if (m_Mouse.IsButtonPressed(NInputKit::MB_RIGHT))
			pFocusedComponent->OnMouseDown(m_MousePosition, 1);

		// Mouse Up
		if (m_Mouse.IsButtonReleased(NInputKit::MB_LEFT))
			pFocusedComponent->OnMouseUp(m_MousePosition, 0);
		else if (m_Mouse.IsButtonReleased(NInputKit::MB_RIGHT))
			pFocusedComponent->OnMouseUp(m_MousePosition, 1);

		// Mouse Move
		if (pFocusedComponent->m_Hot && (m_MouseDelta.x != 0 || m_MouseDelta.y != 0))
			pFocusedComponent->OnMouseMove(m_MouseDelta, m_MousePosition);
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
	if (m_Mouse.HasMoved())
		m_pLockedComponent->OnMouseMove(m_MouseDelta, m_MousePosition);

	// Mouse Up
	if (m_Mouse.IsButtonReleased(NInputKit::MB_LEFT))
		m_pLockedComponent->OnMouseUp(m_MousePosition, 0);
	else if (m_Mouse.IsButtonReleased(NInputKit::MB_RIGHT))
		m_pLockedComponent->OnMouseUp(m_MousePosition, 1);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGUI::Draw()
{
	if (!m_Enabled || m_pSkin == 0x0)
		return;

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

// ----------------------------------------------------------------
// Name:		SetFlag
// Description: None
// ----------------------------------------------------------------
void NFramework::CGUI::SetFlag(int Flag, bool On)
{
	if (On)
		m_Flags |= Flag;
	else
		m_Flags &= ~Flag;
}
