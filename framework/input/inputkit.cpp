// ----------------------------------------------------------------
// File: inputkit_foolib.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log.h>
#include "inputkit.h"

using namespace NFramework;

CInputKit* CInputKit::ms_pInstance = 0x0;

int CInputKit::CMouse::GetMovementX()						const	{ return m_MovementX; }
int CInputKit::CMouse::GetMovementY()						const	{ return m_MovementY; }
bool CInputKit::CMouse::IsButtonDown(uint8 Button)			const	{ return false;/*NFoo::CInput::GetMouse().IsButtonPressed(Button);*/ }
bool CInputKit::CMouse::IsButtonPressed(uint8 Button)		const	{ return (m_aButtonFlags[Button] & 1) != 0; }
bool CInputKit::CMouse::IsButtonReleased(uint8 Button)		const	{ return (m_aButtonFlags[Button] & 2) != 0; }
bool CInputKit::CMouse::HasMoved()							const	{ return m_MovementX != 0 || m_MovementY != 0; }

bool CInputKit::CKeyboard::IsKeyDown(uint8 Key)				const	{ return false;/*NFoo::CInput::GetKeyboard().IsButtonPressed(Key);*/ }
bool CInputKit::CKeyboard::IsKeyPressed(uint8 Key)			const	{ return (m_aKeyFlags[Key] & 1) != 0; }
bool CInputKit::CKeyboard::IsKeyReleased(uint8 Key)			const	{ return (m_aKeyFlags[Key] & 2) != 0; }
bool CInputKit::CKeyboard::IsAsciiKeyPressed(uint8 Key)		const	{ return (m_aKeyFlags[Key] & 4) != 0; }
bool CInputKit::CKeyboard::IsAsciiKeyReleased(uint8 Key)	const	{ return (m_aKeyFlags[Key] & 8) != 0; }

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CInputKit::Initialize()
{
	/*
	NFoo::CInput::InitDevice(NFoo::CInput::EDevice_Mouse);
	NFoo::CInput::InitDevice(NFoo::CInput::EDevice_Keyboard);
	NFoo::CInput::GetMouse().ResetAxis();
	NFoo::CInput::GetMouse().UseEvents(true);
	NFoo::CInput::GetKeyboard().UseEvents(true);
	*/

//	m_RepeatKey = 0;
	m_Started = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool CInputKit::Finalize()
{
	if (!m_Started)
		return false;

	m_Started = false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CInputKit::Update()
{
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
