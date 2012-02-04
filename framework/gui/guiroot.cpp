// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiroot.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/base/stepinfo.h>
#include <framework/input/inputdrv.h>
#include <framework/render/canvas.h>
#include "guiroot.h"
#include "guiskin.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKRoot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKRoot::FGTKRoot()
{
	m_Flags = 0;
	m_bEnabled = false;
	m_DblClickSpeed = 0.25f;
	m_DblClickTimer = 0.0f;
	m_pSkin = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGTKRoot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKRoot::~FGTKRoot()
{
	Disable();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKRoot::Initialize(const ivec2& GuiSize)
{
	F_ASSERT(!m_This.IsExpired());

	FSystem& rSystem = FSystem::GetInstance();
	FInputDriver* pInputDrv = rSystem.GetSubsystem<FInputDriver>();
	FRenderDriver* pRenderDrv = rSystem.GetSubsystem<FRenderDriver>();

	m_pRoot = this;
									
	SetSize(GuiSize);

	// Create input state
	m_InputState = pInputDrv->CreateState();

	// Resize signal
	pRenderDrv->m_Signal_OnDisplayResize.AddListener(F_MEMBERFUNCTOR1(OnDisplayResize, FRenderDriver*));

	Enable();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Enable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::Enable()
{
	m_bEnabled = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Disable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::Disable()
{
	m_bEnabled = false;
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InitializeElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::InitializeElement(const FGTKElementSP& Element, const FRegistry<>& Properties)
{
	if (!Element->m_pRoot)
	{
		Element->m_This = Element;
		Element->OnCreate(this);
		Element->OnProperties(Properties);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BringOnTop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGTKRoot::BringOnTop(const FGTKElementSP& Element, FGTKElement* pRootElement)
{
	if (Element->HasStyle(FGTKElement::STYLE_ALWAYS_ON_BOTTOM))
		return false;

	if (pRootElement == 0x0)
		pRootElement = this;

	FArray<FGTKElementSP>& rChildElements = pRootElement->GetChildren();
	int Size = rChildElements.GetSize();

	for (int i = 0; i < Size; i++)
	{
		if (rChildElements[i] == Element || BringOnTop(Element, rChildElements[i]))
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
// Function:	LockChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::LockChild(const FGTKElementSP& Element)
{
	m_LockedElement = Element;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UnlockChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::UnlockChild()
{
	m_LockedElement.Reset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::Update(const FStepInfo& StepInfo)
{
	F_SCOPE(FGTKRoot::Update);

	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	ivec2 MouseMovement = m_InputState->GetMousePosition();
	m_DblClickTimer += StepInfo.GetDeltaTime();

	// Refresh hot element
	FGTKElementSP Root = !m_LockedElement.IsExpired() ? m_LockedElement.Lock() : m_This.Lock();
	FGTKElementSP CurHotElement = Root->GetFocusedElement(m_InputState->GetMousePosition());
	FGTKElementSP PrevHotElement = m_HotElement.Lock();
	FGTKElementSP FocusElement = m_FocusElement.Lock();

	if (!m_LockedElement.IsExpired() && !CurHotElement)
		CurHotElement = m_LockedElement.Lock();

	if (CurHotElement != PrevHotElement)
	{
		m_HotElement = CurHotElement;

		if (PrevHotElement)
			PrevHotElement->OnMouseLeave(*m_InputState);
		if (CurHotElement)
			CurHotElement->OnMouseEnter(*m_InputState);
	}

	// Handle input
	if (CurHotElement)
	{
		FInputEvent Event;

		// Bring on top
		if (m_InputState->IsPressed(F_INPUT_MOUSE_0) ||
			m_InputState->IsPressed(F_INPUT_MOUSE_1) ||
			m_InputState->IsPressed(F_INPUT_MOUSE_2))
			BringOnTop(CurHotElement);

		while (m_InputState->PollEvent(Event))
		{
			if (Event.IsScanCodeEvent())
			{
				const FInputEventScanCode& ScanCodeEvent = Event.GetScanCodeEvent();

				// Mouse event
				if (ScanCodeEvent.IsMouseScanCode())
				{
					FInputScanCode ScanCode = ScanCodeEvent.GetScanCode();

					// Mouse wheel
					if (ScanCode == F_INPUT_MOUSE_WHEEL_POS)
						HandleMouseWheel(CurHotElement, (int)ScanCodeEvent.GetValue());
					else if (ScanCode == F_INPUT_MOUSE_WHEEL_NEG)
						HandleMouseWheel(CurHotElement, -(int)ScanCodeEvent.GetValue());

					// Mouse button
					if (ScanCode >= F_INPUT_MOUSE_0 && ScanCode <= F_INPUT_MOUSE_7)
					{
						if (ScanCodeEvent.IsPress())
						{
							SetFocusElement(CurHotElement);
							HandleMouseDown(CurHotElement, ScanCode);
						}
						else if (ScanCodeEvent.IsRelease())
							HandleMouseUp(CurHotElement, ScanCode);
					}
				}

				// Keyboard event
				if (ScanCodeEvent.IsKeyboardScanCode() && FocusElement)
					FocusElement->OnKeyboardScanCode(*m_InputState, Event, ScanCodeEvent);
			}
			else if (Event.IsCharEvent() && FocusElement)
				FocusElement->OnKeyboardType(*m_InputState, Event, Event.GetCharEvent().GetCharAsString());
			else if (Event.IsTextEvent() && FocusElement)
				FocusElement->OnKeyboardType(*m_InputState, Event, Event.GetTextEvent().GetText());
		}

		// Mouse move
		ivec2 MouseMovement = m_InputState->GetMouseMovement();
		if (MouseMovement.x != 0 || MouseMovement.y != 0)
			HandleMouseMove(CurHotElement);
	}

	// Drag and drop
	if (m_DragAndDrop)
	{
		if (m_InputState->IsReleased(F_INPUT_MOUSE_0))
		{
			if (!m_HotElement.IsExpired())
				m_HotElement.Lock()->OnDragAndDrop(m_DragAndDrop);

			m_DragAndDrop.Reset();
		}
	}

	// Update element in focus
	if (FocusElement)
		FocusElement->OnUpdate(StepInfo);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::HandleMouseMove(const FGTKElementSP& Element)
{
	if (Element->OnMouseMove(*m_InputState) == false)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseMove(Parent);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseDown
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::HandleMouseDown(const FGTKElementSP& Element, int Button)
{
	bool bHandled = false;
	bool bDoubleClick = m_DblClickTimer >= 0.0f && m_DblClickTimer < m_DblClickSpeed;

	if (bDoubleClick)
		bHandled = Element->OnMouseDblClick(*m_InputState, Button);
	else
		bHandled = Element->OnMouseClick(*m_InputState, Button);

	if (!bHandled)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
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
void FGTKRoot::HandleMouseUp(const FGTKElementSP& Element, int Button)
{
	if (Element->OnMouseRelease(*m_InputState, Button) == false)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseUp(Parent, Button);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::HandleMouseWheel(const FGTKElementSP& Element, int Value)
{
	if (Element->OnMouseWheel(*m_InputState, Value) == false)
	{
		FGTKElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseWheel(Parent, Value);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFocusElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::SetFocusElement(const FGTKElementSP& Element)
{
	if (m_FocusElement != Element)
	{
		if (!m_FocusElement.IsExpired())
			m_FocusElement.Lock()->OnFocusLost();

		m_FocusElement = Element;

		if (!m_FocusElement.IsExpired())
			m_FocusElement.Lock()->OnFocusGained();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Paint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::Paint(FCanvas* pCanvas)
{
	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	ivec2 MousePosition = m_InputState->GetMousePosition();

	OnPaintHierarchy(pCanvas);

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
		m_pSkin->Paint(pCanvas, m_SkinPart_MouseCursor, MousePosition);

	// Drag and drop
	if (m_DragAndDrop)
	{
		pCanvas->SetTranslation(ivec2(0, 0));
		m_DragAndDrop->OnPaint(pCanvas, m_pSkin, MousePosition - m_DragAndDropDrawOffset);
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
// Function:	OnDisplayResize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKRoot::OnDisplayResize(FRenderDriver* pRenderDriver)
{
	SetSize(pRenderDriver->GetBackbufferDimensions());
}
