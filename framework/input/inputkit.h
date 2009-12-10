// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputkit.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_INPUTKIT
#define FRAMEWORK_INPUTKIT

#include <framework/base/base.h>
#include <framework/base/array.h>
#include <framework/math/vec2.h>

namespace NFramework
{
	class CString;
	class CStepInfo;

	// Keyboard buttons
	enum EKey
	{
		KEY_SPACE	= 0x20,
		KEY_ESC		= 0x100 + 1,
		KEY_F1,
		KEY_F2,
		KEY_F3,
		KEY_F4,
		KEY_F5,
		KEY_F6,
		KEY_F7,
		KEY_F8,
		KEY_F9,
		KEY_F10,
		KEY_F11,
		KEY_F12,
		KEY_UP		= 0x100 + 27,
		KEY_DOWN,
		KEY_LEFT,
		KEY_RIGHT,
		KEY_LSHIFT,
		KEY_RSHIFT,
		KEY_LCTRL,
		KEY_RCTRL,
		KEY_LALT,
		KEY_RALT,
		KEY_TAB,
		KEY_ENTER,
		KEY_BACKSPACE,
		KEY_INSERT,
		KEY_DELETE,
		KEY_PAGEUP,
		KEY_PAGEDOWN,
		KEY_HOME,
		KEY_END,
	};

	// Mouse buttons
	enum EMouseButton
	{
		MOUSEBUTTON_LEFT,
		MOUSEBUTTON_RIGHT,
		MOUSEBUTTON_MIDDLE,
		MOUSEBUTTON_EXT_BUTTON_1,
		MOUSEBUTTON_EXT_BUTTON_2,
		MOUSEBUTTON_EXT_BUTTON_3,
		MOUSEBUTTON_EXT_BUTTON_4,
		MOUSEBUTTON_EXT_BUTTON_5,
		MOUSEBUTTON_WHEEL,
		MOUSEBUTTON_MAX
	};

	// Flags
	enum EInputFlag
	{
		INPUTFLAG_DOWN		= 0x01,
		INPUTFLAG_PRESSED	= 0x02,
		INPUTFLAG_RELEASED	= 0x04,
		INPUTFLAG_REPEATED	= 0x08,
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CController
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CController
	{
	public:
		struct SEvent
		{
			int16		m_Key;			// Key code
			int16		m_Char;			// ASCII character (can be -1)
			int16		m_Value;		// Analog value (mouse wheel)
			int16		m_Flags;		// Flags
		};

	public:
		CController();
		virtual ~CController();
		virtual void 	OnAdd()						{ }
		virtual void 	OnRemove()					{ }
		virtual void 	Update(const CStepInfo &)	{ }

		void			ClearEvents()				{ m_Events.Clear(); }
		bool			GetEvent(SEvent &rEvent);

	protected:
		void			AddEvent(int Key, int Char, int Flags, int Value = 0);

	protected:
		TArray<SEvent>	m_Events;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CGamePad
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CGamePad : public CController
	{
		enum
		{
			MAX_AXES	= 16,
			MAX_BUTTONS	= 32,
		};
	public:
		CGamePad(int iGamePad);
		~CGamePad();

		void			OnAdd();
		void			OnRemove();
		void 			Update(const CStepInfo &);

		fp32			GetAxis(int iAxis) const;
		int				GetButton(int iButton) const;

		bool			IsConnected()	const { return m_bConnected;}
		int				GetNumAxes()	const { return m_nAxes; }
		int				GetNumButtons() const { return m_nButtons; }

	private:
		bool			m_bConnected;

		int 			m_nAxes;
		int 			m_nButtons;
		int 			m_iGamePad;

		fp32			m_Axes[MAX_AXES];
		uint8			m_Buttons[MAX_BUTTONS];
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMouse
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMouse : public CController
	{
	public:
		CMouse();

		void			OnAdd();
		void			Update(const CStepInfo &);

		bool			HasMoved()								const	{ return m_MovementX != 0 || m_MovementY != 0; }
		ivec2			GetMovement()							const	{ return ivec2(m_MovementX, m_MovementY); }
		bool			IsButtonDown(EMouseButton Button)		const;
		bool			IsButtonPressed(EMouseButton Button)	const;
		bool			IsButtonReleased(EMouseButton Button)	const;
		bool			IsAnyButtonPressed()					const;
		ivec2			GetCursorPosition()						const;
		void			SetButtonEvents(bool b);

	private:
		bool			m_bButtonEvents;
		uint8			m_ButtonFlags[MOUSEBUTTON_MAX];
		int16			m_OldX;
		int16			m_OldY;
		int16			m_MovementX;
		int16			m_MovementY;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CKeyboard
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CKeyboard : public CController
	{
	public:
		CKeyboard();

		void			Update(const CStepInfo &);

		bool			IsKeyDown(int Key)				const;
		bool			IsKeyPressed(int Key)			const;
		bool			IsKeyReleased(int Key)			const;

		void			SetKeyRepeat(bool b);
		void			SetKeyEvents(bool b);
		void			SetCharEvents(bool b);
		void			SetKeyRepeatRate(fp32 t);
		void			SetKeyRepeatDelay(fp32 t);

	private:
		bool			m_bKeyReapat;
		bool			m_bKeyEvents;
		bool			m_bCharEvents;

		// Key repeat
		fp32			m_TimeLeft;
		fp32			m_KeyRepeatRate;
		fp32			m_KeyRepeatDelay;
		int				m_LastPressedKey;
		int				m_LastPressedChar;
	};

	namespace NInputKit
	{
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		// Class:		CInputDevice
		// Description: N/A
		// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
		class CInputKit
		{
		public:
			bool Initialize();
			bool Finalize();
			void Update(const CStepInfo &);
			void AddController(CController *);
			void RemoveController(CController *);

			EKey TranslateKey(const CString &pName);

			void ShowSystemCursor();
			void HideSystemCursor();

		private:
		};

		// Functions
		bool Initialize();
		bool Finalize();
		void Update(const CStepInfo &);
		void AddController(CController *);
		void RemoveController(CController *);

		int TranslateKey(const CString &Name);

		void ShowSystemCursor();
		void HideSystemCursor();
	};
}

#endif
