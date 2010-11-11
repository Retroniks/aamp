// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guisystem.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/stepinfo.h>
#include <framework/input/inputkit.h>
#include <framework/render/canvas.h>
#include "guisystem.h"
#include "guiskin.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKSystem::FGTKSystem()
{
	m_Flags = 0;
	m_bEnabled = false;
	m_DblClickSpeed = 0.25f;
	m_DblClickTimer = 0.0f;
	m_pSkin = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGTKSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKSystem::~FGTKSystem()
{
	m_Root.Reset();

	Disable();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKSystem::Initialize(FRenderDevice* pRenderDevice, const ivec2& GuiSize)
{
	m_MousePosition = m_MouseController.GetCursorPosition();
									
	m_Root.Reset(FNew FGTKElement);
	m_Root->OnCreate(this);
	m_Root->SetSize(GuiSize);
	m_Root->m_This = m_Root;

	// OnCreate controllers
	m_MouseController.SetButtonEvents(true);
	m_KeyboardController.SetKeyRepeat(true);
	m_KeyboardController.SetKeyEvents(true);
	m_KeyboardController.SetCharEvents(true);

	Enable();

	// Resize signal
	pRenderDevice->Signal_OnResize.AddListener(F_MEMBERFUNCTOR1(OnResize, FRenderDevice*));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Enable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::Enable()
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
void FGTKSystem::Disable()
{
	if (m_bEnabled)
	{
		m_bEnabled = false;
		NInputKit::RemoveController(&m_MouseController);
		NInputKit::RemoveController(&m_KeyboardController);
	}
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InitializeElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::InitializeElement(const FGTKElementSP& Element, const FRegistry<>& Properties)
{
	if (!Element->m_pRoot)
	{
		Element->m_This = Element;
		Element->OnCreate(this);
		Element->OnProperties(Properties);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::AddElement(const FGTKElementSP& Element)
{
	m_Root->AddChild(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::RemoveElement(const FGTKElementSP& Element)
{
	m_Root->RemoveChild(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BringOnTop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKSystem::BringOnTop(const FGTKElementSP& Element, FGTKElement* pRootElement)
{
	if (Element->HasStyle(FGTKElement::STYLE_ALWAYS_ON_BOTTOM))
		return false;

	if (pRootElement == 0x0)
		pRootElement = m_Root.GetPtr();

	FArray<FGTKElementSP>& rChildElements = pRootElement->GetChildren();
	int Size = rChildElements.GetSize();

	for (int i = 0; i < Size; i++)
	{
		if (rChildElements[i] == Element || BringOnTop(Element, rChildElements[i].GetPtr()))
		{
			if (rChildElements[i]->HasStyle(FGTKElement::STYLE_ALWAYS_ON_BOTTOM))
				return false;

			FGTKElementSP Temp = rChildElements[i];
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
void FGTKSystem::LockElement(const FGTKElementSP& Element)
{
	m_LockedElement = Element;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UnlockElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::UnlockElement()
{
	m_LockedElement.Reset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::Update(const FStepInfo& StepInfo)
{
	F_SCOPE(FGTKSystem::Update);

	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	m_MouseDelta = m_MouseController.GetMovement();
	m_DblClickTimer += StepInfo.m_dT;

	// Refresh hot element
	FGTKElementSP Root = m_LockedElement.IsValidPtr() ? m_LockedElement.Lock() : m_Root;
	FGTKElementSP CurHotElement = Root->GetFocusedElement(m_MousePosition);
	FGTKElementSP PrevHotElement = m_HotElement.Lock();

	if (m_LockedElement.IsValidPtr() && !CurHotElement)
		CurHotElement = m_LockedElement.Lock();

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
				BringOnTop(CurHotElement);

			CMouse::LEvent Event;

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
			CKeyboard::LEvent Event;

			while (m_KeyboardController.GetEvent(Event))
				m_FocusElement.Lock()->OnKeyEvent(Event);
		}
	}

	// Drag and drop
	if (m_DragAndDrop.IsValidPtr())
	{
		if (m_MouseController.IsButtonReleased(MOUSEBUTTON_LEFT))
		{
			if (m_HotElement.IsValidPtr())
				m_HotElement.Lock()->OnDragAndDrop(m_DragAndDrop);

			m_DragAndDrop.Reset();
		}
	}

	m_MousePosition += m_MouseDelta;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::HandleMouseMove(const FGTKElementSP& Element)
{
	if (Element->OnMouseMove(m_MouseController) == false)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
		if (Parent.IsValidPtr())
			HandleMouseMove(Parent);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseDown
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::HandleMouseDown(const FGTKElementSP& Element, int Button)
{
	bool bHandled = false;
	bool bDoubleClick = m_DblClickTimer >= 0.0f && m_DblClickTimer < m_DblClickSpeed;

	if (bDoubleClick)
		bHandled = Element->OnMouseDblClick(m_MouseController, Button);
	else
		bHandled = Element->OnMouseClick(m_MouseController, Button);

	if (!bHandled)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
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
void FGTKSystem::HandleMouseUp(const FGTKElementSP& Element, int Button)
{
	if (Element->OnMouseRelease(m_MouseController, Button) == false)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
		if (Parent.IsValidPtr())
			HandleMouseUp(Parent, Button);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::HandleMouseWheel(const FGTKElementSP& Element, int Value)
{
	if (Element->OnMouseWheel(m_MousePosition, Value) == false)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
		if (Parent.IsValidPtr())
			HandleMouseWheel(Parent, Value);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFocusElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::SetFocusElement(const FGTKElementSP& Element)
{
	if (m_FocusElement.IsValidPtr())
		m_FocusElement.Lock()->OnLostFocus();

	m_FocusElement = Element;

	if (m_FocusElement.IsValidPtr())
		m_FocusElement.Lock()->OnGotFocus();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Paint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::Paint(FCanvas* pCanvas)
{
	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	m_Root->OnPaintHierarchy(pCanvas);

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
		m_pSkin->Paint(pCanvas, m_SkinPart_MouseCursor, m_MousePosition);

	// Drag and drop
	if (m_DragAndDrop.IsValidPtr())
	{
		pCanvas->SetTranslation(ivec2(0, 0));
		m_DragAndDrop->OnPaint(pCanvas, m_pSkin, m_MousePosition - m_DragAndDropDrawOffset);
	}

	pCanvas->SetTranslation(ivec2(0, 0));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPointInside
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKElement::IsPointInside(const ivec2& p) const
{
	return	p.x >= m_Position.x && p.x < m_Position.x + m_Size.x &&
	        p.y >= m_Position.y && p.y < m_Position.y + m_Size.y;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnResize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKSystem::OnResize(FRenderDevice* pRenderDevice)
{
	m_Root->SetSize(pRenderDevice->GetBackbufferDimensions());
}
