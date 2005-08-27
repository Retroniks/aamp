// ----------------------------------------------------------------
// File: inputserver_foolib.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <foo/ext/input/input.h>
#include <foo/ext/input/mouse.h>
#include <foo/ext/input/keyboard.h>
#include <framework/base/log.h>
#include <framework/func/timer.h>
#include "inputserver.h"

using namespace NFramework;

//
// Foolib Mouse
//
class CMouse_Foolib : public IInputServer::CMouse
{
public:
	int		MovementX()										const	{ return m_MovementX; }
	int		MovementY()										const	{ return m_MovementY; }
	bool	IsButtonDown(uint8 _Button)						const	{ return NFoo::CInput::GetMouse().IsButtonPressed(_Button); }
	bool	IsButtonPressed(uint8 _Button)					const	{ return m_aButtonFlags[_Button] & 1; }
	bool	IsButtonReleased(uint8 _Button)					const	{ return m_aButtonFlags[_Button] & 2; }

//	bool	m_Repeating;
	uint8	m_aButtonFlags[3];
	int16	m_MovementX;
	int16	m_MovementY;
};

//
// Foolib Keyboard
//
class CKeyboard_Foolib : public IInputServer::CKeyboard
{
public:
	bool	IsKeyDown(uint8 _Key)							const	{ return NFoo::CInput::GetKeyboard().IsButtonPressed(_Key); }
	bool	IsKeyPressed_Ascii(uint8 _Key)					const	{ return m_aKeyFlags[_Key] & 1; }
	bool	IsKeyPressed_ScanCode(uint8 _Key)				const	{ return m_aKeyFlags[_Key] & 4; }
	bool	IsKeyReleased_Ascii(uint8 _Key)					const	{ return m_aKeyFlags[_Key] & 2; }
	bool	IsKeyReleased_ScanCode(uint8 _Key)				const	{ return m_aKeyFlags[_Key] & 8; }

	uint8	m_aKeyFlags[256];
};

//
// Foolib Input Server
//
class CInputServer_Foolib : public IInputServer
{
public:
	~CInputServer_Foolib() { Halt(); }

	bool	Start();
	bool	Halt();
	void	Update();

private:
//	CTimer				m_RepeatTimer;
//	uint16				m_RepeatKey;
//	fp32				m_RepeatTime;

	CMouse_Foolib*		m_pFooMouse;
	CKeyboard_Foolib*	m_pFooKeyboard;
};
MACRO_REGISTER_CLASS(CInputServer_Foolib, "framework/inputserver");

IInputServer* IInputServer::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
bool CInputServer_Foolib::Start()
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
// Name:		Halt
// Description: None
// ----------------------------------------------------------------
bool CInputServer_Foolib::Halt()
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
void CInputServer_Foolib::Update()
{
	// Keyboard
	NFoo::MemorySet(m_pFooKeyboard->m_aKeyFlags, 0, 256);

	while (NFoo::CInput::GetKeyboard().NumEvents() > 0)
	{
		NFoo::CInput::CEvent Event = NFoo::CInput::GetKeyboard().GetEvent();

		if (Event.m_Pressed)
		{
			m_pFooKeyboard->m_aKeyFlags[(uint8)Event.m_Char] |= 1;
			m_pFooKeyboard->m_aKeyFlags[Event.m_Key] |= 4;

//			m_RepeatTimer.Reset();
//			m_RepeatKey = Event.m_Key << 8 | (uint8)Event.m_Char;
		}
		else
		{
//			m_RepeatKey = 0;
			m_pFooKeyboard->m_aKeyFlags[(uint8)Event.m_Char] |= 2;
			m_pFooKeyboard->m_aKeyFlags[Event.m_Key] |= 8;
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
