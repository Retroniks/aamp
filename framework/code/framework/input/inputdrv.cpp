// ----------------------------------------------------------------
// File: inputdrv.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/time/stepinfo.h>
#include "inputdrv.h"

static constexpr FDuration INPUT_REPEAT_RATE	= FDuration::FromMillisecondsI64(25);
static constexpr FDuration INPUT_REPEAT_DELAY	= FDuration::FromMillisecondsI64(300);

// ----------------------------------------------------------------
// Struct:		FInputScanCodeName
// Description:	N/A
// ----------------------------------------------------------------
struct FInputScanCodeName
{
	FInputScanCode m_ScanCode;
	const char* m_pName;
};

// Table for translating between scancode and name
FInputScanCodeName g_ScanCodeTable[] =
{
	{ F_INPUT_MOUSE_0,				"mouse0" },
	{ F_INPUT_MOUSE_1,				"mouse1" },
	{ F_INPUT_MOUSE_2,				"mouse2" },
	{ F_INPUT_MOUSE_3,				"mouse3" },
	{ F_INPUT_MOUSE_4,				"mouse4" },
	{ F_INPUT_MOUSE_5,				"mouse5" },
	{ F_INPUT_MOUSE_6,				"mouse6" },
	{ F_INPUT_MOUSE_7,				"mouse7" },
	{ F_INPUT_MOUSE_ABS_X,			"mouse_abs_x" },
	{ F_INPUT_MOUSE_ABS_Y,			"mouse_abs_x" },
	{ F_INPUT_MOUSE_REL_X_POS,		"mouse_rel_x_pos" },
	{ F_INPUT_MOUSE_REL_X_NEG,		"mouse_rel_x_neg" },
	{ F_INPUT_MOUSE_REL_Y_POS,		"mouse_rel_y_pos" },
	{ F_INPUT_MOUSE_REL_Y_NEG,		"mouse_rel_y_neg" },
	{ F_INPUT_MOUSE_WHEEL_POS,		"mouse_wheel_pos" },
	{ F_INPUT_MOUSE_WHEEL_NEG,		"mouse_wheel_neg" },

	{ F_INPUT_GAMEPAD_A,			"gamepad_a" },
	{ F_INPUT_GAMEPAD_B,			"gamepad_b" },
	{ F_INPUT_GAMEPAD_X,			"gamepad_x" },
	{ F_INPUT_GAMEPAD_Y,			"gamepad_y" },
	{ F_INPUT_GAMEPAD_BACK,			"gamepad_back" },
	{ F_INPUT_GAMEPAD_GUIDE,		"gamepad_guide" },
	{ F_INPUT_GAMEPAD_START,		"gamepad_start" },
	{ F_INPUT_GAMEPAD_LSTICK,		"gamepad_lstick" },
	{ F_INPUT_GAMEPAD_RSTICK,		"gamepad_rstick" },
	{ F_INPUT_GAMEPAD_LSHOULDER,	"gamepad_lshoulder" },
	{ F_INPUT_GAMEPAD_RSHOULDER,	"gamepad_rshoulder" },
	{ F_INPUT_GAMEPAD_DPAD_UP,		"gamepad_dpad_up" },
	{ F_INPUT_GAMEPAD_DPAD_DOWN,	"gamepad_dpad_down" },
	{ F_INPUT_GAMEPAD_DPAD_LEFT,	"gamepad_dpad_left" },
	{ F_INPUT_GAMEPAD_DPAD_RIGHT,	"gamepad_dpad_right" },
	{ F_INPUT_GAMEPAD_LEFTX_POS,	"gamepad_leftx_pos" },
	{ F_INPUT_GAMEPAD_LEFTX_NEG,	"gamepad_leftx_neg" },
	{ F_INPUT_GAMEPAD_LEFTY_POS,	"gamepad_lefty_pos" },
	{ F_INPUT_GAMEPAD_LEFTY_NEG,	"gamepad_lefty_neg" },
	{ F_INPUT_GAMEPAD_RIGHTX_POS,	"gamepad_rightx_pos" },
	{ F_INPUT_GAMEPAD_RIGHTX_NEG,	"gamepad_rightx_neg" },
	{ F_INPUT_GAMEPAD_RIGHTY_POS,	"gamepad_righty_pos" },
	{ F_INPUT_GAMEPAD_RIGHTY_NEG,	"gamepad_righty_neg" },
	{ F_INPUT_GAMEPAD_LTRIGGER,		"gamepad_ltrigger" },
	{ F_INPUT_GAMEPAD_RTRIGGER,		"gamepad_rtrigger" },

	{ F_INPUT_KEY_0,				"0" },
	{ F_INPUT_KEY_1,				"1" },
	{ F_INPUT_KEY_2,				"2" },
	{ F_INPUT_KEY_3,				"3" },
	{ F_INPUT_KEY_4,				"4" },
	{ F_INPUT_KEY_5,				"5" },
	{ F_INPUT_KEY_6,				"6" },
	{ F_INPUT_KEY_7,				"7" },
	{ F_INPUT_KEY_8,				"8" },
	{ F_INPUT_KEY_9,				"9" },
	{ F_INPUT_KEY_A,				"a" },
	{ F_INPUT_KEY_B,				"b" },
	{ F_INPUT_KEY_C,				"c" },
	{ F_INPUT_KEY_D,				"d" },
	{ F_INPUT_KEY_E,				"e" },
	{ F_INPUT_KEY_F,				"f" },
	{ F_INPUT_KEY_G,				"g" },
	{ F_INPUT_KEY_H,				"h" },
	{ F_INPUT_KEY_I,				"i" },
	{ F_INPUT_KEY_J,				"j" },
	{ F_INPUT_KEY_K,				"k" },
	{ F_INPUT_KEY_L,				"l" },
	{ F_INPUT_KEY_M,				"m" },
	{ F_INPUT_KEY_N,				"n" },
	{ F_INPUT_KEY_O,				"o" },
	{ F_INPUT_KEY_P,				"p" },
	{ F_INPUT_KEY_Q,				"q" },
	{ F_INPUT_KEY_R,				"r" },
	{ F_INPUT_KEY_S,				"s" },
	{ F_INPUT_KEY_T,				"t" },
	{ F_INPUT_KEY_U,				"u" },
	{ F_INPUT_KEY_V,				"v" },
	{ F_INPUT_KEY_W,				"w" },
	{ F_INPUT_KEY_X,				"x" },
	{ F_INPUT_KEY_Y,				"y" },
	{ F_INPUT_KEY_Z,				"z" },
	{ F_INPUT_KEY_SPACE,			"space" },
	{ F_INPUT_KEY_ESC,				"esc" },
	{ F_INPUT_KEY_F1,				"f1" },
	{ F_INPUT_KEY_F2,				"f2" },
	{ F_INPUT_KEY_F3,				"f3" },
	{ F_INPUT_KEY_F4,				"f4" },
	{ F_INPUT_KEY_F5,				"f5" },
	{ F_INPUT_KEY_F6,				"f6" },
	{ F_INPUT_KEY_F7,				"f7" },
	{ F_INPUT_KEY_F8,				"f8" },
	{ F_INPUT_KEY_F9,				"f9" },
	{ F_INPUT_KEY_F10,				"f10" },
	{ F_INPUT_KEY_F11,				"f11" },
	{ F_INPUT_KEY_F12,				"f12" },
	{ F_INPUT_KEY_UP,				"up" },
	{ F_INPUT_KEY_DOWN,				"down" },
	{ F_INPUT_KEY_LEFT,				"left" },
	{ F_INPUT_KEY_RIGHT,			"right" },
	{ F_INPUT_KEY_LSHIFT,			"lshift" },
	{ F_INPUT_KEY_RSHIFT,			"rshift" },
	{ F_INPUT_KEY_LCTRL,			"lctrl" },
	{ F_INPUT_KEY_RCTRL,			"rctrl" },
	{ F_INPUT_KEY_LALT,				"lalt" },
	{ F_INPUT_KEY_RALT,				"ralt" },
	{ F_INPUT_KEY_TAB,				"tab" },
	{ F_INPUT_KEY_RETURN,			"return" },
	{ F_INPUT_KEY_BACKSPACE,		"backspace" },
	{ F_INPUT_KEY_INSERT,			"insert" },
	{ F_INPUT_KEY_DELETE,			"delete" },
	{ F_INPUT_KEY_PAGEUP,			"pageup" },
	{ F_INPUT_KEY_PAGEDOWN,			"pagedown" },
	{ F_INPUT_KEY_HOME,				"home" },
	{ F_INPUT_KEY_END,				"end" },

	{ F_INPUT_MAX_SCANCODES,		nullptr }
};

// ----------------------------------------------------------------
// Function:	FInputState
// Description:	N/A
// ----------------------------------------------------------------
FInputState::FInputState()
{
	FMemory::Zero(m_ScanCodeFrame);
	FMemory::Zero(m_ScanCodeState);
	FMemory::Zero(m_ScanCodeValue);
	FMemory::Zero(m_MouseMovement);

	m_Frame = 0;
}

// ----------------------------------------------------------------
// Function:	~FInputState
// Description:	N/A
// ----------------------------------------------------------------
FInputState::~FInputState()
{
}

// ----------------------------------------------------------------
// Function:	Tick
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::Tick(const FStepInfo& StepInfo)
{
	FMemory::Zero(m_MouseMovement);

	m_Frame++;

	RepeatUpdate(StepInfo);
}

// ----------------------------------------------------------------
// Function:	IsDown
// Description:	N/A
// ----------------------------------------------------------------
bool FInputState::IsDown(FInputScanCode ScanCode, int iDevice) const
{
	return (m_ScanCodeState[ScanCode][iDevice] & KEYSTATE_DOWN) != 0;
}

// ----------------------------------------------------------------
// Function:	IsPressed
// Description:	N/A
// ----------------------------------------------------------------
bool FInputState::IsPressed(FInputScanCode ScanCode, int iDevice) const
{
	return (m_ScanCodeState[ScanCode][iDevice] & KEYSTATE_DOWN) &&
		m_ScanCodeFrame[ScanCode][iDevice] == m_Frame;
}

// ----------------------------------------------------------------
// Function:	IsReleased
// Description:	N/A
// ----------------------------------------------------------------
bool FInputState::IsReleased(FInputScanCode ScanCode, int iDevice) const
{
	return !(m_ScanCodeState[ScanCode][iDevice] & KEYSTATE_DOWN) &&
		m_ScanCodeFrame[ScanCode][iDevice] == m_Frame;
}

// ----------------------------------------------------------------
// Function:	IsModifierDown
// Description:	N/A
// ----------------------------------------------------------------
bool FInputState::IsModifierDown(int iDevice) const
{
	return
		IsDown(F_INPUT_KEY_LALT, iDevice) ||
		IsDown(F_INPUT_KEY_RALT, iDevice) ||
		IsDown(F_INPUT_KEY_LCTRL, iDevice) ||
		IsDown(F_INPUT_KEY_RCTRL, iDevice) ||
		IsDown(F_INPUT_KEY_LSHIFT, iDevice) ||
		IsDown(F_INPUT_KEY_RSHIFT, iDevice);
}

// ----------------------------------------------------------------
// Function:	GetValue
// Description:	N/A
// ----------------------------------------------------------------
float32 FInputState::GetValue(FInputScanCode ScanCode, int iDevice) const
{
	return m_ScanCodeValue[ScanCode][iDevice];
}

// ----------------------------------------------------------------
// Function:	GetMousePosition
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FInputState::GetMousePosition(int iDevice) const
{
	const auto x = m_ScanCodeValue[F_INPUT_MOUSE_ABS_X][iDevice];
	const auto y = m_ScanCodeValue[F_INPUT_MOUSE_ABS_Y][iDevice];

	return ivec2(FMath::RoundToInt32(x), FMath::RoundToInt32(y));
}

// ----------------------------------------------------------------
// Function:	GetMouseMovement
// Description:	N/A
// ----------------------------------------------------------------
vec2 FInputState::GetMouseMovement(int iDevice) const
{
	return m_MouseMovement[iDevice];
}

// ----------------------------------------------------------------
// Function:	AddEvent
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::AddEvent(const FInputEvent& Event)
{
	m_Events.PushBack(Event);
}

// ----------------------------------------------------------------
// Function:	PollEvent
// Description:	N/A
// ----------------------------------------------------------------
bool FInputState::PollEvent(FInputEvent& rEvent)
{
	if (m_Events.IsEmpty())
		return false;

	rEvent = m_Events.GetFirst();
	m_Events.RemoveAt(0);

	return true;
}

// ----------------------------------------------------------------
// Function:	ClearEvents
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::ClearEvents()
{
	m_Events.Clear();
}

// ----------------------------------------------------------------
// Function:	UpdateScanCode
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::UpdateScanCode(int iDevice, int hWindow, FInputScanCode ScanCode, float32 Value, int ForcePressOrRelease, int ExtraEventFlags)
{
	F_ASSERT(iDevice >= 0 && iDevice < F_INPUT_MAX_DEVICES);

	const auto ValueOld = m_ScanCodeValue[ScanCode][iDevice];

	if (Value == ValueOld && !ForcePressOrRelease)
		return;

	const int bLessThanHalf = Value < 0.5f;
	const int bLessThanHalfOld = ValueOld < 0.5f;

	if ((bLessThanHalfOld && !bLessThanHalf) || (ForcePressOrRelease & F_INPUT_FLAG_PRESS))
	{
		// Press
		m_ScanCodeState[ScanCode][iDevice] |= KEYSTATE_DOWN;
		m_ScanCodeFrame[ScanCode][iDevice] = m_Frame;

		FInputEvent Event;
		Event.ConstructScanCodeEvent(iDevice, hWindow, ScanCode, Value, uint8(F_INPUT_FLAG_PRESS | F_INPUT_FLAG_VALUE_CHANGED | ExtraEventFlags));
		AddEvent(Event);
	}
	else if ((!bLessThanHalfOld && bLessThanHalf) || (ForcePressOrRelease & F_INPUT_FLAG_RELEASE))
	{
		// Release
		m_ScanCodeState[ScanCode][iDevice] &= ~KEYSTATE_DOWN;
		m_ScanCodeFrame[ScanCode][iDevice] = m_Frame;

		FInputEvent Event;
		Event.ConstructScanCodeEvent(iDevice, hWindow, ScanCode, Value, F_INPUT_FLAG_RELEASE | F_INPUT_FLAG_VALUE_CHANGED);
		AddEvent(Event);
	}
	else
	{
		// No press or release just a change in the analog value
		FInputEvent Event;
		Event.ConstructScanCodeEvent(iDevice, hWindow, ScanCode, Value, F_INPUT_FLAG_VALUE_CHANGED);
		AddEvent(Event);
	}

	m_ScanCodeValue[ScanCode][iDevice] = Value;
}

// ----------------------------------------------------------------
// Function:	UpdateAnalogScanCode
// Description:	Updates analog scan code value without press/release semantics
// ----------------------------------------------------------------
void FInputState::UpdateAnalogScanCode(int iDevice, int hWindow, FInputScanCode ScanCode, float32 Value)
{
	F_ASSERT(iDevice >= 0 && iDevice < F_INPUT_MAX_DEVICES);

	if (Value == m_ScanCodeValue[ScanCode][iDevice])
		return;

	FInputEvent Event;
	Event.ConstructScanCodeEvent(iDevice, hWindow, ScanCode, Value, F_INPUT_FLAG_VALUE_CHANGED);
	AddEvent(Event);

	m_ScanCodeValue[ScanCode][iDevice] = Value;
}

// ----------------------------------------------------------------
// Function:	UpdateMouse
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::UpdateMouse(int iDevice, int hWindow, const vec2& Position, const vec2& Movement)
{
	F_ASSERT(iDevice >= 0 && iDevice < F_INPUT_MAX_DEVICES);

	m_MouseMovement[iDevice] += Movement;

	UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_ABS_X, Position.x);
	UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_ABS_Y, Position.y);

	// X
	if (Movement.x > 0)
	{
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_X_POS, Movement.x);
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_X_NEG, 0);
	}
	else
	{
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_X_POS, 0);
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_X_NEG, -Movement.x);
	}

	// Y
	if (Movement.y > 0)
	{
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_Y_POS, Movement.y);
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_Y_NEG, 0);
	}
	else
	{
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_Y_POS, 0);
		UpdateAnalogScanCode(iDevice, hWindow, F_INPUT_MOUSE_REL_Y_NEG, -Movement.y);
	}
}

// ----------------------------------------------------------------
// Function:	RepeatStart
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::RepeatStart(int iDevice, int hWindow, char Char)
{
	m_RepeatChar.m_Key = (int32)Char;
	m_RepeatChar.m_iDevice = iDevice;
	m_RepeatChar.m_hWindow = hWindow;
	m_RepeatChar.m_TimeLeft = INPUT_REPEAT_DELAY;
}

// ----------------------------------------------------------------
// Function:	RepeatStop
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::RepeatStop(int iDevice, int hWindow, char Char)
{
	if ((!Char || (int32)Char == m_RepeatChar.m_Key) &&
		iDevice == m_RepeatChar.m_iDevice &&
		hWindow == m_RepeatChar.m_hWindow)
		m_RepeatChar.m_Key = -1;
}

// ----------------------------------------------------------------
// Function:	RepeatStart
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::RepeatStart(int iDevice, int hWindow, FInputScanCode ScanCode)
{
	m_RepeatScanCode.m_Key = (int32)ScanCode;
	m_RepeatScanCode.m_iDevice = iDevice;
	m_RepeatScanCode.m_hWindow = hWindow;
	m_RepeatScanCode.m_TimeLeft = INPUT_REPEAT_DELAY;
}

// ----------------------------------------------------------------
// Function:	RepeatStop
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::RepeatStop(int iDevice, int hWindow, FInputScanCode ScanCode)
{
	if ((int32)ScanCode == m_RepeatScanCode.m_Key && iDevice == m_RepeatScanCode.m_iDevice && hWindow == m_RepeatScanCode.m_hWindow)
		m_RepeatScanCode.m_Key = -1;
}

// ----------------------------------------------------------------
// Function:	RepeatUpdate
// Description:	N/A
// ----------------------------------------------------------------
void FInputState::RepeatUpdate(const FStepInfo& StepInfo)
{
	// Char
	if (m_RepeatChar.m_Key >= 0)
	{
		m_RepeatChar.m_TimeLeft -= StepInfo.GetDeltaTime();

		if (m_RepeatChar.m_TimeLeft <= FDuration())
		{
			FInputEvent Event;
			Event.ConstructTextEvent(m_RepeatChar.m_iDevice, m_RepeatChar.m_hWindow, (char)m_RepeatChar.m_Key);

			AddEvent(Event);

			m_RepeatChar.m_TimeLeft = INPUT_REPEAT_RATE;
		}
	}

	// Scancode
	if (m_RepeatScanCode.m_Key >= 0)
	{
		m_RepeatScanCode.m_TimeLeft -= StepInfo.GetDeltaTime();

		if (m_RepeatScanCode.m_TimeLeft <= FDuration())
		{
			const FInputScanCode ScanCode = (FInputScanCode)m_RepeatScanCode.m_Key;
			const auto Value = m_ScanCodeValue[ScanCode][m_RepeatScanCode.m_iDevice];

			FInputEvent Event;
			Event.ConstructScanCodeEvent(m_RepeatScanCode.m_iDevice, m_RepeatScanCode.m_hWindow, ScanCode, Value, F_INPUT_FLAG_PRESS | F_INPUT_FLAG_REPEAT);

			AddEvent(Event);

			m_RepeatScanCode.m_TimeLeft = INPUT_REPEAT_RATE;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FInputEventScanCode::Construct(FInputScanCode ScanCode, float32 Value, uint8 Flags)
{
	m_ScanCode = ScanCode;
	m_Flags = Flags;
	m_Value = Value;
}

// ----------------------------------------------------------------
// Function:	IsMouseScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool FInputEventScanCode::IsMouseScanCode() const
{
	const int ScanCode = int(m_ScanCode);
	return	ScanCode >= F_INPUT_SCANCODE_MOUSE_START &&
			ScanCode < F_INPUT_SCANCODE_MOUSE_START + F_INPUT_SCANCODE_MOUSE_NUM;
}

// ----------------------------------------------------------------
// Function:	IsMouseButtonScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool FInputEventScanCode::IsMouseButtonScanCode() const
{
	const int ScanCode = int(m_ScanCode);
	return ScanCode >= F_INPUT_SCANCODE_MOUSE_START && ScanCode < F_INPUT_SCANCODE_MOUSE_START + F_INPUT_SCANCODE_MOUSE_BUTTON_NUM;
}

// ----------------------------------------------------------------
// Function:	IsJoystickScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool FInputEventScanCode::IsJoystickScanCode() const
{
	const int ScanCode = int(m_ScanCode);
	return ScanCode >= F_INPUT_SCANCODE_GAMEPAD_START && ScanCode < F_INPUT_SCANCODE_GAMEPAD_START + F_INPUT_SCANCODE_GAMEPAD_NUM;
}

// ----------------------------------------------------------------
// Function:	IsKeyboardScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool FInputEventScanCode::IsKeyboardScanCode() const
{
	const int ScanCode = int(m_ScanCode);
	return ScanCode >= F_INPUT_SCANCODE_KEYBOARD_START && ScanCode < F_INPUT_SCANCODE_KEYBOARD_START + F_INPUT_SCANCODE_KEYBOARD_NUM;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FInputEventText::Construct(const char Char)
{
	m_Text[0] = Char;
	m_Text[1] = 0;
}

// ----------------------------------------------------------------
// Function:	Construct
// Description:	N/A
// ----------------------------------------------------------------
void FInputEventText::Construct(const char* pText)
{
	F_ASSERT(FStringTools::Length(pText) < F_INPUT_MAX_TEXT_LENGTH - 1);

	FMemory::Copy(m_Text, pText, FStringTools::Length(pText) + 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	ConstructScanCodeEvent
// Description:	N/A
// ----------------------------------------------------------------
void FInputEvent::ConstructScanCodeEvent(int iDevice, int hWindow, FInputScanCode ScanCode, float32 Value, uint8 Flags)
{
	m_iDevice = iDevice;
	m_Type = F_INPUT_EVENTTYPE_SCANCODE;
	m_hWindow = hWindow;
	m_ScanCodeEvent.Construct(ScanCode, Value, Flags);
}

// ----------------------------------------------------------------
// Function:	ConstructCharEvent
// Description:	N/A
// ----------------------------------------------------------------
void FInputEvent::ConstructTextEvent(int iDevice, int hWindow, char Char)
{
	m_iDevice = iDevice;
	m_Type = F_INPUT_EVENTTYPE_TEXT;
	m_hWindow = hWindow;
	m_TextEvent.Construct(Char);
}

// ----------------------------------------------------------------
// Function:	ConstructTextEvent
// Description:	N/A
// ----------------------------------------------------------------
void FInputEvent::ConstructTextEvent(int iDevice, int hWindow, const char* pText)
{
	m_iDevice = iDevice;
	m_Type = F_INPUT_EVENTTYPE_TEXT;
	m_hWindow = hWindow;
	m_TextEvent.Construct(pText);
}

// ----------------------------------------------------------------
// Function:	GetScanCodeEvent
// Description:	N/A
// ----------------------------------------------------------------
const FInputEventScanCode& FInputEvent::GetScanCodeEvent() const
{
	F_ASSERT(m_Type == F_INPUT_EVENTTYPE_SCANCODE);
	return m_ScanCodeEvent;
}

// ----------------------------------------------------------------
// Function:	GetTextEvent
// Description:	N/A
// ----------------------------------------------------------------
const FInputEventText& FInputEvent::GetTextEvent() const
{
	F_ASSERT(m_Type == F_INPUT_EVENTTYPE_TEXT);
	return m_TextEvent;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FInputDriver
// Description:	N/A
// ----------------------------------------------------------------
FInputDriver::FInputDriver()
{
	m_State.Reset(new FInputState);
}

// ----------------------------------------------------------------
// Function:	~FInputDriver
// Description:	N/A
// ----------------------------------------------------------------
FInputDriver::~FInputDriver()
{
}

// ----------------------------------------------------------------
// Function:	TranslateScanCodeToName
// Description:	N/A
// ----------------------------------------------------------------
FString FInputDriver::TranslateScanCodeToName(FInputScanCode ScanCode)
{
	FInputScanCodeName* pScanCodeEntry = g_ScanCodeTable;
	while (pScanCodeEntry->m_pName)
	{
		if (ScanCode == pScanCodeEntry->m_ScanCode)
			return pScanCodeEntry->m_pName;

		pScanCodeEntry++;
	}

	return "NULL";
}

// ----------------------------------------------------------------
// Function:	TranslateNameToScanCode
// Description:	N/A
// ----------------------------------------------------------------
FInputScanCode FInputDriver::TranslateNameToScanCode(const FString& Name)
{
	const FString NameLower = Name.GetLowerCase();

	FInputScanCodeName* pScanCodeEntry = g_ScanCodeTable;
	while (pScanCodeEntry->m_pName)
	{
		if (NameLower == pScanCodeEntry->m_pName)
			return pScanCodeEntry->m_ScanCode;

		pScanCodeEntry++;
	}

	return F_INPUT_UNASSIGNED;
}
