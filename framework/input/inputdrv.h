// ----------------------------------------------------------------
// File: inputdrv.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/drv/drv.h>
#include <framework/base/adt/array.h>
#include <framework/base/adt/smartptr.h>
#include <framework/base/math/vec2.h>

class FString;
class FStepInfo;

// Misc constants
enum
{
	F_INPUT_MAX_DEVICES				= 4,
	F_INPUT_MAX_TEXT_LENGTH			= 32,

	F_INPUT_SCANCODE_MOUSE_START	= 0,
	F_INPUT_SCANCODE_MOUSE_NUM		= 16,
	F_INPUT_SCANCODE_JOYSTICK_START	= F_INPUT_SCANCODE_MOUSE_START + F_INPUT_SCANCODE_MOUSE_NUM,
	F_INPUT_SCANCODE_JOYSTICK_NUM	= 32,
	F_INPUT_SCANCODE_KEYBOARD_START	= F_INPUT_SCANCODE_JOYSTICK_START + F_INPUT_SCANCODE_JOYSTICK_NUM,
	F_INPUT_SCANCODE_KEYBOARD_NUM	= 128,

	F_INPUT_VALUE_ZERO				= 0x0000,
	F_INPUT_VALUE_HALF				= 0x7FFF,
	F_INPUT_VALUE_ONE				= 0xFFFF,
};

// Scan codes
enum FInputScanCode
{
	// Mouse
	F_INPUT_MOUSE_0					= F_INPUT_SCANCODE_MOUSE_START,
	F_INPUT_MOUSE_1,
	F_INPUT_MOUSE_2,
	F_INPUT_MOUSE_3,
	F_INPUT_MOUSE_4,
	F_INPUT_MOUSE_5,
	F_INPUT_MOUSE_6,
	F_INPUT_MOUSE_7,
	F_INPUT_MOUSE_ABS_X,
	F_INPUT_MOUSE_ABS_Y,
	F_INPUT_MOUSE_REL_X_POS,
	F_INPUT_MOUSE_REL_X_NEG,
	F_INPUT_MOUSE_REL_Y_POS,
	F_INPUT_MOUSE_REL_Y_NEG,
	F_INPUT_MOUSE_WHEEL_POS,
	F_INPUT_MOUSE_WHEEL_NEG,

	// Joystick / Gamepad
	F_INPUT_JOY_0					= F_INPUT_SCANCODE_JOYSTICK_START,
	F_INPUT_JOY_1,
	F_INPUT_JOY_2,
	F_INPUT_JOY_3,
	F_INPUT_JOY_4,
	F_INPUT_JOY_5,
	F_INPUT_JOY_6,
	F_INPUT_JOY_7,
	F_INPUT_JOY_8,
	F_INPUT_JOY_9,
	F_INPUT_JOY_10,
	F_INPUT_JOY_11,
	F_INPUT_JOY_12,
	F_INPUT_JOY_13,
	F_INPUT_JOY_14,
	F_INPUT_JOY_15,
	F_INPUT_JOY_16,
	F_INPUT_JOY_17,
	F_INPUT_JOY_18,
	F_INPUT_JOY_19,
	F_INPUT_JOY_20,
	F_INPUT_JOY_21,
	F_INPUT_JOY_22,
	F_INPUT_JOY_23,
	F_INPUT_JOY_24,
	F_INPUT_JOY_25,
	F_INPUT_JOY_26,
	F_INPUT_JOY_27,
	F_INPUT_JOY_28,
	F_INPUT_JOY_29,
	F_INPUT_JOY_30,
	F_INPUT_JOY_31,

	// Keyboard
	F_INPUT_KEY_0					= F_INPUT_SCANCODE_KEYBOARD_START,
	F_INPUT_KEY_1,
	F_INPUT_KEY_2,
	F_INPUT_KEY_3,
	F_INPUT_KEY_4,
	F_INPUT_KEY_5,
	F_INPUT_KEY_6,
	F_INPUT_KEY_7,
	F_INPUT_KEY_8,
	F_INPUT_KEY_9,
	F_INPUT_KEY_A,
	F_INPUT_KEY_B,
	F_INPUT_KEY_C,
	F_INPUT_KEY_D,
	F_INPUT_KEY_E,
	F_INPUT_KEY_F,
	F_INPUT_KEY_G,
	F_INPUT_KEY_H,
	F_INPUT_KEY_I,
	F_INPUT_KEY_J,
	F_INPUT_KEY_K,
	F_INPUT_KEY_L,
	F_INPUT_KEY_M,
	F_INPUT_KEY_N,
	F_INPUT_KEY_O,
	F_INPUT_KEY_P,
	F_INPUT_KEY_Q,
	F_INPUT_KEY_R,
	F_INPUT_KEY_S,
	F_INPUT_KEY_T,
	F_INPUT_KEY_U,
	F_INPUT_KEY_V,
	F_INPUT_KEY_W,
	F_INPUT_KEY_X,
	F_INPUT_KEY_Y,
	F_INPUT_KEY_Z,
	F_INPUT_KEY_SPACE,
	F_INPUT_KEY_ESC,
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
	F_INPUT_KEY_UP,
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

	F_INPUT_UNASSIGNED,
	F_INPUT_MAX_SCANCODES
};

// Flags
enum FInputFlag
{
	F_INPUT_FLAG_PRESS				= F_BIT(0),		// Pressed flag
	F_INPUT_FLAG_RELEASE			= F_BIT(1),		// Released flag
	F_INPUT_FLAG_REPEAT				= F_BIT(2),		// Repeat flag
	F_INPUT_FLAG_VALUECHANGED		= F_BIT(3),		// Value changed flag
};

// Event types
enum FInputEventType
{
	F_INPUT_EVENTTYPE_SCANCODE,						// Scancode event
	F_INPUT_EVENTTYPE_CHAR,							// Single character
	F_INPUT_EVENTTYPE_TEXT,							// Multiple characters. Emiited between StartTextInput and EndTextInput calls
};

// ----------------------------------------------------------------
// Class:		FInputEventScanCode
// Description: N/A
// ----------------------------------------------------------------
class FInputEventScanCode
{
public:
	// Construct event
	void Construct(FInputScanCode ScanCode, uint16 Value, uint8 Flags);

	// Returns true if the scan code was pressed
	int IsPress() const { return m_Flags & F_INPUT_FLAG_PRESS; }
	// Returns true if the scan code was a repeat
	int IsRepeat() const { return m_Flags & F_INPUT_FLAG_REPEAT; }
	// Returns true if the scan code was released
	int IsRelease() const { return m_Flags & F_INPUT_FLAG_RELEASE; }
	// Returns true if the value of the scan code was changed on this input frame
	int IsValueChanged() const { return m_Flags & F_INPUT_FLAG_VALUECHANGED; }

	// Returns true if this is a mouse scan code
	bool IsMouseScanCode() const;
	// Returns true if this is a joystick scan code
	bool IsJoystickScanCode() const;
	// Returns true if this is a keyboard scan code
	bool IsKeyboardScanCode() const;

	// Returns the actual scan code
	FInputScanCode GetScanCode() const { return m_ScanCode; }
	// Returns the analog value of the scan code
	uint16 GetValue() const { return m_Value; }
	// Returns the analog value of the scan code
	fp32 GetValuef() const { return m_Value / 65535.0f; }

private:
	FInputScanCode m_ScanCode : 16;
	uint16 m_Value;
	uint8 m_Flags;
};

// ----------------------------------------------------------------
// Class:		FInputEventChar
// Description: N/A
// ----------------------------------------------------------------
class FInputEventChar
{
public:
	// Construct event
	void Construct(char Char) { m_Char = Char; }

	// Returns the actual character
	char GetChar() const { return m_Char; }
	// Returns the actual character as a string
	FString GetCharAsString() const;

private:
	char m_Char;
};

// ----------------------------------------------------------------
// Class:		FInputEventText
// Description: N/A
// ----------------------------------------------------------------
class FInputEventText
{
public:
	// Construct event
	void Construct(const char* pText);

	// Returns text
	FString GetText() const { return m_Text; }

private:
	char m_Text[F_INPUT_MAX_TEXT_LENGTH];
};

// ----------------------------------------------------------------
// Class:		FInputEvent
// Description: N/A
// ----------------------------------------------------------------
class FInputEvent
{
public:
	// Construct scan code event
	void ConstructScanCodeEvent(int iDevice, FInputScanCode ScanCode, uint16 Value, uint8 Flags);
	// Construct char event
	void ConstructCharEvent(int iDevice, char Char);
	// Constrcut text event
	void ConstructTextEvent(int iDevice, const char* pText);

	// Returns the device index that emitted this event
	int GetDeviceIndex() const { return m_iDevice; }

	// Returns true if this is a scan code event
	bool IsScanCodeEvent() const { return m_Type == F_INPUT_EVENTTYPE_SCANCODE; }
	// Returns true if this is a single character event
	bool IsCharEvent() const { return m_Type == F_INPUT_EVENTTYPE_CHAR; }
	// Returns true if this is a text event
	bool IsTextEvent() const { return m_Type == F_INPUT_EVENTTYPE_TEXT; }

	// Return the scan code event
	const FInputEventScanCode& GetScanCodeEvent() const;
	// Return the character event
	const FInputEventChar& GetCharEvent() const;
	// Return the text event
	const FInputEventText& GetTextEvent() const;

private:
	FInputEventType m_Type : 4;
	uint8 m_iDevice : 4;

	union
	{
		FInputEventScanCode m_ScanCodeEvent;
		FInputEventChar m_CharEvent;
		FInputEventText m_TextEvent;
	};
};

// ----------------------------------------------------------------
// Class:		FInputState
// Description: N/A
// ----------------------------------------------------------------
class FInputState
{
	enum
	{
		KEYSTATE_DOWN = F_BIT(0),
	};

	struct LRepeatState
	{
		LRepeatState() : m_Key(-1), m_iDevice(0), m_TimeLeft(0.0f) { }

		int16 m_Key;
		int16 m_iDevice;
		fp32 m_TimeLeft;
	};

public:
	FInputState();
	~FInputState();

	// Tick input frame
	void Tick(const FStepInfo&);

	// Returns true if the specified key is down
	bool IsDown(FInputScanCode ScanCode, int iDevice = 0) const;
	// Returns true if the specified key was pressed
	bool IsPressed(FInputScanCode ScanCode, int iDevice = 0) const;
	// Returns true if the specified key was released
	bool IsReleased(FInputScanCode ScanCode, int iDevice = 0) const;
	// Returns true if any of the keyboard modifiers (ctrl, alt, shift) is down
	bool IsModifierDown(int iDevice = 0) const;
	// Returns the value of the specified key in [0, 65535]
	uint16 GetValue(FInputScanCode ScanCode, int iDevice = 0) const;
	// Returns the value of the specified key in [0, 1]
	fp32 GetValuef(FInputScanCode ScanCode, int iDevice = 0) const;
	// Returns the mouse cursor position
	ivec2 GetMousePosition(int iDevice = 0) const;
	// Returns the mouse cursor movement
	ivec2 GetMouseMovement(int iDevice = 0) const;
	// Returns the mouse cursor movement in floating point
	vec2 GetMouseMovementf(int iDevice = 0) const;

	// Add an event to the queue
	void AddEvent(const FInputEvent&);
	// Get an event from the queue. Returns false if queue was empty
	bool PollEvent(FInputEvent& rEvent);
	// Clear event queue
	void ClearEvents();

	// Update mouse movement
	void UpdateMouse(int iDevice, const ivec2& Position, const ivec2& Movement);
	// Update scan code state
	void UpdateScanCode(int iDevice, FInputScanCode ScanCode, uint16 Value, int ForcePressOrRelease = 0);

	// Start emitting char repeat events if enabled
	void RepeatStart(int iDevice, char Char);
	// Stop emitting char repeat events if enabled. Pass 0 as char to force
	void RepeatStop(int iDevice, char Char);
	// Start emitting scan code repeat events if enabled
	void RepeatStart(int iDevice, FInputScanCode ScanCode);
	// Stop emitting scan code repeat events if enabled
	void RepeatStop(int iDevice, FInputScanCode ScanCode);

private:
	// Sent repeat event
	void RepeatUpdate(const FStepInfo&);

private:
	FArray<FInputEvent> m_Events;

	LRepeatState m_RepeatChar;
	LRepeatState m_RepeatScanCode;

	uint32 m_FrameIndex;

	uint32 m_ScanCodeFrameIndex[F_INPUT_MAX_SCANCODES][F_INPUT_MAX_DEVICES];
	uint16 m_ScanCodeValue[F_INPUT_MAX_SCANCODES][F_INPUT_MAX_DEVICES];
	uint8 m_ScanCodeState[F_INPUT_MAX_SCANCODES][F_INPUT_MAX_DEVICES];
};

// ----------------------------------------------------------------
// Class:		FInputDriver
// Description: N/A
// ----------------------------------------------------------------
class FInputDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FInputDriver, FDeviceDriver);

public:
	// Install driver
	virtual bool Install() pure;
	// Uninstall driver
	virtual void Uninstall() pure;

	// Start emitting text events
	virtual void StartTextInput() pure;
	// Stop emitting text events
	virtual void StopTextInput() pure;

	// Shows the operating system mouse cursor
	virtual void ShowSystemMouseCursor() { }
	// Hides the operating system mouse cursor
	virtual void HideSystemMouseCursor() { }

	// Creates a new input state
	FSharedPtr<FInputState> CreateState();

	// Translate scan code to string
	static FString TranslateScanCodeToName(FInputScanCode);
	// Translate string to scan code
	static FInputScanCode TranslateNameToScanCode(const FString&);

protected:
	FArray< FWeakPtr<FInputState> > m_States;
};
