// ----------------------------------------------------------------
// File: guisystem.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/timer.h>
#include <framework/input/inputkit.h>
#include "guirenderadapter.h"
#include "guidraganddrop.h"
#include "guisystem.h"
#include "guiskin.h"

using namespace NFramework;
using namespace NGui;

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CGuiSystem::CGuiSystem()
{
	m_Flags = 0;
	m_pSkin = 0x0;
	m_bEnabled = false;
	m_pRenderAdapter = 0x0;
}

// ----------------------------------------------------------------
// Function:	None
// Description: None
// ----------------------------------------------------------------
CGuiSystem::~CGuiSystem()
{
	m_RootElement.Reset();

	Disable();
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: None
// ----------------------------------------------------------------
bool CGuiSystem::Initialize(CSkin *pSkin, CRenderAdapter *pRenderAdapter, const ivec2 &GuiSize)
{
	if (!pSkin->IsLoaded())
		return false;

	m_pSkin = pSkin;
	m_pRenderAdapter = pRenderAdapter;
	m_MousePosition = m_MouseController.GetCursorPosition();

	m_RootElement.Reset(new CElement);
	m_RootElement->Initialize();
	m_RootElement->SetGuiSystem(this);
	m_RootElement->SetSize(GuiSize);
	m_RootElement->m_WeakThis = m_RootElement;

	// Initialize controllers
	m_MouseController.SetButtonEvents(true);
	m_KeyboardController.SetKeyRepeat(true);
	m_KeyboardController.SetKeyEvents(true);
	m_KeyboardController.SetCharEvents(true);

	Enable();

	return true;
}

// ----------------------------------------------------------------
// Function:	Enable
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::Enable()
{
	if (!m_bEnabled)
	{
		m_bEnabled = true;
		NInputKit::AddController(&m_MouseController);
		NInputKit::AddController(&m_KeyboardController);
	}
}

// ----------------------------------------------------------------
// Function:	Disable
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::Disable()
{
	if (m_bEnabled)
	{
		m_bEnabled = false;
		NInputKit::RemoveController(&m_MouseController);
		NInputKit::RemoveController(&m_KeyboardController);
	}
}

// ----------------------------------------------------------------
// Function:	AddElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::AddElement(const CElementSPtr &Element)
{
	m_RootElement->AddElement(Element);
}

// ----------------------------------------------------------------
// Function:	RemoveElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::RemoveElement(const CElementSPtr &Element)
{
	m_RootElement->RemoveElement(Element);
}

// ----------------------------------------------------------------
// Function:	MakeElementOnTop
// Description: None
// ----------------------------------------------------------------
bool CGuiSystem::MakeElementOnTop(const CElementSPtr &Element, CElement *pRootElement)
{
	if (Element->CheckFlag(CElement::FLAG_ALWAYS_ON_BOTTOM))
		return false;

	if (pRootElement == 0x0)
		pRootElement = m_RootElement.Get();

	TArray<CElementSPtr>& rChildElements = pRootElement->GetElements();
	int Size = rChildElements.GetSize();

	for (int i = 0; i < Size; i++)
	{
		if (rChildElements[i] == Element || MakeElementOnTop(Element, rChildElements[i].Get()))
		{
			if (rChildElements[i]->CheckFlag(CElement::FLAG_ALWAYS_ON_BOTTOM))
				return false;

			CElementSPtr Temp = rChildElements[i];
			rChildElements.PushBack(Temp);
			rChildElements.RemoveAt(i);

			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	LockElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::LockElement(const CElementSPtr &Element)
{
	m_LockedElement = Element;
}

// ----------------------------------------------------------------
// Function:	UnlockElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::UnlockElement()
{
	m_LockedElement.Reset();
}

// ----------------------------------------------------------------
// Function:	Update
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::Update(const CStepInfo &)
{
	FW_SCOPE(CGuiSystem::Update);

	if (!m_bEnabled)
		return;

	m_MouseDelta = m_MouseController.GetMovement();

	if (m_LockedElement.Expired())
		UpdateAllElements();
	else
		UpdateLockedElement();

	HandleDragAndDrop();

	m_MousePosition += m_MouseDelta;

	Draw();
}

// ----------------------------------------------------------------
// Function:	UpdateAllElements
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::UpdateAllElements()
{
	CElementSPtr CurHotElement = m_RootElement->GetFocusedElement(m_MousePosition);
	CElementSPtr PrevHotElement = m_HotElement.Lock();

	if (CurHotElement != PrevHotElement)
	{
		m_HotElement = CurHotElement;

		if (PrevHotElement)
			PrevHotElement->OnMouseLeave(m_MouseController);
		if (CurHotElement)
			CurHotElement->OnMouseEnter(m_MouseController);
	}

	if (CurHotElement)
	{
		// Handle Mouse Input
		{
			if (m_MouseController.IsAnyButtonPressed())
				MakeElementOnTop(CurHotElement);

			NInputKit::CMouseController::SEvent Event;

			while (m_MouseController.GetEvent(Event))
			{
				if (Event.m_Flags & NInputKit::FLAG_PRESSED)
				{
					if (CurHotElement != m_FocusElement)
						SetFocusElement(CurHotElement);

					HandleMouseDown(CurHotElement, Event.m_Key);
				}
				if (Event.m_Flags & NInputKit::FLAG_RELEASED)
					HandleMouseUp(CurHotElement, Event.m_Key);
				if (Event.m_Key == NInputKit::MB_WHEEL)
					HandleMouseWheel(CurHotElement, Event.m_Value);
			}

			if (m_MouseDelta.x != 0 || m_MouseDelta.y != 0)
				HandleMouseMove(CurHotElement);
		}

		// Handle keyboard input
		if (m_FocusElement)
		{
			NInputKit::CKeyboardController::SEvent Event;

			while (m_KeyboardController.GetEvent(Event))
				m_FocusElement.Lock()->OnKeyEvent(Event);
		}
	}
}

// ----------------------------------------------------------------
// Function:	UpdateLockedElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::UpdateLockedElement()
{
	if (m_MouseController.HasMoved())
	{
		if (m_LockedElement)
			m_LockedElement.Lock()->OnMouseMove(m_MouseController);
	}

	// Mouse Up
	if (m_MouseController.IsButtonReleased(NInputKit::MB_LEFT))
		m_LockedElement.Lock()->OnMouseUp(m_MouseController, 0);
	else if (m_MouseController.IsButtonReleased(NInputKit::MB_RIGHT))
		m_LockedElement.Lock()->OnMouseUp(m_MouseController, 1);
}

// ----------------------------------------------------------------
// Function:	HandleMouseMove
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::HandleMouseMove(const CElementSPtr &Element)
{
	if (Element->OnMouseMove(m_MouseController) == false)
	{
		CElementSPtr Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseMove(Parent);
	}
}

// ----------------------------------------------------------------
// Function:	HandleMouseDown
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::HandleMouseDown(const CElementSPtr &Element, int Button)
{
	if (Element->OnMouseDown(m_MouseController, Button) == false)
	{
		CElementSPtr Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseDown(Parent, Button);
	}

	Element->OnClickSignal(CGuiEvent(Element));
}

// ----------------------------------------------------------------
// Function:	HandleMouseUp
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::HandleMouseUp(const CElementSPtr &Element, int Button)
{
	if (Element->OnMouseUp(m_MouseController, Button) == false)
	{
		CElementSPtr Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseUp(Parent, Button);
	}
}

// ----------------------------------------------------------------
// Function:	HandleMouseWheel
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::HandleMouseWheel(const CElementSPtr &Element, int Value)
{
	if (Element->OnMouseWheel(m_MousePosition, Value) == false)
	{
		CElementSPtr Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseWheel(Parent, Value);
	}
}

// ----------------------------------------------------------------
// Function:	HandleDragAndDrop
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::HandleDragAndDrop()
{
	if (m_DragAndDrop)
	{
		m_pRenderAdapter->SetTranslation(ivec2(0, 0));
		m_DragAndDrop->Draw(m_pRenderAdapter, m_pSkin, m_MousePosition - m_DragAndDropDrawOffset);

		if (m_MouseController.IsButtonReleased(NInputKit::MB_LEFT))
		{
			if (m_HotElement)
				m_HotElement.Lock()->OnDragAndDrop(m_DragAndDrop);

			m_DragAndDrop.Reset();
		}
	}
}

// ----------------------------------------------------------------
// Function:	SetFocusElement
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::SetFocusElement(const CElementSPtr &Element)
{
	if (m_FocusElement)
		m_FocusElement.Lock()->OnLostFocus();

	m_FocusElement = Element;

	if (m_FocusElement)
		m_FocusElement.Lock()->OnGotFocus();
}

// ----------------------------------------------------------------
// Function:	Draw
// Description: None
// ----------------------------------------------------------------
void CGuiSystem::Draw()
{
	FW_SCOPE(CGuiSystem::Draw);

	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	m_pRenderAdapter->Reset();
	m_pRenderAdapter->SetTexture(m_pSkin->GetTexture());

	m_RootElement->DrawHierarchy();

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
		m_MouseCursorImage.Draw(m_pRenderAdapter, m_MousePosition);
}

// ----------------------------------------------------------------
// Function:	IsPointInside
// Description: None
// ----------------------------------------------------------------
bool CElement::IsPointInside(const ivec2 &p) const
{
	return	p.x >= m_Position.x && p.x < m_Position.x + m_Size.x &&
			p.y >= m_Position.y && p.y < m_Position.y + m_Size.y;
}
