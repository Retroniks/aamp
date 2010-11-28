// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputkit.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_INPUTKIT
#define FRAMEWORK_INPUTKIT

#include <framework/base/array.h>
#include <framework/base/smartptr.h>
#include <framework/math/vec2.h>

class FString;
class FStepInfo;

// Keyboard buttons
enum FKey
{
	FKEY_SPACE		= 0x20,
	FKEY_ESC		= 0x100 + 1,
	FKEY_F1,
	FKEY_F2,
	FKEY_F3,
	FKEY_F4,
	FKEY_F5,
	FKEY_F6,
	FKEY_F7,
	FKEY_F8,
	FKEY_F9,
	FKEY_F10,
	FKEY_F11,
	FKEY_F12,
	FKEY_UP			= 0x100 + 27,
	FKEY_DOWN,
	FKEY_LEFT,
	FKEY_RIGHT,
	FKEY_LSHIFT,
	FKEY_RSHIFT,
	FKEY_LCTRL,
	FKEY_RCTRL,
	FKEY_LALT,
	FKEY_RALT,
	FKEY_TAB,
	FKEY_ENTER,
	FKEY_BACKSPACE,
	FKEY_INSERT,
	FKEY_DELETE,
	FKEY_PAGEUP,
	FKEY_PAGEDOWN,
	FKEY_HOME,
	FKEY_END,
};

// Mouse buttons
enum FMouseButton
{
	FMOUSEBUTTON_LEFT,
	FMOUSEBUTTON_RIGHT,
	FMOUSEBUTTON_MIDDLE,
	FMOUSEBUTTON_EXT_BUTTON_1,
	FMOUSEBUTTON_EXT_BUTTON_2,
	FMOUSEBUTTON_EXT_BUTTON_3,
	FMOUSEBUTTON_EXT_BUTTON_4,
	FMOUSEBUTTON_EXT_BUTTON_5,
	FMOUSEBUTTON_WHEEL,
	FMOUSEBUTTON_MAX
};

// Flags
enum FInputFlag
{
	FINPUTFLAG_DOWN		= 0x01,
	FINPUTFLAG_PRESSED	= 0x02,
	FINPUTFLAG_RELEASED	= 0x04,
	FINPUTFLAG_REPEATED	= 0x08,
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
	uint8			m_ButtonFlags[FMOUSEBUTTON_MAX];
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
class FInputDriver// : public FDeviceDriver
{
public:
	void AddDevice(const FSharedPtr<FInputDevice> &);
	void RemoveDevice(const FSharedPtr<FInputDevice> &);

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

#endif
