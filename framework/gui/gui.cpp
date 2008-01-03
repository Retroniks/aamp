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
CGui::CComponent::CComponent()
{
	m_ID = -1;
	m_pGUI = 0x0;
	m_Hot = false;
	m_Visible = true;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGui::CComponent::~CComponent()
{
}

// ----------------------------------------------------------------
// Name:		AddComponent
// Description: None
// ----------------------------------------------------------------
void CGui::CComponent::AddComponent(const CSharedComponentPtr &Component)
{
	if (m_pGUI && Component)
	{
		Component->m_pGUI = m_pGUI;
		Component->m_Parent = m_WeakThis;
		Component->Initialize(*m_pGUI->GetSkin());
		m_ChildComponenets.InsertLast(Component);
	}
}

// ----------------------------------------------------------------
// Name:		GetFocusedComponent
// Description: None
// ----------------------------------------------------------------
CGui::CSharedComponentPtr CGui::CComponent::GetFocusedComponent(const ivec2 &MousePosition, ivec2 ScreenPosition)
{
	if (!IsPointInside(MousePosition - ScreenPosition))
		return CSharedComponentPtr();

	for (int i = 0; i < m_ChildComponenets.GetLength(); i++)
	{
		CSharedComponentPtr Component = m_ChildComponenets[i]->GetFocusedComponent(MousePosition, ScreenPosition + m_Position);

		if (Component)
			return Component;
	}

	if (m_WeakThis.Expired())
		return CSharedComponentPtr();

    return m_WeakThis.Lock();
}

// ----------------------------------------------------------------
// Name:		PostEvent
// Description: None
// ----------------------------------------------------------------
void CGui::CComponent::PostEvent(int Event, int32 Param)
{
	if (m_pGUI && m_pGUI->m_pEventCallback)
		m_pGUI->m_pEventCallback->OnEvent(m_ID, Event, Param);
}

// ----------------------------------------------------------------
// Name:		DrawHierarchy
// Description: None
// ----------------------------------------------------------------
void CGui::CComponent::DrawHierarchy(const CSkin &Skin, ivec2 ScreenPosition)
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
void CGui::CComponent::DrawTextHierarchy(const CSkin &Skin, ivec2 ScreenPosition)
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
CGui::CGui()
{
	m_Flags = 0;
	m_pSkin = 0x0;
	m_pEventCallback = 0x0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGui::~CGui()
{
	Finalize();
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CGui::Initialize(CSkin &rSkin)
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
void NFramework::CGui::Finalize()
{
	Disable();
}

// ----------------------------------------------------------------
// Name:		Enable
// Description: None
// ----------------------------------------------------------------
void NFramework::CGui::Enable()
{
	m_Enabled = true;

	NInputKit::AddController(&m_Mouse);
}

// ----------------------------------------------------------------
// Name:		Disable
// Description: None
// ----------------------------------------------------------------
void NFramework::CGui::Disable()
{
	m_Enabled = false;

	NInputKit::RemoveController(&m_Mouse);
}

// ----------------------------------------------------------------
// Name:		AddComponenet
// Description: None
// ----------------------------------------------------------------
void CGui::AddComponenet(const CSharedComponentPtr &Component)
{
	if (m_pSkin && Component)
	{
		Component->SetOwner(this);
		Component->Initialize(*m_pSkin);
		m_Components.InsertLast(Component);
	}
}

// ----------------------------------------------------------------
// Name:		LockComponent
// Description: None
// ----------------------------------------------------------------
void CGui::LockComponent(const CSharedComponentPtr &Component)
{
	m_LockedComponent = Component;
}

// ----------------------------------------------------------------
// Name:		UnlockComponent
// Description: None
// ----------------------------------------------------------------
void CGui::UnlockComponent()
{
	m_LockedComponent.Reset();
}

// ----------------------------------------------------------------
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CGui::Update()
{
	if (!m_Enabled)
		return;

	m_MouseDelta.x = m_Mouse.GetMovementX();
	m_MouseDelta.y = m_Mouse.GetMovementY();

	if (m_LockedComponent.Expired())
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
bool CGui::UpdateComponent(const CSharedComponentPtr &Component)
{
	if (!Component->IsVisible())
		return false;

	CWeakComponentPtr FocusedComponent = Component->GetFocusedComponent(m_MousePosition);

	if (FocusedComponent.Expired())
	{
		m_FocusedComponent.Reset();
		return false;
	}

	if (m_FocusedComponent && FocusedComponent != m_FocusedComponent && m_FocusedComponent->IsHot())
	{
		m_FocusedComponent->m_Hot = false;
		m_FocusedComponent->OnMouseLeave();
		m_FocusedComponent->PostEvent(EVENT_MOUSE_LEAVE);
	}

	if (!FocusedComponent)
	{
		if (!FocusedComponent->IsHot())
		{
			FocusedComponent->m_Hot = true;
			FocusedComponent->OnMouseEnter();
			FocusedComponent->PostEvent(EVENT_MOUSE_ENTER);
		}

		// Mouse Down
		if (m_Mouse.IsButtonPressed(NInputKit::MB_LEFT))
			FocusedComponent->OnMouseDown(m_MousePosition, 0);
		else if (m_Mouse.IsButtonPressed(NInputKit::MB_RIGHT))
			FocusedComponent->OnMouseDown(m_MousePosition, 1);

		// Mouse Up
		if (m_Mouse.IsButtonReleased(NInputKit::MB_LEFT))
			FocusedComponent->OnMouseUp(m_MousePosition, 0);
		else if (m_Mouse.IsButtonReleased(NInputKit::MB_RIGHT))
			FocusedComponent->OnMouseUp(m_MousePosition, 1);

		// Mouse Move
		if (FocusedComponent->m_Hot && (m_MouseDelta.x != 0 || m_MouseDelta.y != 0))
			FocusedComponent->OnMouseMove(m_MouseDelta, m_MousePosition);
	}

	m_FocusedComponent = FocusedComponent;

	return true;
}

// ----------------------------------------------------------------
// Name:		UpdateLockedComponent
// Description: None
// ----------------------------------------------------------------
void CGui::UpdateLockedComponent()
{
	if (m_Mouse.HasMoved())
	{
		if (m_LockedComponent)
			m_LockedComponent->OnMouseMove(m_MouseDelta, m_MousePosition);
	}

	// Mouse Up
	if (m_Mouse.IsButtonReleased(NInputKit::MB_LEFT))
		m_LockedComponent->OnMouseUp(m_MousePosition, 0);
	else if (m_Mouse.IsButtonReleased(NInputKit::MB_RIGHT))
		m_LockedComponent->OnMouseUp(m_MousePosition, 1);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGui::Draw()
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
//		m_pSkin->DrawComponent(m_pMouseCursor, 0, m_MousePosition);
	}
}

// ----------------------------------------------------------------
// Name:		IsPointInside
// Description: None
// ----------------------------------------------------------------
bool CGui::CComponent::IsPointInside(const ivec2 &p) const
{
	return	p.x >= m_Position.x && p.x < m_Position.x + m_Size.x &&
			p.y >= m_Position.y && p.y < m_Position.y + m_Size.y;
}

// ----------------------------------------------------------------
// Name:		SpawnMessageBox
// Description: None
// ----------------------------------------------------------------
void CGui::SpawnMessageBox(const char *pText, const char *pCaption)
{
	int w = 300;
	int h = 100;
	int x = (NGraphics::GetContext()->GetWidth() - w) / 2;
	int y = (NGraphics::GetContext()->GetHeight() - h) / 2;

	CSharedComponentPtr Window(new CWindow(pCaption, x, y, w, h));
	CSharedComponentPtr OkButton(new CButton("Cancel", w - 65, h - 30, 50));
	CSharedComponentPtr CancelButton(new CButton("OK", w - 120, h - 30, 50));
	CSharedComponentPtr TextLabel(new CLabel(pText, 20, 25));

	AddComponenet(Window);
	Window->AddComponent(OkButton);
	Window->AddComponent(CancelButton);
	Window->AddComponent(TextLabel);
}

// ----------------------------------------------------------------
// Name:		SetFlag
// Description: None
// ----------------------------------------------------------------
void NFramework::CGui::SetFlag(int Flag, bool On)
{
	if (On)
		m_Flags |= Flag;
	else
		m_Flags &= ~Flag;
}
