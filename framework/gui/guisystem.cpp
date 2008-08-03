// ----------------------------------------------------------------
// File: guisystem.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/timer.h>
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
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CGuiSystem::~CGuiSystem()
{
	m_RootElement.Reset();

	Disable();
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CGuiSystem::Initialize(CGuiSkin *pSkin, CGuiRenderAdapter *pRenderAdapter, const ivec2 &GuiSize)
{
	if (!pSkin->IsLoaded())
		return false;

	m_pSkin = pSkin;
	m_pRenderAdapter = pRenderAdapter;
	m_MousePosition = m_MouseController.GetCursorPosition();

	m_RootElement.Reset(new CGuiElement);
	m_RootElement->Initialize(pSkin);
	m_RootElement->SetGuiSystem(this);
	m_RootElement->SetSize(GuiSize);

	Enable();

	return true;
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
		NInputKit::AddController(&m_MouseController);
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
		NInputKit::RemoveController(&m_MouseController);
	}
}

// ----------------------------------------------------------------
// Name:		AddElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::AddElement(const CGuiElementSPtr &Element)
{
	m_RootElement->AddElement(Element);
}

// ----------------------------------------------------------------
// Name:		RemoveElement
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiSystem::RemoveElement(const CGuiElementSPtr &Element)
{
	m_RootElement->RemoveElement(Element);
}

// ----------------------------------------------------------------
// Name:		MakeElementOnTop
// Description: None
// ----------------------------------------------------------------
bool NFramework::CGuiSystem::MakeElementOnTop(const CGuiElementSPtr &Element, CGuiElement *pRootElement)
{
	if (pRootElement == 0x0)
		pRootElement = m_RootElement.Get();

	TArray<CGuiElementSPtr>& rChildElements = pRootElement->GetElements();
	int Size = rChildElements.GetSize();

	for (int i = 0; i < Size; i++)
	{
		if (rChildElements[i] == Element || MakeElementOnTop(Element, rChildElements[i].Get()))
		{
			if (Size > 1)
			{
				CGuiElementSPtr Temp = rChildElements[Size-1];
				rChildElements[Size-1] = rChildElements[i];
				rChildElements[i] = Temp;
			}

			return true;
		}
	}

	return false;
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
	CScopeTimer t("CGuiSystem");

	if (!m_Enabled)
		return;

	m_MouseDelta.x = m_MouseController.GetMovementX();
	m_MouseDelta.y = m_MouseController.GetMovementY();

	if (m_LockedElement.Expired())
		UpdateElement(m_RootElement);
	else
		UpdateLockedElement();

	m_MousePosition += m_MouseDelta;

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
	CGuiElementSPtr PrevFocusedElement = m_FocusedElement.Lock();

	if (PrevFocusedElement && CurFocusedElement != m_FocusedElement && PrevFocusedElement->IsHot())
	{
		PrevFocusedElement->m_Hot = false;
		PrevFocusedElement->OnMouseLeave();
		//PrevFocusedElement->PostEvent(EVENT_MOUSE_LEAVE);
	}

	if (CurFocusedElement)
	{
		if (!CurFocusedElement->IsHot())
		{
			CurFocusedElement->m_Hot = true;
			CurFocusedElement->OnMouseEnter();
			//CurFocusedElement->PostEvent(EVENT_MOUSE_ENTER);
		}

		// Mouse Down
		{
			if (m_MouseController.IsAnyButtonPressed())
				MakeElementOnTop(CurFocusedElement);

			if (m_MouseController.IsButtonPressed(NInputKit::MB_LEFT))
				CurFocusedElement->OnMouseDown(m_MousePosition, 0);
			else if (m_MouseController.IsButtonPressed(NInputKit::MB_RIGHT))
				CurFocusedElement->OnMouseDown(m_MousePosition, 1);
		}

		// Mouse Up
		if (m_MouseController.IsButtonReleased(NInputKit::MB_LEFT))
			CurFocusedElement->OnMouseUp(m_MousePosition, 0);
		else if (m_MouseController.IsButtonReleased(NInputKit::MB_RIGHT))
			CurFocusedElement->OnMouseUp(m_MousePosition, 1);

		// Mouse Move
		if (CurFocusedElement->m_Hot && (m_MouseDelta.x != 0 || m_MouseDelta.y != 0))
			CurFocusedElement->OnMouseMove(m_MouseDelta, m_MousePosition);
	}

	if (CurFocusedElement)
		m_FocusedElement = CurFocusedElement;
	else
		m_FocusedElement.Reset();

	return true;
}

// ----------------------------------------------------------------
// Name:		UpdateLockedElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::UpdateLockedElement()
{
	if (m_MouseController.HasMoved())
	{
		if (m_LockedElement)
			m_LockedElement.Lock()->OnMouseMove(m_MouseDelta, m_MousePosition);
	}

	// Mouse Up
	if (m_MouseController.IsButtonReleased(NInputKit::MB_LEFT))
		m_LockedElement.Lock()->OnMouseUp(m_MousePosition, 0);
	else if (m_MouseController.IsButtonReleased(NInputKit::MB_RIGHT))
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

	m_pRenderAdapter->Reset();
	m_pRenderAdapter->SetTexture(m_pSkin->GetTexture());

	/*
	for (int i = 0; i < m_Elements.GetSize(); i++)
		if (m_Elements[i]->m_Visible)
			m_Elements[i]->DrawHierarchy(*m_pSkin);
	*/
	m_RootElement->DrawHierarchy(m_pSkin);

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
		m_MouseCursorImage.Draw(m_pRenderAdapter, m_MousePosition);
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
