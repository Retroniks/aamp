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

	m_MousePosition = m_MouseController.GetCursorPosition();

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
// Name:		SpawnDialog
// Description: None
// ----------------------------------------------------------------
void NFramework::CGuiSystem::SpawnDialog(const CPropertyContainer &Container, CGuiElement *pRootElement)
{
	CString Class;

	if (Container.GetValue("Class", Class))
	{
		void* pClass = CClassFactory::Create(Class);

		if (pClass)
		{
			CGuiElementSPtr Element((CGuiElement*)pClass);
			Element->SetProperties(Container);

			if (pRootElement)
				pRootElement->AddElement(Element);
			else
				AddElement(Element);

			// Recursively
			CPropertyContainer::CConstContainerIterator ContainerIt = Container.GetContainerIterator();

			while (ContainerIt.IsValid())
			{
				SpawnDialog(**ContainerIt, Element.Get());
				++ContainerIt;
			}
		}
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

	m_MouseDelta.x = m_MouseController.GetMovementX();
	m_MouseDelta.y = m_MouseController.GetMovementY();

	if (m_LockedElement.Expired())
	{
		for (int i = m_Elements.GetSize() - 1; i >= 0; i--)
			if (UpdateElement(m_Elements[i]))
				break;
	}
	else
		UpdateLockedElement();

	m_MousePosition += m_MouseDelta;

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
		if (m_MouseController.IsButtonPressed(NInputKit::MB_LEFT))
			CurFocusedElement->OnMouseDown(m_MousePosition, 0);
		else if (m_MouseController.IsButtonPressed(NInputKit::MB_RIGHT))
			CurFocusedElement->OnMouseDown(m_MousePosition, 1);

		// Mouse Up
		if (m_MouseController.IsButtonReleased(NInputKit::MB_LEFT))
			CurFocusedElement->OnMouseUp(m_MousePosition, 0);
		else if (m_MouseController.IsButtonReleased(NInputKit::MB_RIGHT))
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

	for (int i = 0; i < m_Elements.GetSize(); i++)
		if (m_Elements[i]->m_Visible)
			m_Elements[i]->DrawHierarchy(*m_pSkin);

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
