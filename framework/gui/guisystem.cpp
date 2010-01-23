// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guisystem.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/timer.h>
#include <framework/base/stepinfo.h>
#include <framework/input/inputkit.h>
#include <framework/render/canvas.h>
#include "guisystem.h"
#include "guiskin.h"

using namespace NFramework;


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_System
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_System::CGTK_System()
{
	m_Flags = 0;
	m_bEnabled = false;
	m_DblClickSpeed = 0.25f;
	m_DblClickTimer = 0.0f;
	m_pCanvas = 0x0;
	m_pSkin = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CGTK_System
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_System::~CGTK_System()
{
	m_RootElement.Reset();

	Disable();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_System::Initialize(CRenderDevice *pRenderDevice, CCanvas *pCanvas, const ivec2 &GuiSize)
{
	m_pCanvas = pCanvas;
	m_MousePosition = m_MouseController.GetCursorPosition();

	m_RootElement.Reset(new CGTK_Element);
	m_RootElement->Initialize();
	m_RootElement->SetGuiSystem(this);
	m_RootElement->SetSize(GuiSize);
	m_RootElement->m_This = m_RootElement;

	// Initialize controllers
	m_MouseController.SetButtonEvents(true);
	m_KeyboardController.SetKeyRepeat(true);
	m_KeyboardController.SetKeyEvents(true);
	m_KeyboardController.SetCharEvents(true);

	Enable();

	// Resize signal
	pRenderDevice->Signal_OnResize.Connect(F_MEMBERFUNCTOR1(OnResize, CRenderDevice*));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Enable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::Enable()
{
	if (!m_bEnabled)
	{
		m_bEnabled = true;
		NInputKit::AddController(&m_MouseController);
		NInputKit::AddController(&m_KeyboardController);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Disable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::Disable()
{
	if (m_bEnabled)
	{
		m_bEnabled = false;
		NInputKit::RemoveController(&m_MouseController);
		NInputKit::RemoveController(&m_KeyboardController);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::AddElement(const CGTK_ElementSP &Element)
{
	m_RootElement->AddElement(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::RemoveElement(const CGTK_ElementSP &Element)
{
	m_RootElement->RemoveElement(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MakeElementOnTop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_System::MakeElementOnTop(const CGTK_ElementSP &Element, CGTK_Element *pRootElement)
{
	if (Element->IsFlagSet(CGTK_Element::FLAG_ALWAYS_ON_BOTTOM))
		return false;

	if (pRootElement == 0x0)
		pRootElement = m_RootElement.GetPtr();

	TArray<CGTK_ElementSP>& rChildElements = pRootElement->GetElements();
	int Size = rChildElements.GetSize();

	for (int i = 0; i < Size; i++)
	{
		if (rChildElements[i] == Element || MakeElementOnTop(Element, rChildElements[i].GetPtr()))
		{
			if (rChildElements[i]->IsFlagSet(CGTK_Element::FLAG_ALWAYS_ON_BOTTOM))
				return false;

			CGTK_ElementSP Temp = rChildElements[i];
			rChildElements.PushBack(Temp);
			rChildElements.RemoveAt(i);

			return true;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LockElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::LockElement(const CGTK_ElementSP &Element)
{
	m_LockedElement = Element;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UnlockElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::UnlockElement()
{
	m_LockedElement.Reset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::Update(const CStepInfo &StepInfo)
{
	F_SCOPE(CGTK_System::Update);

	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	m_MouseDelta = m_MouseController.GetMovement();
	m_DblClickTimer += StepInfo.GetDeltaTime();

	if (m_LockedElement.Expired())
		UpdateAllElements();
	else
		UpdateLockedElement();

	HandleDragAndDrop();

	m_MousePosition += m_MouseDelta;

	Draw();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateAllElements
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::UpdateAllElements()
{
	CGTK_ElementSP CurHotElement = m_RootElement->GetFocusedElement(m_MousePosition);
	CGTK_ElementSP PrevHotElement = m_HotElement.Lock();

	if (CurHotElement != PrevHotElement)
	{
		m_HotElement = CurHotElement;

		if (PrevHotElement.IsValidPtr())
			PrevHotElement->OnMouseLeave(m_MouseController);
		if (CurHotElement.IsValidPtr())
			CurHotElement->OnMouseEnter(m_MouseController);
	}

	if (CurHotElement.IsValidPtr())
	{
		// Handle Mouse Input
		{
			if (m_MouseController.IsAnyButtonPressed())
				MakeElementOnTop(CurHotElement);

			CMouse::SEvent Event;

			while (m_MouseController.GetEvent(Event))
			{
				if (Event.m_Flags & INPUTFLAG_PRESSED)
				{
					if (CurHotElement != m_FocusElement)
						SetFocusElement(CurHotElement);

					HandleMouseDown(CurHotElement, Event.m_Key);
				}
				if (Event.m_Flags & INPUTFLAG_RELEASED)
					HandleMouseUp(CurHotElement, Event.m_Key);
				if (Event.m_Key == MOUSEBUTTON_WHEEL)
					HandleMouseWheel(CurHotElement, Event.m_Value);
			}

			if (m_MouseDelta.x != 0 || m_MouseDelta.y != 0)
				HandleMouseMove(CurHotElement);
		}

		// Handle keyboard input
		if (m_FocusElement.IsValidPtr())
		{
			CKeyboard::SEvent Event;

			while (m_KeyboardController.GetEvent(Event))
				m_FocusElement.Lock()->OnKeyEvent(Event);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateLockedElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::UpdateLockedElement()
{
	if (m_MouseController.HasMoved())
	{
		if (m_LockedElement.IsValidPtr())
			m_LockedElement.Lock()->OnMouseMove(m_MouseController);
	}

	// Mouse Up
	if (m_MouseController.IsButtonReleased(MOUSEBUTTON_LEFT))
		m_LockedElement.Lock()->OnMouseRelease(m_MouseController, 0);
	else if (m_MouseController.IsButtonReleased(MOUSEBUTTON_RIGHT))
		m_LockedElement.Lock()->OnMouseRelease(m_MouseController, 1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::HandleMouseMove(const CGTK_ElementSP &Element)
{
	if (Element->OnMouseMove(m_MouseController) == false)
	{
		CGTK_ElementSP Parent = Element->m_Parent.Lock();
		if (Parent.IsValidPtr())
			HandleMouseMove(Parent);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseDown
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::HandleMouseDown(const CGTK_ElementSP &Element, int Button)
{
	bool bHandled = false;
	bool bDoubleClick = m_DblClickTimer >= 0.0f && m_DblClickTimer < m_DblClickSpeed;

	if (bDoubleClick)
		bHandled = Element->OnMouseDblClick(m_MouseController, Button);
	else
		bHandled = Element->OnMouseClick(m_MouseController, Button);

	if (!bHandled)
	{
		CGTK_ElementSP Parent = Element->m_Parent.Lock();
		if (Parent.IsValidPtr())
			HandleMouseDown(Parent, Button);
	}

	// Issue signal
//	Element->OnClickSignal(CGuiEvent(Element));

	// Reset double-click timer
	m_DblClickTimer = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseUp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::HandleMouseUp(const CGTK_ElementSP &Element, int Button)
{
	if (Element->OnMouseRelease(m_MouseController, Button) == false)
	{
		CGTK_ElementSP Parent = Element->m_Parent.Lock();
		if (Parent.IsValidPtr())
			HandleMouseUp(Parent, Button);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::HandleMouseWheel(const CGTK_ElementSP &Element, int Value)
{
	if (Element->OnMouseWheel(m_MousePosition, Value) == false)
	{
		CGTK_ElementSP Parent = Element->m_Parent.Lock();
		if (Parent.IsValidPtr())
			HandleMouseWheel(Parent, Value);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleDragAndDrop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::HandleDragAndDrop()
{
	if (m_DragAndDrop.IsValidPtr())
	{
		m_pCanvas->SetTranslation(ivec2(0, 0));
		m_DragAndDrop->Draw(m_pCanvas, m_pSkin, m_MousePosition - m_DragAndDropDrawOffset);

		if (m_MouseController.IsButtonReleased(MOUSEBUTTON_LEFT))
		{
			if (m_HotElement.IsValidPtr())
				m_HotElement.Lock()->OnDragAndDrop(m_DragAndDrop);

			m_DragAndDrop.Reset();
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFocusElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::SetFocusElement(const CGTK_ElementSP &Element)
{
	if (m_FocusElement.IsValidPtr())
		m_FocusElement.Lock()->OnLostFocus();

	m_FocusElement = Element;

	if (m_FocusElement.IsValidPtr())
		m_FocusElement.Lock()->OnGotFocus();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::Draw()
{
	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	m_pCanvas->Reset();

	m_RootElement->DrawHierarchy();

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
		m_pSkin->Draw(m_pCanvas, m_SkinPart_MouseCursor, m_MousePosition);

	m_pCanvas->SetTranslation(ivec2(0, 0));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPointInside
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CGTK_Element::IsPointInside(const ivec2 &p) const
{
	return	p.x >= m_Position.x && p.x < m_Position.x + m_Size.x &&
			p.y >= m_Position.y && p.y < m_Position.y + m_Size.y;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnResize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_System::OnResize(CRenderDevice *pRenderDevice)
{
	m_RootElement->SetSize(pRenderDevice->GetMainRenderTargetSize());
}
