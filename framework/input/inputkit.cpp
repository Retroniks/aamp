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
	TVector<NInputKit::CController*> g_Controllers;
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
				AddEvent(i, -1, SEvent::FLAG_PRESSED);;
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
				AddEvent(i, -1, SEvent::FLAG_RELEASED);;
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

// ----------------------------------------------------------------
// Keyboard
// ----------------------------------------------------------------
NFramework::NInputKit::CKeyboardController::CKeyboardController()
{
	MemFill(m_KeyFlags, 0, sizeof (m_KeyFlags));
}

void NFramework::NInputKit::CKeyboardController::Update()
{
	for (int i = 0; i < MAX_KEYS; i++)
	{
		int status = glfwGetKey(i);

		if (status == GLFW_PRESS)
		{
			if (m_KeyFlags[i] & FLAG_DOWN)
			{
				AddEvent(i, i, SEvent::FLAG_PRESSED);;
				m_KeyFlags[i] &= ~FLAG_PRESSED;
			}
			else
				m_KeyFlags[i] |= FLAG_PRESSED;

			m_KeyFlags[i] |= FLAG_DOWN;
		}
		else
		{
			if (m_KeyFlags[i] & FLAG_DOWN)
			{
				AddEvent(i, i, SEvent::FLAG_RELEASED);;
				m_KeyFlags[i] |= FLAG_RELEASED;
			}
			else
				m_KeyFlags[i] &= ~FLAG_RELEASED;

			m_KeyFlags[i] &= ~FLAG_DOWN;
		}
	}
}

bool NInputKit::CKeyboardController::IsKeyDown(int Key) const
{
	Assert(Key < MAX_KEYS);
	return (m_KeyFlags[Key] & FLAG_DOWN) != 0;
}

bool NInputKit::CKeyboardController::IsKeyPressed(int Key) const
{
	Assert(Key < MAX_KEYS);
	return (m_KeyFlags[Key] & FLAG_PRESSED) != 0;
}

bool NInputKit::CKeyboardController::IsKeyReleased(int Key) const
{
	Assert(Key < MAX_KEYS);
	return (m_KeyFlags[Key] & FLAG_RELEASED) != 0;
}



// ----------------------------------------------------------------
// Name:		CController
// Description: None
// ----------------------------------------------------------------
NFramework::NInputKit::CController::CController() : m_UseEvents(false)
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
void NFramework::NInputKit::CController::AddEvent(int Key, int Char, SEvent::EEventFlags Flags)
{
	if (m_UseEvents)
	{
		SEvent Event;

		Event.m_Key = Key;
		Event.m_Char = Char;
		Event.m_Flags = Flags;

		m_Events.InsertLast(Event);
	}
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
// Name:		EnableEvents
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::CController::EnableEvents()
{
	m_Events.Clear();
	m_UseEvents = true;
}

// ----------------------------------------------------------------
// Name:		DisableEvents
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::CController::DisableEvents()
{
	m_Events.Clear();
	m_UseEvents = false;
}



// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool NInputKit::Initialize()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
	glfwPollEvents();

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
