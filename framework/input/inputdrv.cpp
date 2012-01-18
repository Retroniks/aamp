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
	FMemZero(m_KeyFrameIndex, F_INPUT_MAX_SCANCODES * F_INPUT_MAX_DEVICES * sizeof(m_KeyFrameIndex[0][0]));
	FMemZero(m_KeyState, F_INPUT_MAX_SCANCODES * F_INPUT_MAX_DEVICES * sizeof(m_KeyState[0][0]));
	FMemZero(m_KeyValue, F_INPUT_MAX_SCANCODES * F_INPUT_MAX_DEVICES * sizeof(m_KeyValue[0][0]));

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
	return (m_KeyState[ScanCode][iDevice] & F_INPUT_FLAG_DOWN) != 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsPressed
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputState::IsPressed(FInputScanCode ScanCode, int iDevice) const
{
	return (m_KeyState[ScanCode][iDevice] & F_INPUT_FLAG_DOWN) && 
		m_KeyFrameIndex[ScanCode][iDevice] == m_FrameIndex;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	IsReleased
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputState::IsReleased(FInputScanCode ScanCode, int iDevice) const
{
	return !(m_KeyState[ScanCode][iDevice] & F_INPUT_FLAG_DOWN) &&
		m_KeyFrameIndex[ScanCode][iDevice] == m_FrameIndex;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetValue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
uint16 FInputState::GetValue(FInputScanCode ScanCode, int iDevice) const
{
	return m_KeyValue[ScanCode][iDevice];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMousePosition
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FInputState::GetMousePosition() const
{
	return m_MousePosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMouseMovement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FInputState::GetMouseMovement() const
{
	return m_MouseMovement;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetMouseMovementf
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
vec2 FInputState::GetMouseMovementf() const
{
	return vec2((fp32)m_MouseMovement.x, (fp32)m_MouseMovement.y);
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
// Function:	Press
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::Press(FInputScanCode ScanCode, int iDevice)
{
	m_KeyState[ScanCode][iDevice] |= F_INPUT_FLAG_DOWN;
	m_KeyFrameIndex[ScanCode][iDevice] = m_FrameIndex;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Release
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputState::Release(FInputScanCode ScanCode, int iDevice)
{
	m_KeyState[ScanCode][iDevice] &= ~F_INPUT_FLAG_DOWN;
	m_KeyFrameIndex[ScanCode][iDevice] = m_FrameIndex;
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
void FInputEvent::ConstructCharEvent(int iDevice, char Char, uint8 Flags)
{
	m_Type = F_INPUT_EVENTTYPE_CHAR;
	m_iDevice = iDevice;
	m_CharEvent.Construct(Char, Flags);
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
