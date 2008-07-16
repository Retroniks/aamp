// ----------------------------------------------------------------
// File: guisystem.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputkit.h>
#include "guirenderadapter.h"
#include "guisystem.h"
#include "components.h"
#include "guiskin.h"

using namespace NFramework;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiSystem::CGuiSystem()
{
	m_Flags = 0;
	m_pSkin = 0x0;
	m_Enabled = false;
	m_pRenderAdapter = 0x0;
	m_pEventCallback = 0x0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiSystem::~CGuiSystem()
{
	Finalize();
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CGuiSystem::Initialize(CGuiSkin &rSkin, CGuiRenderAdapter &rRenderAdapter)
{
	if (!rSkin.IsLoaded())
		return false;

	m_pSkin = &rSkin;
	m_pRenderAdapter = &rRenderAdapter;
	m_pRenderAdapter->SetSkin(m_pSkin);

	m_MousePosition = ivec2(NGraphics::GetContext().GetWidth() / 2, NGraphics::GetContext().GetHeight() / 2);

	Enable();

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiSystem::Finalize()
{
	Disable();
}

// ----------------------------------------------------------------
// Name:		Enable
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiSystem::Enable()
{
	if (!m_Enabled)
	{
		m_Enabled = true;
		NInputKit::AddController(&m_Mouse);
	}
}

// ----------------------------------------------------------------
// Name:		Disable
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiSystem::Disable()
{
	if (m_Enabled)
	{
		m_Enabled = false;
		NInputKit::RemoveController(&m_Mouse);
	}
}

// ----------------------------------------------------------------
// Name:		AddElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::AddElement(const CGuiElementSPtr &Element)
{
	if (m_pSkin && Element)
	{
		Element->m_WeakThis = Element;
		Element->SetGuiSystem(this);
		Element->Initialize(*m_pSkin);
		m_Elements.InsertLast(Element);
	}
}

// ----------------------------------------------------------------
// Name:		LockElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::LockElement(const CGuiElementSPtr &Element)
{
	m_LockedElement = Element;
}

// ----------------------------------------------------------------
// Name:		UnlockElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::UnlockElement()
{
	m_LockedElement.Reset();
}

// ----------------------------------------------------------------
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::Update(float dt)
{
	if (!m_Enabled)
		return;

	m_MouseDelta.x = m_Mouse.GetMovementX();
	m_MouseDelta.y = m_Mouse.GetMovementY();

	if (m_LockedElement.Expired())
	{
		for (int i = m_Elements.GetSize() - 1; i >= 0; i--)
			if (UpdateElement(m_Elements[i]))
				break;
	}
	else
		UpdateLockedElement();

	if (!(m_Flags & FLAG_LOCK_MOUSE_X))
		m_MousePosition.x += m_MouseDelta.x;
	if (!(m_Flags & FLAG_LOCK_MOUSE_Y))
		m_MousePosition.y += m_MouseDelta.y;

	// Draw
	Draw();
}

// ----------------------------------------------------------------
// Name:		UpdateElement
// Description: None
// ----------------------------------------------------------------
bool CGuiSystem::UpdateElement(const CGuiElementSPtr &Element)
{
	if (!Element->IsVisible())
		return false;

	CGuiElementSPtr CurFocusedElement = Element->GetFocusedElement(m_MousePosition);

	if (!CurFocusedElement)
	{
		m_FocusedElement.Reset();
		return false;
	}

	CGuiElementSPtr PrevFocusedElement = m_FocusedElement.Lock();

	if (PrevFocusedElement && CurFocusedElement != m_FocusedElement && PrevFocusedElement->IsHot())
	{
		PrevFocusedElement->m_Hot = false;
		PrevFocusedElement->OnMouseLeave();
		PrevFocusedElement->PostEvent(EVENT_MOUSE_LEAVE);
	}

	if (CurFocusedElement)
	{
		if (!CurFocusedElement->IsHot())
		{
			CurFocusedElement->m_Hot = true;
			CurFocusedElement->OnMouseEnter();
			CurFocusedElement->PostEvent(EVENT_MOUSE_ENTER);
		}

		// Mouse Down
		if (m_Mouse.IsButtonPressed(NInputKit::MB_LEFT))
			CurFocusedElement->OnMouseDown(m_MousePosition, 0);
		else if (m_Mouse.IsButtonPressed(NInputKit::MB_RIGHT))
			CurFocusedElement->OnMouseDown(m_MousePosition, 1);

		// Mouse Up
		if (m_Mouse.IsButtonReleased(NInputKit::MB_LEFT))
			CurFocusedElement->OnMouseUp(m_MousePosition, 0);
		else if (m_Mouse.IsButtonReleased(NInputKit::MB_RIGHT))
			CurFocusedElement->OnMouseUp(m_MousePosition, 1);

		// Mouse Move
		if (CurFocusedElement->m_Hot && (m_MouseDelta.x != 0 || m_MouseDelta.y != 0))
			CurFocusedElement->OnMouseMove(m_MouseDelta, m_MousePosition);
	}

	m_FocusedElement = CurFocusedElement;

	return true;
}

// ----------------------------------------------------------------
// Name:		UpdateLockedElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::UpdateLockedElement()
{
	if (m_Mouse.HasMoved())
	{
		if (m_LockedElement)
			m_LockedElement.Lock()->OnMouseMove(m_MouseDelta, m_MousePosition);
	}

	// Mouse Up
	if (m_Mouse.IsButtonReleased(NInputKit::MB_LEFT))
		m_LockedElement.Lock()->OnMouseUp(m_MousePosition, 0);
	else if (m_Mouse.IsButtonReleased(NInputKit::MB_RIGHT))
		m_LockedElement.Lock()->OnMouseUp(m_MousePosition, 1);
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::Draw()
{
	if (!m_Enabled || m_pSkin == 0x0)
		return;

	m_pRenderAdapter->ResetColorModulation();
	m_pSkin->PerpareToDraw();

	for (int i = 0; i < m_Elements.GetSize(); i++)
		if (m_Elements[i]->m_Visible)
			m_Elements[i]->DrawHierarchy(*m_pSkin);

	m_pSkin->PerpareToPrint();
	m_pRenderAdapter->SetColorModulation(0.0f, 0.0f, 0.0f);

	for (int i = 0; i < m_Elements.GetSize(); i++)
		if (m_Elements[i]->m_Visible)
			m_Elements[i]->DrawTextHierarchy(*m_pSkin);

	m_pRenderAdapter->ResetColorModulation();

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
	{
		m_pSkin->PerpareToDraw();
		m_pSkin->DrawMouseCursor(m_MousePosition);
	}
}

// ----------------------------------------------------------------
// Name:		IsPointInside
// Description: None
// ----------------------------------------------------------------
bool CGuiElement::IsPointInside(const ivec2 &p) const
{
	return	p.x >= m_Position.x && p.x < m_Position.x + m_Size.x &&
			p.y >= m_Position.y && p.y < m_Position.y + m_Size.y;
}

// ----------------------------------------------------------------
// Name:		SpawnMessageBox
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::SpawnMessageBox(const char *pText, const char *pCaption)
{
	int w = 300;
	int h = 100;
	int x = (NGraphics::GetContext().GetWidth() - w) / 2;
	int y = (NGraphics::GetContext().GetHeight() - h) / 2;

	CGuiElementSPtr Window(new CWindow(pCaption, x, y, w, h));
	CGuiElementSPtr OkButton(new CButton("Cancel", w - 65, h - 30, 50));
	CGuiElementSPtr CancelButton(new CButton("OK", w - 120, h - 30, 50));
	CGuiElementSPtr TextLabel(new CLabel(pText, 20, 25));

	AddElement(Window);
	Window->AddElement(OkButton);
	Window->AddElement(CancelButton);
	Window->AddElement(TextLabel);
}

// ----------------------------------------------------------------
// Name:		SetFlag
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiSystem::SetFlag(int Flag, bool On)
{
	if (On)
		m_Flags |= Flag;
	else
		m_Flags &= ~Flag;
}
