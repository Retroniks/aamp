// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputkit.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/set.h>
#include <framework/base/libc.h>
#include <framework/base/string.h>
#include <framework/base/stepinfo.h>
#include "inputkit.h"

using namespace NFramework;

struct STranslateKey { const char *m_pName; int16 m_Key; } g_pTranslateKey[] = {
	"space", 		KEY_SPACE,
	"esc", 			KEY_ESC,
	"f1",			KEY_F1,
	"f2",			KEY_F2,
	"f3",			KEY_F3,
	"f4",			KEY_F4,
	"f5",			KEY_F5,
	"f6",			KEY_F6,
	"f7",			KEY_F7,
	"f8",			KEY_F8,
	"f9",			KEY_F9,
	"f10",			KEY_F10,
	"f11",			KEY_F11,
	"f12",			KEY_F12,
	"up",			KEY_UP,
	"down",			KEY_DOWN,
	"left",			KEY_LEFT,
	"right",		KEY_RIGHT,
	"lshift",		KEY_LSHIFT,
	"rshift",		KEY_RSHIFT,
	"lctrl",		KEY_LCTRL,
	"rctrl",		KEY_RCTRL,
	"lalt",			KEY_LALT,
	"ralt",			KEY_RALT,
	"tab",			KEY_TAB,
	"enter",		KEY_ENTER,
	"backspace",	KEY_BACKSPACE,
	"insert",		KEY_INSERT,
	"delete",		KEY_DELETE,
	"pageup",		KEY_PAGEUP,
	"pagedown",		KEY_PAGEDOWN,
	"home",			KEY_HOME,
	"end",			KEY_END,
	0x0,			0
};

namespace
{
	uint8 g_KeyFlags[GLFW_KEY_LAST];
	uint8 g_CharFlags[128];

	TSet<CController*> g_Controllers;

	void KeyCallback(int Key, int Action)
	{
		if (Action == GLFW_PRESS)
			g_KeyFlags[Key] = INPUTFLAG_PRESSED | INPUTFLAG_DOWN;
		else
			g_KeyFlags[Key] = INPUTFLAG_RELEASED;
	}

	void CharCallback(int Char, int Action)
	{
		char Upper = ToUpper(Char);
		char Lower = ToLower(Char);

		g_CharFlags[Upper] = INPUTFLAG_RELEASED;
		g_CharFlags[Lower] = INPUTFLAG_RELEASED;

		if (Action == GLFW_PRESS)
			g_CharFlags[Char] = INPUTFLAG_PRESSED | INPUTFLAG_DOWN;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGamePad
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CGamePad::CGamePad(int iGamePad)
{
	m_iGamePad = GLFW_JOYSTICK_1 + iGamePad;
	m_bConnected = false;
	m_nAxes = 0;
	m_nButtons = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CGamePad
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CGamePad::~CGamePad()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGamePad::Update(const CStepInfo &)
{
	F_SCOPE(CGamePad::Update);

	if (m_bConnected)
	{
		glfwGetJoystickPos(m_iGamePad, m_Axes, m_nAxes);
		glfwGetJoystickButtons(m_iGamePad, m_Buttons, m_nButtons);

		// Safezones
		for (int i = 0; i < m_nAxes; i++)
		{
			if (Abs(m_Axes[i]) < 0.05f)
				m_Axes[i] = 0.0f;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnAdd
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGamePad::OnAdd()
{
	m_bConnected = glfwGetJoystickParam(m_iGamePad, GLFW_PRESENT);
	m_nAxes = glfwGetJoystickParam(m_iGamePad, GLFW_AXES);
	m_nButtons = glfwGetJoystickParam(m_iGamePad, GLFW_BUTTONS);

	m_nAxes = Min(m_nAxes, MAX_AXES);
	m_nButtons = Min(m_nButtons, MAX_BUTTONS);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnRemove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGamePad::OnRemove()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAxis
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 NFramework::CGamePad::GetAxis(int iAxis) const
{
	F_ASSERT(iAxis >= 0 && iAxis < m_nAxes);
	return m_Axes[iAxis];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::CGamePad::GetButton(int iButton) const
{
	F_ASSERT(iButton >= 0 && iButton < m_nButtons);
	return m_Buttons[iButton];
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

NFramework::CMouse::CMouse()
{
	m_OldX = 0;
	m_OldY = 0;
	m_MovementX = 0;
	m_MovementY = 0;
	m_bButtonEvents = false;

	MemZero(m_ButtonFlags, sizeof(m_ButtonFlags));
}

void NFramework::CMouse::OnAdd()
{
	int x, y;
	glfwGetMousePos(&x, &y);

	m_OldX = x;
	m_OldY = y;	
}

void NFramework::CMouse::Update(const CStepInfo &)
{
	F_SCOPE(CMouse::Update);

	ClearEvents();

	int x, y;
	glfwGetMousePos(&x, &y);

	m_MovementX = x - m_OldX;
	m_MovementY = y - m_OldY;
	m_OldX = x;
	m_OldY = y;

	// Mouse wheel
	int WheelValue = glfwGetMouseWheel();

	if (WheelValue)
		AddEvent(MOUSEBUTTON_WHEEL, -1, 0, WheelValue);

	// Button status
	for (int i = 0; i < MOUSEBUTTON_MAX; i++)
	{
		int status = glfwGetMouseButton(i);

		if (status == GLFW_PRESS)
		{
			if (m_ButtonFlags[i] & INPUTFLAG_DOWN)
			{
				m_ButtonFlags[i] &= ~INPUTFLAG_PRESSED;
			}
			else
			{
				m_ButtonFlags[i] |= INPUTFLAG_PRESSED;

				if (m_bButtonEvents)
					AddEvent(i, -1, INPUTFLAG_PRESSED);
			}

			m_ButtonFlags[i] |= INPUTFLAG_DOWN;
		}
		else
		{
			if (m_ButtonFlags[i] & INPUTFLAG_DOWN)
			{
				m_ButtonFlags[i] |= INPUTFLAG_RELEASED;

				if (m_bButtonEvents)
					AddEvent(i, -1, INPUTFLAG_RELEASED);
			}
			else
				m_ButtonFlags[i] &= ~INPUTFLAG_RELEASED;

			m_ButtonFlags[i] &= ~INPUTFLAG_DOWN;
		}
	}
}

bool CMouse::IsButtonDown(EMouseButton Button) const
{
	return (m_ButtonFlags[Button] & INPUTFLAG_DOWN) != 0;
}

bool CMouse::IsButtonPressed(EMouseButton Button) const
{
	return (m_ButtonFlags[Button] & INPUTFLAG_PRESSED) != 0;
}

bool CMouse::IsButtonReleased(EMouseButton Button) const
{
	return (m_ButtonFlags[Button] & INPUTFLAG_RELEASED) != 0;
}

bool NFramework::CMouse::IsAnyButtonPressed() const
{
	for (int i = 0; i < MOUSEBUTTON_MAX; i++)
		if (m_ButtonFlags[i] & INPUTFLAG_PRESSED)
			return true;

	return false;
}

void NFramework::CMouse::SetButtonEvents(bool b)
{
	m_Events.Clear();
	m_bButtonEvents = b;
}

ivec2 NFramework::CMouse::GetCursorPosition() const
{
	int x, y;
	glfwGetMousePos(&x, &y);
	return ivec2(x, y);
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
NFramework::CKeyboard::CKeyboard()
{
	m_TimeLeft = 0.0f;
	m_bKeyReapat = false;
	m_bKeyEvents = false;
	m_bCharEvents = false;
	m_LastPressedKey = -1;
	m_LastPressedChar = -1;

	SetKeyRepeatRate(0.0175f);
	SetKeyRepeatDelay(0.2f);

	MemZero(g_KeyFlags, sizeof(g_KeyFlags));
}

void NFramework::CKeyboard::Update(const CStepInfo &StepInfo)
{
	F_SCOPE(CKeyboard::Update);

	ClearEvents();

	// Handle events
	if (m_bKeyEvents)
	{
		for (int i = 0; i < GLFW_KEY_LAST; i++)
		{
			if (g_KeyFlags[i] & INPUTFLAG_PRESSED)
				AddEvent(i, -1, INPUTFLAG_PRESSED);
			else if (g_KeyFlags[i] & INPUTFLAG_RELEASED)
				AddEvent(i, -1, INPUTFLAG_RELEASED);
		}
	}

	if (m_bCharEvents)
	{
		for (int i = 0; i < 128; i++)
		{
			if (g_CharFlags[i] & INPUTFLAG_PRESSED)
				AddEvent(-1, i, INPUTFLAG_PRESSED);
			else if (g_CharFlags[i] & INPUTFLAG_RELEASED)
				AddEvent(-1, i, INPUTFLAG_RELEASED);
		}
	}

	// Handle key repeat
	if (m_bKeyReapat && (m_bKeyEvents || m_bCharEvents))
	{
		// Check if a key is pressed
		if (m_bKeyEvents)
		{
			for (int i = 0; i < GLFW_KEY_LAST; i++)
			{
				if (g_KeyFlags[i] & INPUTFLAG_PRESSED)
				{
					m_TimeLeft = m_KeyRepeatDelay;
					m_LastPressedKey = i;
					m_LastPressedChar = -1;
					break;
				}
			}
		}

		// Check if a char is pressed
		if (m_bCharEvents)
		{
			for (int i = 0; i < 128; i++)
			{
				if (g_CharFlags[i] & INPUTFLAG_PRESSED)
				{
					m_TimeLeft = m_KeyRepeatDelay;
					m_LastPressedKey = -1;
					m_LastPressedChar = i;
					break;
				}
			}
		}

		int Flags = 0;

		if (m_LastPressedKey != -1)
			Flags = g_KeyFlags[m_LastPressedKey];
		else if (m_LastPressedChar != -1)
			Flags = g_CharFlags[m_LastPressedChar];

		if (Flags & INPUTFLAG_DOWN)
		{
			m_TimeLeft -= StepInfo.GetDeltaTime();

			if (m_TimeLeft <= 0.0f)
			{
				m_TimeLeft = m_KeyRepeatRate;
				AddEvent(m_LastPressedKey, m_LastPressedChar, INPUTFLAG_PRESSED | INPUTFLAG_REPEATED);
			}
		}
		else
		{
			m_LastPressedKey = -1;
			m_LastPressedChar = -1;
		}
	}
}

bool CKeyboard::IsKeyDown(int Key) const
{
	F_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & INPUTFLAG_DOWN) != 0;
}

bool CKeyboard::IsKeyPressed(int Key) const
{
	F_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & INPUTFLAG_PRESSED) != 0;
}

bool CKeyboard::IsKeyReleased(int Key) const
{
	F_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & INPUTFLAG_RELEASED) != 0;
}

void NFramework::CKeyboard::SetKeyRepeat(bool b)
{
	m_bKeyReapat = b;
}

void NFramework::CKeyboard::SetKeyEvents(bool b)
{
	m_Events.Clear();
	m_bKeyEvents = b;
}

void NFramework::CKeyboard::SetCharEvents(bool b)
{
	m_Events.Clear();
	m_bCharEvents = b;
}

void NFramework::CKeyboard::SetKeyRepeatRate(fp32 t)
{
	m_KeyRepeatRate = t;
}

void NFramework::CKeyboard::SetKeyRepeatDelay(fp32 t)
{
	m_KeyRepeatDelay = t;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CController
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CController::CController()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CController
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
NFramework::CController::~CController()
{
	NInputKit::RemoveController(this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CController::AddEvent(int Key, int Char, int Flags, int Value)
{
	SEvent Event;

	Event.m_Key = Key;
	Event.m_Char = Char;
	Event.m_Value = Value;
	Event.m_Flags = Flags;

	m_Events.PushBack(Event);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NFramework::CController::GetEvent(SEvent &rEvent)
{
	if (m_Events.IsEmpty())
		return false;

	rEvent = m_Events.GetLast();
	m_Events.PopBack();

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NInputKit::Initialize()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
	glfwDisable(GLFW_AUTO_POLL_EVENTS);
	glfwSetKeyCallback(KeyCallback);
	glfwSetCharCallback(CharCallback);
	glfwSetMouseWheel(0);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Finalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NInputKit::Finalize()
{
	g_Controllers.Clear();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NInputKit::Update(const CStepInfo &StepInfo)
{
	F_SCOPE(NInputKit::Update);

	for (int i = 0; i < GLFW_KEY_LAST; i++)
	{
		if (g_KeyFlags[i] & INPUTFLAG_PRESSED)
			g_KeyFlags[i] &= ~INPUTFLAG_PRESSED;

		if (g_KeyFlags[i] & INPUTFLAG_RELEASED)
			g_KeyFlags[i] = 0;
	}

	for (int i = 0; i < 128; i++)
	{
		if (g_CharFlags[i] & INPUTFLAG_PRESSED)
			g_CharFlags[i] &= ~INPUTFLAG_PRESSED;

		if (g_CharFlags[i] & INPUTFLAG_RELEASED)
			g_CharFlags[i] = 0;
	}

	glfwPollEvents();

	for (int i = 0;  i < g_Controllers.GetSize(); i++)
		g_Controllers[i]->Update(StepInfo);

	glfwSetMouseWheel(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddController
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NInputKit::AddController(CController *pController)
{
	if (g_Controllers.Insert(pController))
		pController->OnAdd();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveController
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NInputKit::RemoveController(CController *pController)
{
	if (g_Controllers.Remove(pController))
		pController->OnRemove();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ShowMouseCursor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NInputKit::ShowSystemCursor()
{
	glfwEnable(GLFW_MOUSE_CURSOR);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HideMouseCursor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NInputKit::HideSystemCursor()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NFramework::NInputKit::TranslateKey(const CString &Name)
{
	int Len = Name.GetLength();

	if (Len > 1)
	{
		CString NameLower = Name.GetLowerCase();
		STranslateKey *pT = g_pTranslateKey;

		while (pT)
		{
			if (NameLower == pT->m_pName)
				return pT->m_Key;

			pT++;
		}

		return -1;
	}
	else
		return ToUpper(Name[0]);
}
