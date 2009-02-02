// ----------------------------------------------------------------
// File: inputkit.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef FRAMEWORK_INPUTKIT
#define FRAMEWORK_INPUTKIT

#include <framework/base/base.h>
#include <framework/base/array.h>
#include <framework/math/vec2.h>

namespace NFramework
{
	class CStepInfo;

	namespace NInputKit
	{
		enum EKey
		{
			KEY_SPACE			= 0x20,
			KEY_ESC				= 0x100 + 1,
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

			KEY_UP				= 0x100 + 27,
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

		enum EMouseButton
		{
			MB_LEFT,
			MB_RIGHT,
			MB_MIDDLE,
			MB_EXT_BUTTON_1,
			MB_EXT_BUTTON_2,
			MB_EXT_BUTTON_3,
			MB_EXT_BUTTON_4,
			MB_EXT_BUTTON_5,
			MB_WHEEL
		};

		enum EFlag
		{
			FLAG_DOWN		= 0x1,
			FLAG_PRESSED	= 0x2,
			FLAG_RELEASED	= 0x4
		};

		// Abstract controller
		class CController
		{
		public:
			struct SEvent
			{
				int			m_Key;			// Key code
				int			m_Char;			// ASCII character (can be -1)
				int			m_Value;		// Analog value (mouse wheel)
				int			m_Flags;		// Flags
			};

		public:
			CController();
			virtual ~CController();
			virtual void 	OnAdded()					{ }
			virtual void 	OnRemoved()					{ }
			virtual void 	Update(const CStepInfo &)	{ }

			void			ClearEvents()				{ m_Events.Clear(); }
			bool			GetEvent(SEvent &rEvent);

		protected:
			void			AddEvent(int Key, int Char, int Flags, int Value = 0);

		protected:
			TArray<SEvent>	m_Events;
		};

		// Mouse
		class CMouseController : public CController
		{
			enum
			{
				MAX_BUTTONS	= 8
			};

		public:
			CMouseController();

			void			OnAdded();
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
			bool			m_ButtonEvents;
			uint8			m_ButtonFlags[MAX_BUTTONS];
			int16			m_OldX;
			int16			m_OldY;
			int16			m_MovementX;
			int16			m_MovementY;

//			int32 padd[1024];
		};

		// Keyboard
		class CKeyboardController : public CController
		{
			enum
			{
				FLAG_DOWN	= 1
			};

		public:
			CKeyboardController();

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
			bool			m_KeyReapat;
			bool			m_KeyEvents;
			bool			m_CharEvents;

			// Key repeat
			fp32			m_TimeLeft;
			fp32			m_KeyRepeatRate;
			fp32			m_KeyRepeatDelay;
			int				m_LastPressedKey;
			int				m_LastPressedChar;
		};

		// Functions
		bool Initialize();
		bool Finalize();
		void Update(const CStepInfo &);
		void AddController(CController *);
		void RemoveController(CController *);

		void ShowSystemCursor();
		void HideSystemCursor();
	};
}

#endif
