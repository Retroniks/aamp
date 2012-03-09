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
// Function:	FGUIRoot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIRoot::FGUIRoot()
{
	m_Flags = 0;
	m_bEnabled = false;
	m_DblClickSpeed = 0.25f;
	m_DblClickTimer = 0.0f;
	m_pSkin = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FGUIRoot
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIRoot::~FGUIRoot()
{
	Disable();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FGUIRoot::Initialize(const ivec2& GuiSize)
{
	F_ASSERT(!m_This.IsExpired());

	FSystem& rSystem = FSystem::GetInstance();
	FInputDriver* pInputDrv = rSystem.GetSubsystem<FInputDriver>();
	FRenderDriver* pRenderDrv = rSystem.GetSubsystem<FRenderDriver>();

	m_pRoot = this;
									
	SetSize(GuiSize);

	// Resize signal
	pRenderDrv->m_Signal_OnDisplayResize.AddListener(F_NEW_MEMBER_FUNCTION_1(OnDisplayResize, FRenderDriver*));

	Enable();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Enable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::Enable()
{
	m_bEnabled = true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Disable
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::Disable()
{
	m_bEnabled = false;
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	InitializeElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::InitializeElement(const FGUIElementSP& Element, const FPropertyTree<>& Properties)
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
bool FGUIRoot::BringOnTop(const FGUIElementSP& Element, FGUIElement* pRootElement)
{
	if (Element->HasStyle(FGUIElement::STYLE_ALWAYS_ON_BOTTOM))
		return false;

	if (pRootElement == 0x0)
		pRootElement = this;

	FArray<FGUIElementSP>& rChildElements = pRootElement->GetChildren();
	int Size = rChildElements.GetLength();

	for (int i = 0; i < Size; i++)
	{
		if (rChildElements[i] == Element || BringOnTop(Element, rChildElements[i]))
		{
			if (rChildElements[i]->HasStyle(FGUIElement::STYLE_ALWAYS_ON_BOTTOM))
				return false;

			FGUIElementSP Temp = rChildElements[i];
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
void FGUIRoot::LockChild(const FGUIElementSP& Element)
{
	m_LockedElement = Element;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UnlockChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::UnlockChild()
{
	m_LockedElement.Reset();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::Update(const FStepInfo& StepInfo, const FInputState& InputState)
{
	F_SCOPE(FGUIRoot::Update);

	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	m_DblClickTimer += StepInfo.GetDeltaTime();
	m_MousePosition = InputState.GetMousePosition();

	FGUIElementSP Root = !m_LockedElement.IsExpired() ? m_LockedElement.Lock() : m_This.Lock();
	FGUIElementSP HotElement = m_HotElement.Lock();

	// Mouse move
	if (HotElement)
	{
		ivec2 MouseMovement = InputState.GetMouseMovement();
		if (MouseMovement.x != 0 || MouseMovement.y != 0)
			HandleMouseMove(InputState, HotElement);
	}

	// Refresh hot element
	FGUIElementSP NewHotElement = Root->GetElementFromPosition(m_MousePosition);
	FGUIElementSP FocusElement = m_FocusElement.Lock();

	if (!m_LockedElement.IsExpired() && !NewHotElement)
		NewHotElement = m_LockedElement.Lock();

	if (NewHotElement != HotElement)
	{
		m_HotElement = NewHotElement;

		if (HotElement)
			HotElement->OnMouseLeave(InputState);
		if (NewHotElement)
			NewHotElement->OnMouseEnter(InputState);
	}

	// Drag and drop
	if (m_DragAndDrop)
	{
		if (InputState.IsReleased(F_INPUT_MOUSE_0))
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
// Function:	HandleInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::HandleInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	FGUIElementSP HotElement = m_HotElement.Lock();
	FGUIElementSP FocusElement = m_FocusElement.Lock();

	if (InputEvent.IsScanCodeEvent())
	{
		const FInputEventScanCode& ScanCodeEvent = InputEvent.GetScanCodeEvent();

		// Mouse event
		if (ScanCodeEvent.IsMouseScanCode() && HotElement)
		{
			FInputScanCode ScanCode = ScanCodeEvent.GetScanCode();

			// Mouse wheel
			if (ScanCode == F_INPUT_MOUSE_WHEEL_POS)
				HandleMouseWheel(InputState, HotElement, (int)ScanCodeEvent.GetValue());
			else if (ScanCode == F_INPUT_MOUSE_WHEEL_NEG)
				HandleMouseWheel(InputState, HotElement, -(int)ScanCodeEvent.GetValue());

			// Mouse button
			else if (ScanCode >= F_INPUT_MOUSE_0 && ScanCode <= F_INPUT_MOUSE_7)
			{
				BringOnTop(HotElement);
				
				if (ScanCodeEvent.IsPress())
				{
					SetFocusElement(HotElement);
					HandleMouseDown(InputState, HotElement, ScanCode);
				}
				else if (ScanCodeEvent.IsRelease())
					HandleMouseUp(InputState, HotElement, ScanCode);
			}
		}

		// Keyboard event
		if (ScanCodeEvent.IsKeyboardScanCode() && FocusElement)
			FocusElement->OnKeyboardScanCode(InputState, InputEvent, ScanCodeEvent);
	}
	else if (InputEvent.IsCharEvent() && FocusElement)
		FocusElement->OnKeyboardType(InputState, InputEvent, InputEvent.GetCharEvent().GetCharAsString());
	else if (InputEvent.IsTextEvent() && FocusElement)
		FocusElement->OnKeyboardType(InputState, InputEvent, InputEvent.GetTextEvent().GetText());
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseMove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::HandleMouseMove(const FInputState& InputState, const FGUIElementSP& Element)
{
	if (Element->OnMouseMove(InputState) == false)
	{
		FGUIElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseMove(InputState, Parent);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseDown
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::HandleMouseDown(const FInputState& InputState, const FGUIElementSP& Element, int Button)
{
	bool bHandled = false;
	bool bDoubleClick = m_DblClickTimer >= 0.0f && m_DblClickTimer < m_DblClickSpeed;

	if (bDoubleClick)
		bHandled = Element->OnMouseDblClick(InputState, Button);
	else
		bHandled = Element->OnMouseClick(InputState, Button);

	if (!bHandled)
	{
		FGUIElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseDown(InputState, Parent, Button);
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
void FGUIRoot::HandleMouseUp(const FInputState& InputState, const FGUIElementSP& Element, int Button)
{
	if (Element->OnMouseRelease(InputState, Button) == false)
	{
		FGUIElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseUp(InputState, Parent, Button);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleMouseWheel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::HandleMouseWheel(const FInputState& InputState, const FGUIElementSP& Element, int Value)
{
	if (Element->OnMouseWheel(InputState, Value) == false)
	{
		FGUIElementSP Parent = Element->m_Parent.Lock();
		if (Parent)
			HandleMouseWheel(InputState, Parent, Value);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetFocusElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::SetFocusElement(const FGUIElementSP& Element)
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
void FGUIRoot::Paint(FCanvas* pCanvas)
{
	if (!m_bEnabled || m_pSkin == 0x0)
		return;

	OnPaintHierarchy(pCanvas);

	// Mouse Cursor
	if (m_Flags & FLAG_SHOW_CURSOR)
		m_pSkin->Paint(pCanvas, m_SkinPart_MouseCursor, m_MousePosition);

	// Drag and drop
	if (m_DragAndDrop)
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
bool FGUIElement::IsPointInside(const ivec2& p) const
{
	return	p.x >= m_Position.x && p.x < m_Position.x + m_Size.x &&
	        p.y >= m_Position.y && p.y < m_Position.y + m_Size.y;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnDisplayResize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIRoot::OnDisplayResize(FRenderDriver* pRenderDriver)
{
	SetSize(pRenderDriver->GetBackbufferDimensions());
}
