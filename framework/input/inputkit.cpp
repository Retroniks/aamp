// ----------------------------------------------------------------
// File: inputkit.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glew/glew.h>
#include <glfw/include/GL/glfw.h>
#include <framework/base/set.h>
#include <framework/base/libc.h>
#include <framework/base/stepinfo.h>
#include "inputkit.h"

using namespace NFramework;

namespace
{
	uint8 g_KeyFlags[GLFW_KEY_LAST];
	uint8 g_CharFlags[128];

	TSet<NInputKit::CController*> g_Controllers;

	void KeyCallback(int Key, int Action)
	{
		if (Action == GLFW_PRESS)
			g_KeyFlags[Key] = NInputKit::FLAG_PRESSED | NInputKit::FLAG_DOWN;
		else
			g_KeyFlags[Key] = NInputKit::FLAG_RELEASED;
	}

	void CharCallback(int Char, int Action)
	{
		if (Action == GLFW_PRESS)
			g_CharFlags[Char] = NInputKit::FLAG_PRESSED | NInputKit::FLAG_DOWN;
		else
			g_CharFlags[Char] = NInputKit::FLAG_RELEASED;
	}
}

// ----------------------------------------------------------------
// Mouse
// ----------------------------------------------------------------
NFramework::NInputKit::CMouseController::CMouseController()
{
	m_OldX = 0;
	m_OldY = 0;
	m_MovementX = 0;
	m_MovementY = 0;
	m_ButtonEvents = false;

	MemFill(m_ButtonFlags, 0, sizeof (m_ButtonFlags));
}

void NFramework::NInputKit::CMouseController::OnAdded()
{
	int x, y;
	glfwGetMousePos(&x, &y);

	m_OldX = x;
	m_OldY = y;	
}

void NFramework::NInputKit::CMouseController::Update(const CStepInfo &)
{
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
		AddEvent(MB_WHEEL, -1, 0, WheelValue);

	// Button status
	for (int i = 0; i < MAX_BUTTONS; i++)
	{
		int status = glfwGetMouseButton(i);

		if (status == GLFW_PRESS)
		{
			if (m_ButtonFlags[i] & FLAG_DOWN)
			{
				m_ButtonFlags[i] &= ~FLAG_PRESSED;
			}
			else
			{
				m_ButtonFlags[i] |= FLAG_PRESSED;

				if (m_ButtonEvents)
					AddEvent(i, -1, FLAG_PRESSED);
			}

			m_ButtonFlags[i] |= FLAG_DOWN;
		}
		else
		{
			if (m_ButtonFlags[i] & FLAG_DOWN)
			{
				m_ButtonFlags[i] |= FLAG_RELEASED;

				if (m_ButtonEvents)
					AddEvent(i, -1, FLAG_RELEASED);
			}
			else
				m_ButtonFlags[i] &= ~FLAG_RELEASED;

			m_ButtonFlags[i] &= ~FLAG_DOWN;
		}
	}
}

bool NInputKit::CMouseController::IsButtonDown(EMouseButton Button) const
{
	FW_ASSERT(Button < MAX_BUTTONS);
	return (m_ButtonFlags[Button] & FLAG_DOWN) != 0;
}

bool NInputKit::CMouseController::IsButtonPressed(EMouseButton Button) const
{
	FW_ASSERT(Button < MAX_BUTTONS);
	return (m_ButtonFlags[Button] & FLAG_PRESSED) != 0;
}

bool NInputKit::CMouseController::IsButtonReleased(EMouseButton Button) const
{
	FW_ASSERT(Button < MAX_BUTTONS);
	return (m_ButtonFlags[Button] & FLAG_RELEASED) != 0;
}

bool NFramework::NInputKit::CMouseController::IsAnyButtonPressed() const
{
	for (int i = 0; i < MAX_BUTTONS; i++)
		if (m_ButtonFlags[i] & FLAG_PRESSED)
			return true;

	return false;
}

void NFramework::NInputKit::CMouseController::SetButtonEvents(bool b)
{
	m_Events.Clear();
	m_ButtonEvents = b;
}

ivec2 NFramework::NInputKit::CMouseController::GetCursorPosition() const
{
	int x, y;
	glfwGetMousePos(&x, &y);
	return ivec2(x, y);
}


// ----------------------------------------------------------------
// Keyboard
// ----------------------------------------------------------------
NFramework::NInputKit::CKeyboardController::CKeyboardController()
{
	m_TimeLeft = 0.0f;
	m_KeyReapat = false;
	m_KeyEvents = false;
	m_CharEvents = false;
	m_LastPressedKey = -1;
	m_LastPressedChar = -1;

	SetKeyRepeatRate(0.0175f);
	SetKeyRepeatDelay(0.2f);

	MemFill(g_KeyFlags, 0, sizeof (g_KeyFlags));
}

void NFramework::NInputKit::CKeyboardController::Update(const CStepInfo &StepInfo)
{
	ClearEvents();

	// Handle events
	if (m_KeyEvents)
	{
		for (int i = 0; i < GLFW_KEY_LAST; i++)
		{
			if (g_KeyFlags[i] & FLAG_PRESSED)
				AddEvent(i, -1, FLAG_PRESSED);
			else if (g_KeyFlags[i] & FLAG_RELEASED)
				AddEvent(i, -1, FLAG_RELEASED);
		}
	}

	if (m_CharEvents)
	{
		for (int i = 0; i < 128; i++)
		{
			if (g_CharFlags[i] & FLAG_PRESSED)
				AddEvent(-1, i, FLAG_PRESSED);
			else if (g_CharFlags[i] & FLAG_RELEASED)
				AddEvent(-1, i, FLAG_RELEASED);
		}
	}

	// Handle key repeat
	if (m_KeyReapat && (m_KeyEvents || m_CharEvents))
	{
		// Check if a key is pressed
		if (m_KeyEvents)
		{
			for (int i = 0; i < GLFW_KEY_LAST; i++)
			{
				if (g_KeyFlags[i] & FLAG_PRESSED)
				{
					m_TimeLeft = m_KeyRepeatDelay;
					m_LastPressedKey = i;
					m_LastPressedChar = -1;
					break;
				}
			}
		}

		// Check if a char is pressed
		if (m_CharEvents)
		{
			for (int i = 0; i < 128; i++)
			{
				if (g_CharFlags[i] & FLAG_PRESSED)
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

		if (Flags & FLAG_DOWN)
		{
			m_TimeLeft -= StepInfo.GetDeltaTime();

			if (m_TimeLeft <= 0.0f)
			{
				m_TimeLeft = m_KeyRepeatRate;
				AddEvent(m_LastPressedKey, m_LastPressedChar, FLAG_PRESSED);
			}
		}
		else
		{
			m_LastPressedKey = -1;
			m_LastPressedChar = -1;
		}
	}
}

bool NInputKit::CKeyboardController::IsKeyDown(int Key) const
{
	FW_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & FLAG_DOWN) != 0;
}

bool NInputKit::CKeyboardController::IsKeyPressed(int Key) const
{
	FW_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & FLAG_PRESSED) != 0;
}

bool NInputKit::CKeyboardController::IsKeyReleased(int Key) const
{
	FW_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & FLAG_RELEASED) != 0;
}

void NFramework::NInputKit::CKeyboardController::SetKeyRepeat(bool b)
{
	m_KeyReapat = b;
}

void NFramework::NInputKit::CKeyboardController::SetKeyEvents(bool b)
{
	m_Events.Clear();
	m_KeyEvents = b;
}

void NFramework::NInputKit::CKeyboardController::SetCharEvents(bool b)
{
	m_Events.Clear();
	m_CharEvents = b;
}

void NFramework::NInputKit::CKeyboardController::SetKeyRepeatRate(fp32 t)
{
	m_KeyRepeatRate = t;
}

void NFramework::NInputKit::CKeyboardController::SetKeyRepeatDelay(fp32 t)
{
	m_KeyRepeatDelay = t;
}



// ----------------------------------------------------------------
// Name:		CController
// Description: None
// ----------------------------------------------------------------
NFramework::NInputKit::CController::CController()
{
}

// ----------------------------------------------------------------
// Name:		~CController
// Description: None
// ----------------------------------------------------------------
NFramework::NInputKit::CController::~CController()
{
	RemoveController(this);
}

// ----------------------------------------------------------------
// Name:		AddEvent
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::CController::AddEvent(int Key, int Char, int Flags, int Value)
{
	SEvent Event;

	Event.m_Key = Key;
	Event.m_Char = Char;
	Event.m_Value = Value;
	Event.m_Flags = Flags;

	m_Events.PushBack(Event);
}

// ----------------------------------------------------------------
// Name:		GetEvent
// Description: None
// ----------------------------------------------------------------
bool NFramework::NInputKit::CController::GetEvent(SEvent &rEvent)
{
	if (m_Events.IsEmpty())
		return false;

	rEvent = m_Events.GetLast();
	m_Events.PopBack();

	return true;
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool NInputKit::Initialize()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
	glfwDisable(GLFW_AUTO_POLL_EVENTS);
	glfwSetKeyCallback(KeyCallback);
	glfwSetCharCallback(CharCallback);
	glfwSetMouseWheel(0);

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool NInputKit::Finalize()
{
	g_Controllers.Clear();

	return true;
}

// ----------------------------------------------------------------
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void NInputKit::Update(const CStepInfo &StepInfo)
{
	for (int i = 0; i < GLFW_KEY_LAST; i++)
	{
		if (g_KeyFlags[i] & FLAG_PRESSED)
			g_KeyFlags[i] &= ~FLAG_PRESSED;

		if (g_KeyFlags[i] & FLAG_RELEASED)
			g_KeyFlags[i] = 0;
	}

	for (int i = 0; i < 128; i++)
	{
		if (g_CharFlags[i] & FLAG_PRESSED)
			g_CharFlags[i] &= ~FLAG_PRESSED;

		if (g_CharFlags[i] & FLAG_RELEASED)
			g_CharFlags[i] = 0;
	}

	glfwPollEvents();

	for (int i = 0;  i < g_Controllers.GetSize(); i++)
		g_Controllers[i]->Update(StepInfo);

	glfwSetMouseWheel(0);
}

// ----------------------------------------------------------------
// Name:		AddController
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::AddController(CController *pController)
{
	if (g_Controllers.Insert(pController))
		pController->OnAdded();
}

// ----------------------------------------------------------------
// Name:		RemoveController
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::RemoveController(CController *pController)
{
	if (g_Controllers.Remove(pController))
		pController->OnRemoved();
}

// ----------------------------------------------------------------
// Name:		ShowMouseCursor
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::ShowSystemCursor()
{
	glfwEnable(GLFW_MOUSE_CURSOR);
}

// ----------------------------------------------------------------
// Name:		HideMouseCursor
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::HideSystemCursor()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
}
