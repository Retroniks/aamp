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
		EKey_Delete			= 0x2E,
		EKey_Insert			= 0x2D,
		EKey_Home			= 36,
		EKey_End			= 35,
		EKey_PageUp			= 33,
		EKey_PageDown		= 34,

		EKey_Backspace		= 0x08,
		EKey_Tab			= 0x09,
		EKey_Enter			= 0x0D,
		EKey_Shift			= 0x10,
		EKey_Control		= 0x11,
		EKey_Escape			= 0x1B,
		EKey_Space			= 0x20,

		EKey_LShift			= 0x10,
		EKey_RShift			= 0x10,
		EKey_LControl		= 0x11,
		EKey_RControl		= 0x11,
		EKey_LMenu			= 0xA4,
		EKey_RMenu			= 0xA5,

		EKey_LSpecial		= 0x5B,
		EKey_RSpecial		= 0x5C,

		EKey_Left			= 0x25,
		EKey_Up				= 0x26,
		EKey_Right			= 0x27,
		EKey_Down			= 0x28,

		EKey_Paragraph		= 0xDC,

		EKey_F1				= 0x70,
		EKey_F2				= 0x71,
		EKey_F3				= 0x72,
		EKey_F4				= 0x73,
		EKey_F5				= 0x74,
		EKey_F6				= 0x75,
		EKey_F7				= 0x76,
		EKey_F8				= 0x77,
		EKey_F9				= 0x78,
		EKey_F10			= 0x79,
		EKey_F11			= 0x7A,
		EKey_F12			= 0x7B,

		EMouseButton_Left	= 0x0,
		EMouseButton_Right,
		EMouseButton_Middle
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
