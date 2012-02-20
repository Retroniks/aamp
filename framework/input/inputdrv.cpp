// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputdrv.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/stepinfo.h>
#include "inputdrv.h"

#define F_INPUT_REPEAT_RATE		0.025f
#define F_INPUT_REPEAT_DELAY	0.3f

struct FInputScanCodeName
{
	FInputScanCode m_ScanCode;
	const char* m_pName;
};

FInputScanCodeName g_ScanCodeTable[] = 
{
	F_INPUT_KEY_RCTRL,			"rctrl",
	F_INPUT_KEY_S,				"s",
	F_INPUT_KEY_F11,			"f11",
	F_INPUT_MAX_SCANCODES,		0x0
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FInputState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FInputState::FInputState()
{
	FMemZero(m_ScanCodeFrameIndex, F_INPUT_MAX_SCANCODES * F_INPUT_MAX_DEVICES * sizeof(m_ScanCodeFrameIndex[0][0]));
	FMemZero(m_ScanCodeState, F_INPUT_MAX_SCANCODES * F_INPUT_MAX_DEVICES * sizeof(m_ScanCodeState[0][0]));
	FMemZero(m_ScanCodeValue, F_INPUT_MAX_SCANCODES * F_INPUT_MAX_DEVICES * sizeof(m_ScanCodeValue[0][0]));

	m_FrameIndex = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FInputState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FInputState::~FInputState()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Tick
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::Tick(const FStepInfo& StepInfo)
{
	m_FrameIndex++;

	RepeatUpdate(StepInfo);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsDown
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputState::IsDown(FInputScanCode ScanCode, int iDevice) const
{
	return (m_ScanCodeState[ScanCode][iDevice] & KEYSTATE_DOWN) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPressed
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputState::IsPressed(FInputScanCode ScanCode, int iDevice) const
{
	return (m_ScanCodeState[ScanCode][iDevice] & KEYSTATE_DOWN) && 
		m_ScanCodeFrameIndex[ScanCode][iDevice] == m_FrameIndex;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsReleased
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputState::IsReleased(FInputScanCode ScanCode, int iDevice) const
{
	return !(m_ScanCodeState[ScanCode][iDevice] & KEYSTATE_DOWN) &&
		m_ScanCodeFrameIndex[ScanCode][iDevice] == m_FrameIndex;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint16 FInputState::GetValue(FInputScanCode ScanCode, int iDevice) const
{
	return m_ScanCodeValue[ScanCode][iDevice];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValuef
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FInputState::GetValuef(FInputScanCode ScanCode, int iDevice) const
{
	return m_ScanCodeValue[ScanCode][iDevice] * (1.0f / 65535.0f);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMousePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FInputState::GetMousePosition(int iDevice) const
{
	int x = m_ScanCodeValue[F_INPUT_MOUSE_ABS_X][iDevice];
	int y = m_ScanCodeValue[F_INPUT_MOUSE_ABS_Y][iDevice];

	return ivec2(x, y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMouseMovement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FInputState::GetMouseMovement(int iDevice) const
{
	int x = m_ScanCodeValue[F_INPUT_MOUSE_REL_X_POS][iDevice] - m_ScanCodeValue[F_INPUT_MOUSE_REL_X_NEG][iDevice];
	int y = m_ScanCodeValue[F_INPUT_MOUSE_REL_Y_POS][iDevice] - m_ScanCodeValue[F_INPUT_MOUSE_REL_Y_NEG][iDevice];

	return ivec2(x, y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMouseMovementf
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec2 FInputState::GetMouseMovementf(int iDevice) const
{
	ivec2 Movement = GetMouseMovement(iDevice);
	return vec2((fp32)Movement.x, (fp32)Movement.y);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::AddEvent(const FInputEvent& Event)
{
	m_Events.PushBack(Event);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PollEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputState::PollEvent(FInputEvent& rEvent)
{
	if (m_Events.IsEmpty())
		return false;

	rEvent = m_Events.GetFirst();
	m_Events.RemoveAt(0);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ClearEvents
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::ClearEvents()
{
	m_Events.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateScanCode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::UpdateScanCode(int iDevice, FInputScanCode ScanCode, uint16 Value, int ForcePressOrRelease)
{
	int ValueOld = m_ScanCodeValue[ScanCode][iDevice];

	if (Value == ValueOld && !ForcePressOrRelease)
		return;

	int bLessThanHalf = Value < F_INPUT_VALUE_HALF;
	int bLessThanHalfOld = ValueOld < F_INPUT_VALUE_HALF;

	if (bLessThanHalfOld && !bLessThanHalf || ForcePressOrRelease & F_INPUT_FLAG_PRESS)
	{
		// Press
		m_ScanCodeState[ScanCode][iDevice] |= KEYSTATE_DOWN;
		m_ScanCodeFrameIndex[ScanCode][iDevice] = m_FrameIndex;

		FInputEvent Event;
		Event.ConstructScanCodeEvent(iDevice, ScanCode, Value, F_INPUT_FLAG_PRESS | F_INPUT_FLAG_VALUECHANGED);
		AddEvent(Event);
	}
	else if (!bLessThanHalfOld && bLessThanHalf || ForcePressOrRelease & F_INPUT_FLAG_RELEASE)
	{
		// Release
		m_ScanCodeState[ScanCode][iDevice] &= ~KEYSTATE_DOWN;
		m_ScanCodeFrameIndex[ScanCode][iDevice] = m_FrameIndex;

		FInputEvent Event;
		Event.ConstructScanCodeEvent(iDevice, ScanCode, Value, F_INPUT_FLAG_RELEASE | F_INPUT_FLAG_VALUECHANGED);
		AddEvent(Event);
	}
	else
	{
		// No press or release just a change in the analog value
		FInputEvent Event;
		Event.ConstructScanCodeEvent(iDevice, ScanCode, Value, F_INPUT_FLAG_VALUECHANGED);
		AddEvent(Event);
	}

	m_ScanCodeValue[ScanCode][iDevice] = Value;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateMouse
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::UpdateMouse(int iDevice, const ivec2& Position, const ivec2& Movement)
{
	UpdateScanCode(iDevice, F_INPUT_MOUSE_ABS_X, Position.x);
	UpdateScanCode(iDevice, F_INPUT_MOUSE_ABS_Y, Position.y);

	// X
	if (Movement.x > 0)
	{
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_X_POS, Movement.x);
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_X_NEG, 0);
	}
	else
	{
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_X_POS, 0);
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_X_NEG, -Movement.x);
	}

	// X
	if (Movement.y > 0)
	{
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_Y_POS, Movement.y);
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_Y_NEG, 0);
	}
	else
	{
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_Y_POS, 0);
		UpdateScanCode(iDevice, F_INPUT_MOUSE_REL_Y_NEG, -Movement.y);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatStart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatStart(int iDevice, char Char)
{
	m_RepeatChar.m_Key = (int32)Char;
	m_RepeatChar.m_iDevice = iDevice;
	m_RepeatChar.m_TimeLeft = F_INPUT_REPEAT_DELAY;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatStop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatStop(int iDevice, char Char)
{
	if ((int32)Char == m_RepeatChar.m_Key)
		m_RepeatChar.m_Key = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatStart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatStart(int iDevice, FInputScanCode ScanCode)
{
	m_RepeatScanCode.m_Key = (int32)ScanCode;
	m_RepeatScanCode.m_iDevice = iDevice;
	m_RepeatScanCode.m_TimeLeft = F_INPUT_REPEAT_DELAY;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatStop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatStop(int iDevice, FInputScanCode ScanCode)
{
	if ((int32)ScanCode == m_RepeatScanCode.m_Key)
		m_RepeatScanCode.m_Key = -1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatUpdate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatUpdate(const FStepInfo& StepInfo)
{
	// Char
	if (m_RepeatChar.m_Key >= 0)
	{
		m_RepeatChar.m_TimeLeft -= StepInfo.GetDeltaTime();

		if (m_RepeatChar.m_TimeLeft <= 0.0f)
		{
			FInputEvent Event;
			Event.ConstructCharEvent(m_RepeatChar.m_iDevice, (char)m_RepeatChar.m_Key);

			AddEvent(Event);

			m_RepeatChar.m_TimeLeft = F_INPUT_REPEAT_RATE;
		}
	}

	// Scancode
	if (m_RepeatScanCode.m_Key >= 0)
	{
		m_RepeatScanCode.m_TimeLeft -= StepInfo.GetDeltaTime();

		if (m_RepeatScanCode.m_TimeLeft <= 0.0f)
		{
			FInputScanCode ScanCode = (FInputScanCode)m_RepeatScanCode.m_Key;
			uint16 Value = m_ScanCodeValue[ScanCode][m_RepeatScanCode.m_iDevice];

			FInputEvent Event;
			Event.ConstructScanCodeEvent(m_RepeatScanCode.m_iDevice, ScanCode, Value, F_INPUT_FLAG_PRESS | F_INPUT_FLAG_REPEAT);

			AddEvent(Event);

			m_RepeatScanCode.m_TimeLeft = F_INPUT_REPEAT_RATE;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputEventScanCode::Construct(FInputScanCode ScanCode, uint16 Value, uint8 Flags)
{
	m_ScanCode = ScanCode;
	m_Value = Value;
	m_Flags = Flags;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsMouseScanCode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputEventScanCode::IsMouseScanCode() const
{
	return	m_ScanCode >= F_INPUT_SCANCODE_MOUSE_START &&
			m_ScanCode < F_INPUT_SCANCODE_MOUSE_START + F_INPUT_SCANCODE_MOUSE_NUM;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsJoystickScanCode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputEventScanCode::IsJoystickScanCode() const
{
	return	m_ScanCode >= F_INPUT_SCANCODE_JOYSTICK_START &&
			m_ScanCode < F_INPUT_SCANCODE_JOYSTICK_START + F_INPUT_SCANCODE_JOYSTICK_NUM;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsKeyboardScanCode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputEventScanCode::IsKeyboardScanCode() const
{
	return	m_ScanCode >= F_INPUT_SCANCODE_KEYBOARD_START &&
			m_ScanCode < F_INPUT_SCANCODE_KEYBOARD_START + F_INPUT_SCANCODE_KEYBOARD_NUM;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetCharAsString
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FInputEventChar::GetCharAsString() const
{
	char pString[2] = { m_Char, 0 };
	return pString;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputEventText::Construct(const char* pText)
{
	F_ASSERT(FCStringLength(pText) < F_INPUT_MAX_TEXT_LENGTH - 1);

	FMemCopy(m_Text, pText, FCStringLength(pText) + 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConstructScanCodeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputEvent::ConstructScanCodeEvent(int iDevice, FInputScanCode ScanCode, uint16 Value, uint8 Flags)
{
	m_Type = F_INPUT_EVENTTYPE_SCANCODE;
	m_iDevice = iDevice;
	m_ScanCodeEvent.Construct(ScanCode, Value, Flags);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConstructCharEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputEvent::ConstructCharEvent(int iDevice, char Char)
{
	m_Type = F_INPUT_EVENTTYPE_CHAR;
	m_iDevice = iDevice;
	m_CharEvent.Construct(Char);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ConstructTextEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputEvent::ConstructTextEvent(int iDevice, const char* pText)
{
	m_Type = F_INPUT_EVENTTYPE_TEXT;
	m_iDevice = iDevice;
	m_TextEvent.Construct(pText);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetScanCodeEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FInputEventScanCode& FInputEvent::GetScanCodeEvent() const
{
	F_ASSERT(m_Type == F_INPUT_EVENTTYPE_SCANCODE);
	return m_ScanCodeEvent;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetCharEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FInputEventChar& FInputEvent::GetCharEvent() const
{
	F_ASSERT(m_Type == F_INPUT_EVENTTYPE_CHAR);
	return m_CharEvent;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTextEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
const FInputEventText& FInputEvent::GetTextEvent() const
{
	F_ASSERT(m_Type == F_INPUT_EVENTTYPE_TEXT);
	return m_TextEvent;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateScanCodeToName
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FString FInputDriver::TranslateScanCodeToName(FInputScanCode ScanCode)
{
	F_BREAKPOINT;
	return "";
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateNameToScanCode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FInputScanCode FInputDriver::TranslateNameToScanCode(const FString& Name)
{
	FInputScanCodeName* pScanCodeName = g_ScanCodeTable;

	FString NameLower = Name.GetLowerCase();

	while (pScanCodeName->m_pName)
	{
		if (NameLower == pScanCodeName->m_pName)
			return pScanCodeName->m_ScanCode;

		pScanCodeName++;
	}

	return F_INPUT_UNASSIGNED;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FInputState> FInputDriver::CreateState()
{
	FSharedPtr<FInputState> State(FNew FInputState);
	m_States.PushBack(State);
	return State;
}
