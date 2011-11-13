// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputdrv.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/drv/drv.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/smartptr.h>
#include <framework/base/math/vec2.h>

class FString;
class FStepInfo;

// Keyboard buttons
enum FKey
{
	F_INPUT_KEY_SPACE		= 0x20,
	F_INPUT_KEY_ESC			= 0x100 + 1,
	F_INPUT_KEY_F1,
	F_INPUT_KEY_F2,
	F_INPUT_KEY_F3,
	F_INPUT_KEY_F4,
	F_INPUT_KEY_F5,
	F_INPUT_KEY_F6,
	F_INPUT_KEY_F7,
	F_INPUT_KEY_F8,
	F_INPUT_KEY_F9,
	F_INPUT_KEY_F10,
	F_INPUT_KEY_F11,
	F_INPUT_KEY_F12,
	F_INPUT_KEY_UP			= 0x100 + 27,
	F_INPUT_KEY_DOWN,
	F_INPUT_KEY_LEFT,
	F_INPUT_KEY_RIGHT,
	F_INPUT_KEY_LSHIFT,
	F_INPUT_KEY_RSHIFT,
	F_INPUT_KEY_LCTRL,
	F_INPUT_KEY_RCTRL,
	F_INPUT_KEY_LALT,
	F_INPUT_KEY_RALT,
	F_INPUT_KEY_TAB,
	F_INPUT_KEY_ENTER,
	F_INPUT_KEY_BACKSPACE,
	F_INPUT_KEY_INSERT,
	F_INPUT_KEY_DELETE,
	F_INPUT_KEY_PAGEUP,
	F_INPUT_KEY_PAGEDOWN,
	F_INPUT_KEY_HOME,
	F_INPUT_KEY_END,
};

// Mouse buttons
enum FMouseButton
{
	F_INPUT_MB_LEFT,
	F_INPUT_MB_RIGHT,
	F_INPUT_MB_MIDDLE,
	F_INPUT_MB_EXT_BUTTON_1,
	F_INPUT_MB_EXT_BUTTON_2,
	F_INPUT_MB_EXT_BUTTON_3,
	F_INPUT_MB_EXT_BUTTON_4,
	F_INPUT_MB_EXT_BUTTON_5,
	F_INPUT_MB_WHEEL,
	F_INPUT_MB_MAX
};

// Flags
enum FInputFlag
{
	F_INPUT_FLAG_DOWN		= F_BIT(0),
	F_INPUT_FLAG_PRESSED	= F_BIT(1),
	F_INPUT_FLAG_RELEASED	= F_BIT(2),
	F_INPUT_FLAG_REPEATED	= F_BIT(3),
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputDevice
{
public:
	struct LEvent
	{
		int16		m_Key;			// Key code
		int16		m_Char;			// ASCII character (can be -1)
		int16		m_Value;		// Analog value (mouse wheel)
		int16		m_Flags;		// Flags
	};

public:
	virtual ~FInputDevice();
	virtual void 	OnAdd()						{ }
	virtual void 	OnRemove()					{ }
	virtual void 	Update(const FStepInfo&)	{ }

	void			ClearEvents()				{ m_Events.Clear(); }
	bool			GetEvent(LEvent& rEvent);

protected:
	void			AddEvent(int Key, int Char, int Flags, int Value = 0);

protected:
	FArray<LEvent>	m_Events;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CGamePad
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CGamePad : public FInputDevice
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
	void 			Update(const FStepInfo&);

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
class CMouse : public FInputDevice
{
public:
	CMouse();

	void			OnAdd();
	void			Update(const FStepInfo&);

	bool			HasMoved()								const	{ return m_MovementX != 0 || m_MovementY != 0; }
	ivec2			GetMovement()							const	{ return ivec2(m_MovementX, m_MovementY); }
	vec2			GetMovementf()							const	{ return vec2((fp32)m_MovementX, (fp32)m_MovementY); }
	bool			IsButtonDown(FMouseButton Button)		const;
	bool			IsButtonPressed(FMouseButton Button)	const;
	bool			IsButtonReleased(FMouseButton Button)	const;
	bool			IsAnyButtonPressed()					const;
	ivec2			GetCursorPosition()						const;
	void			SetButtonEvents(bool b);

private:
	bool			m_bButtonEvents;
	uint8			m_ButtonFlags[F_INPUT_MB_MAX];
	int16			m_OldX;
	int16			m_OldY;
	int16			m_MovementX;
	int16			m_MovementY;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CKeyboard
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class CKeyboard : public FInputDevice
{
public:
	CKeyboard();

	void			Update(const FStepInfo&);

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputDriver
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputDriver : public FDeviceDriver
{
public:
	virtual void AddDevice(const FSharedPtr<FInputDevice> &);
	virtual void RemoveDevice(const FSharedPtr<FInputDevice> &);

private:
	FArray< FWeakPtr<FInputDevice> > m_Devices;
};




namespace NInputKit
{
// Functions
bool Initialize();
bool Finalize();
void Update(const FStepInfo&);
void AddController(FInputDevice*);
void RemoveController(FInputDevice*);

int TranslateKey(const FString& Name);

void ShowSystemCursor();
void HideSystemCursor();
};
