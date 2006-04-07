// ----------------------------------------------------------------
// File: inputkit_foolib.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <foo/ext/input/input.h>
#include <foo/ext/input/mouse.h>
#include <foo/ext/input/keyboard.h>
#include <framework/base/log.h>
#include <framework/func/timer.h>
#include "inputkit.h"

using namespace NFramework;

//
// Foolib Mouse
//
class CMouse_Foolib : public CInputKit::CMouse
{
public:
	int		GetMovementX()									const	{ return m_MovementX; }
	int		GetMovementY()									const	{ return m_MovementY; }
	bool	IsButtonDown(uint8 Button)						const	{ return NFoo::CInput::GetMouse().IsButtonPressed(Button); }
	bool	IsButtonPressed(uint8 Button)					const	{ return m_aButtonFlags[Button] & 1; }
	bool	IsButtonReleased(uint8 Button)					const	{ return m_aButtonFlags[Button] & 2; }
	bool	HasMoved()										const	{ return m_MovementX != 0 || m_MovementY != 0; }

	uint8	m_aButtonFlags[3];
	int16	m_MovementX;
	int16	m_MovementY;
};

//
// Foolib Keyboard
//
class CKeyboard_Foolib : public CInputKit::CKeyboard
{
public:
	bool	IsKeyDown(uint8 Key)							const	{ return NFoo::CInput::GetKeyboard().IsButtonPressed(Key); }
	bool	IsKeyPressed(uint8 Key)							const	{ return m_aKeyFlags[Key] & 1; }
	bool	IsKeyReleased(uint8 Key)						const	{ return m_aKeyFlags[Key] & 2; }
	bool	IsAsciiKeyPressed(uint8 Key)					const	{ return m_aKeyFlags[Key] & 4; }
	bool	IsAsciiKeyReleased(uint8 Key)					const	{ return m_aKeyFlags[Key] & 8; }

	uint8	m_aKeyFlags[256];
};

//
// Foolib Input Kit
//
class CInputKit_Foolib : public CInputKit
{
public:
	~CInputKit_Foolib() { Finalize(); }

	bool	Initialize();
	bool	Finalize();
	void	Update();

private:
//	CTimer				m_RepeatTimer;
//	uint16				m_RepeatKey;
//	fp32				m_RepeatTime;

	CMouse_Foolib*		m_pFooMouse;
	CKeyboard_Foolib*	m_pFooKeyboard;
};
MACRO_REGISTER_CLASS(CInputKit_Foolib, "framework/inputserver");

CInputKit* CInputKit::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CInputKit_Foolib::Initialize()
{
	CLog::Write("Starting Input Server\n");

	m_pMouse = m_pFooMouse = new CMouse_Foolib;
	m_pKeyboard = m_pFooKeyboard = new CKeyboard_Foolib;

	NFoo::CInput::InitDevice(NFoo::CInput::EDevice_Mouse);
	NFoo::CInput::InitDevice(NFoo::CInput::EDevice_Keyboard);
	NFoo::CInput::GetMouse().ResetAxis();
	NFoo::CInput::GetMouse().UseEvents(true);
	NFoo::CInput::GetKeyboard().UseEvents(true);

//	m_RepeatKey = 0;
	m_Started = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool CInputKit_Foolib::Finalize()
{
	if (!m_Started)
		return false;

	CLog::Write("Halting Input Server\n");

	m_pMouse = 0;
	m_pKeyboard = 0;
	SafeDelete(m_pFooMouse);
	SafeDelete(m_pFooKeyboard);

	m_Started = false;

	return true;
}

// ----------------------------------------------------------------
// Name:		Update
// Description: None
// ----------------------------------------------------------------
void CInputKit_Foolib::Update()
{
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
	if (m_RepeatKey && m_RepeatTimer.ElapsedSeconds_fp32() > 1)
	{
		m_RepeatTimer.Reset();
		m_pFooKeyboard->m_aKeyFlags[m_RepeatKey & 0xFF] |= 1;
		m_pFooKeyboard->m_aKeyFlags[m_RepeatKey >> 8] |= 4;
	}
	*/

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
}
