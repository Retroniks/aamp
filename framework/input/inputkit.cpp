// ----------------------------------------------------------------
// File: inputkit_foolib.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <glfw/include/GL/glfw.h>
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
int NInputKit::CMouseController::GetMovementX()							const	{ return m_MovementX; }
int NInputKit::CMouseController::GetMovementY()							const	{ return m_MovementY; }
bool NInputKit::CMouseController::IsButtonDown(uint8 Button)			const	{ return false;/*NFoo::CInput::GetMouse().IsButtonPressed(Button);*/ }
bool NInputKit::CMouseController::IsButtonPressed(uint8 Button)			const	{ return (m_aButtonFlags[Button] & 1) != 0; }
bool NInputKit::CMouseController::IsButtonReleased(uint8 Button)		const	{ return (m_aButtonFlags[Button] & 2) != 0; }
bool NInputKit::CMouseController::HasMoved()							const	{ return m_MovementX != 0 || m_MovementY != 0; }

void NFramework::NInputKit::CMouseController::Update()
{

}

// ----------------------------------------------------------------
// Keyboard
// ----------------------------------------------------------------
bool NInputKit::CKeyboardController::IsKeyDown(uint8 Key)				const	{ return false;/*NFoo::CInput::GetKeyboard().IsButtonPressed(Key);*/ }
bool NInputKit::CKeyboardController::IsKeyPressed(uint8 Key)			const	{ return (m_aKeyFlags[Key] & 1) != 0; }
bool NInputKit::CKeyboardController::IsKeyReleased(uint8 Key)			const	{ return (m_aKeyFlags[Key] & 2) != 0; }
bool NInputKit::CKeyboardController::IsAsciiKeyPressed(uint8 Key)		const	{ return (m_aKeyFlags[Key] & 4) != 0; }
bool NInputKit::CKeyboardController::IsAsciiKeyReleased(uint8 Key)		const	{ return (m_aKeyFlags[Key] & 8) != 0; }

void NFramework::NInputKit::CKeyboardController::Update()
{
	for (int i = 0; i < 256; i++)
	{
		m_aKeyFlags[i] = glfwGetKey(i) ? 0xFFFFFFFF : 0;
	}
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
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool NInputKit::Initialize()
{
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

	/*
	// Keyboard
	NFoo::MemorySet(m_pFooKeyboard->m_aKeyFlags, 0, 256);

	while (NFoo::CInput::GetKeyboard().NumEvents() > 0)
	{
		NFoo::CInput::CEvent Event = NFoo::CInput::GetKeyboard().GetEvent();

		if (Event.m_Pressed)
		{
			// Press
			m_pFooKeyboard->m_aKeyFlags[Event.m_Key] |= 1;
			m_pFooKeyboard->m_aKeyFlags[(uint8)Event.m_Char] |= 4;
		}
		else
		{
			// Release
			m_pFooKeyboard->m_aKeyFlags[Event.m_Key] |= 2;
			m_pFooKeyboard->m_aKeyFlags[(uint8)Event.m_Char] |= 8;
		}
	}
	/*

	/*
	if (m_RepeatKey && m_RepeatTimer.ElapsedSeconds_fp32() > 1)
	{
		m_RepeatTimer.Reset();
		m_pFooKeyboard->m_aKeyFlags[m_RepeatKey & 0xFF] |= 1;
		m_pFooKeyboard->m_aKeyFlags[m_RepeatKey >> 8] |= 4;
	}
	*/

	/*
	// Mouse
	NFoo::MemorySet(m_pFooMouse->m_aButtonFlags, 0, 3);

	while (NFoo::CInput::GetMouse().NumEvents() > 0)
	{
		NFoo::CInput::CEvent Event = NFoo::CInput::GetMouse().GetEvent();

		if (Event.m_Pressed)
			m_pFooMouse->m_aButtonFlags[Event.m_Key] |= 1;
		else
			m_pFooMouse->m_aButtonFlags[Event.m_Key] |= 2;
	}

	m_pFooMouse->m_MovementX = NFoo::CInput::GetMouse().MovementX();
	m_pFooMouse->m_MovementY = NFoo::CInput::GetMouse().MovementY();
	NFoo::CInput::GetMouse().ResetAxis();
	*/
}

// ----------------------------------------------------------------
// Name:		AddController
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::AddController(CController *pController)
{
	pController->Update();
	g_Controllers.InsertLast(pController);
}

// ----------------------------------------------------------------
// Name:		RemoveController
// Description: None
// ----------------------------------------------------------------
void NFramework::NInputKit::RemoveController(CController *pController)
{
	g_Controllers.EraseElement(pController);
}
