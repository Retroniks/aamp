// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputdrv.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include "inputdrv.h"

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
void FInputState::Tick()
{
	m_FrameIndex++;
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

	if (Value == ValueOld)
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
void FInputState::RepeatStart(char Char)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatStart
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatStart(FInputScanCode ScanCode)
{
}
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatStop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatStop(char Char)
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RepeatStop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::RepeatStop(FInputScanCode ScanCode)
{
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
