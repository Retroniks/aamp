// ----------------------------------------------------------------
// File: inputkit_foolib.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glfw/include/GL/glfw.h>
#include <framework/base/libc.h>
#include <framework/base/vector.h>
#include "inputkit.h"

using namespace NFramework;

namespace
{
	uint8 g_KeyFlags[GLFW_KEY_LAST];
	uint8 g_AsciiKeyFlags[128];

	TVector<NInputKit::CController*> g_Controllers;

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
			g_AsciiKeyFlags[Char] = NInputKit::FLAG_PRESSED | NInputKit::FLAG_DOWN;
		else
			g_AsciiKeyFlags[Char] = NInputKit::FLAG_RELEASED;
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

	MemFill(m_ButtonFlags, 0, sizeof (m_ButtonFlags));
}

void NFramework::NInputKit::CMouseController::OnAdded()
{
	int x, y;
	glfwGetMousePos(&x, &y);

	m_OldX = x;
	m_OldY = y;	
}

void NFramework::NInputKit::CMouseController::Update()
{
	int x, y;
	glfwGetMousePos(&x, &y);

	m_MovementX = x - m_OldX;
	m_MovementY = y - m_OldY;
	m_OldX = x;
	m_OldY = y;	

	// Button status
	for (int i = 0; i < MAX_BUTTONS; i++)
	{
		int status = glfwGetMouseButton(i);

		if (status == GLFW_PRESS)
		{
			if (m_ButtonFlags[i] & FLAG_DOWN)
			{
				if (m_UseButtonEvents)
					AddEvent(i, -1, FLAG_PRESSED);;
				m_ButtonFlags[i] &= ~FLAG_PRESSED;
			}
			else
				m_ButtonFlags[i] |= FLAG_PRESSED;

			m_ButtonFlags[i] |= FLAG_DOWN;
		}
		else
		{
			if (m_ButtonFlags[i] & FLAG_DOWN)
			{
				if (m_UseButtonEvents)
					AddEvent(i, -1, FLAG_RELEASED);;
				m_ButtonFlags[i] |= FLAG_RELEASED;
			}
			else
				m_ButtonFlags[i] &= ~FLAG_RELEASED;

			m_ButtonFlags[i] &= ~FLAG_DOWN;
		}
	}
}

bool NInputKit::CMouseController::IsButtonDown(int Button) const
{
	Assert(Button < MAX_BUTTONS);
	return (m_ButtonFlags[Button] & FLAG_DOWN) != 0;
}

bool NInputKit::CMouseController::IsButtonPressed(int Button) const
{
	Assert(Button < MAX_BUTTONS);
	return (m_ButtonFlags[Button] & FLAG_PRESSED) != 0;
}

bool NInputKit::CMouseController::IsButtonReleased(int Button) const
{
	Assert(Button < MAX_BUTTONS);
	return (m_ButtonFlags[Button] & FLAG_RELEASED) != 0;
}

void NFramework::NInputKit::CMouseController::UseButtonEvents(bool b)
{
	m_Events.Clear();
	m_UseButtonEvents = b;
}

// ----------------------------------------------------------------
// Keyboard
// ----------------------------------------------------------------
NFramework::NInputKit::CKeyboardController::CKeyboardController()
{
	MemFill(g_KeyFlags, 0, sizeof (g_KeyFlags));
}

void NFramework::NInputKit::CKeyboardController::Update()
{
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
			if (g_AsciiKeyFlags[i] & FLAG_PRESSED)
				AddEvent(-1, i, FLAG_PRESSED);
			else if (g_AsciiKeyFlags[i] & FLAG_RELEASED)
				AddEvent(-1, i, FLAG_RELEASED);
		}
	}
}

bool NInputKit::CKeyboardController::IsKeyDown(int Key) const
{
	Assert(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & FLAG_DOWN) != 0;
}

bool NInputKit::CKeyboardController::IsKeyPressed(int Key) const
{
	Assert(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & FLAG_PRESSED) != 0;
}

bool NInputKit::CKeyboardController::IsKeyReleased(int Key) const
{
	Assert(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & FLAG_RELEASED) != 0;
}

void NFramework::NInputKit::CKeyboardController::UseKeyEvents(bool b)
{
	m_Events.Clear();
	m_KeyEvents = b;
}

void NFramework::NInputKit::CKeyboardController::UseCharEvents(bool b)
{
	m_Events.Clear();
	m_CharEvents = b;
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
void NFramework::NInputKit::CController::AddEvent(int Key, int Char, EFlags Flags)
{
	SEvent Event;

	Event.m_Key = Key;
	Event.m_Char = Char;
	Event.m_Flags = Flags;

	m_Events.InsertLast(Event);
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
	m_Events.EraseLast();

	return true;
}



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

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool NInputKit::Finalize()
{
	return true;
}

// ----------------------------------------------------------------
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void NInputKit::Update()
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
		if (g_AsciiKeyFlags[i] & FLAG_PRESSED)
			g_AsciiKeyFlags[i] &= ~FLAG_PRESSED;

		if (g_AsciiKeyFlags[i] & FLAG_RELEASED)
			g_AsciiKeyFlags[i] = 0;
	}

	glfwPollEvents();

	for (int i = 0;  i < g_Controllers.GetLength(); i++)
		g_Controllers[i]->Update();
}

// ----------------------------------------------------------------
// Name:		AddController
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::AddController(CController *pController)
{
	if (g_Controllers.InsertUniqueLast(pController) == g_Controllers.GetLength()-1)
		pController->OnAdded();
}

// ----------------------------------------------------------------
// Name:		RemoveController
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::RemoveController(CController *pController)
{
	if (g_Controllers.EraseElement(pController))
		pController->OnRemoved();
}
