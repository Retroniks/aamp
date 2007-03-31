// ----------------------------------------------------------------
// File: inputkit.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_INPUTKIT
#define FRAMEWORK_INPUTKIT

#include <foo/func/classregistry.h>

namespace NFramework
{
	enum
	{
		KEY_DELETE			= 0x2E,
		KEY_INSERT			= 0x2D,
		KEY_HOME			= 36,
		KEY_END				= 35,
		KEY_PAGEUP			= 33,
		KEY_PAGEDOWN		= 34,

		KEY_BACKSPACE		= 0x08,
		KEY_TAB				= 0x09,
		KEY_ENTER			= 0x0D,
		KEY_SHIFT			= 0x10,
		KEY_CONTROL			= 0x11,
		KEY_ESCAPE			= 0x1B,
		KEY_SPACE			= 0x20,

		KEY_LSHIFT			= 0x10,
		KEY_RSHIFT			= 0x10,
		KEY_LCONTROL		= 0x11,
		KEY_RCONTROL		= 0x11,
		KEY_LMENU			= 0xA4,
		KEY_RMENU			= 0xA5,

		KEY_LSPECIAL		= 0x5B,
		KEY_RSPECIAL		= 0x5C,

		KEY_LEFT			= 0x25,
		KEY_UP				= 0x26,
		KEY_RIGHT			= 0x27,
		KEY_DOWN			= 0x28,

		KEY_PARAGRAPH		= 0xDC,

		KEY_F1				= 0x70,
		KEY_F2				= 0x71,
		KEY_F3				= 0x72,
		KEY_F4				= 0x73,
		KEY_F5				= 0x74,
		KEY_F6				= 0x75,
		KEY_F7				= 0x76,
		KEY_F8				= 0x77,
		KEY_F9				= 0x78,
		KEY_F10				= 0x79,
		KEY_F11				= 0x7A,
		KEY_F12				= 0x7B,

		MB_LEFT				= 0x0,
		MB_RIGHT,
		MB_MIDDLE
	};

	//
	// Abstract Input Kit
	//
	class CInputKit : public NFoo::NClassRegistry::CClass
	{
	public:
		//
		// Mouse
		//
		class CMouse
		{
		public:
			virtual int				GetMovementX()											const	pure;
			virtual int				GetMovementY()											const	pure;
			virtual bool			IsButtonDown(uint8 Button)								const	pure;
			virtual bool			IsButtonPressed(uint8 Button)							const	pure;
			virtual bool			IsButtonReleased(uint8 Button)							const	pure;
			virtual bool			HasMoved()												const	pure;
		};

		//
		// Keyboard
		//
		class CKeyboard
		{
		public:
			virtual bool			IsKeyDown(uint8 Key)									const	pure;
			virtual bool			IsKeyPressed(uint8 Key)									const	pure;
			virtual bool			IsKeyReleased(uint8 Key)								const	pure;
			virtual bool			IsAsciiKeyPressed(uint8 Key)							const	pure;
			virtual bool			IsAsciiKeyReleased(uint8 Key)							const	pure;
		};

		CInputKit() : m_Started(false)																{ ms_pInstance = this; }
		virtual ~CInputKit()																		{ ms_pInstance = 0x0; }

		virtual bool				Initialize()													pure;
		virtual bool				Finalize()														pure;
		virtual void				Update()														pure;

		virtual const CMouse&		GetMouse()												const	{ return *m_pMouse; }
		virtual const CKeyboard&	GetKeyboard()											const	{ return *m_pKeyboard; }
		static CInputKit&			GetInstance()													{ return *ms_pInstance; }
		static CInputKit*			Create()														{ return (CInputKit*)NFoo::NClassRegistry::CreateByTag("framework/inputserver"); }

	protected:
		bool						m_Started;
		CMouse*						m_pMouse;
		CKeyboard*					m_pKeyboard;

	private:
		static CInputKit*			ms_pInstance;
	};
}

#endif
