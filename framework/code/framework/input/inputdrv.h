// ----------------------------------------------------------------
// File: inputdrv.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/sharedptr.h>
#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/math/vec2.h>
#include <framework/base/time/time.h>
#include <framework/driver/devicedriver.h>

class FStepInfo;

// Constants
inline constexpr int F_INPUT_MAX_DEVICES				= 4;
inline constexpr int F_INPUT_MAX_TEXT_LENGTH			= 32;
inline constexpr int F_INPUT_INVALID_WINDOW				= -1;
inline constexpr int F_INPUT_SCANCODE_MOUSE_START		= 0;
inline constexpr int F_INPUT_SCANCODE_MOUSE_NUM			= 16;
inline constexpr int F_INPUT_SCANCODE_MOUSE_BUTTON_NUM	= 8;
inline constexpr int F_INPUT_SCANCODE_GAMEPAD_START		= F_INPUT_SCANCODE_MOUSE_START + F_INPUT_SCANCODE_MOUSE_NUM;
inline constexpr int F_INPUT_SCANCODE_GAMEPAD_NUM		= 32;
inline constexpr int F_INPUT_SCANCODE_KEYBOARD_START	= F_INPUT_SCANCODE_GAMEPAD_START + F_INPUT_SCANCODE_GAMEPAD_NUM;
inline constexpr int F_INPUT_SCANCODE_KEYBOARD_NUM		= 128;

// Install flags
enum FInputInstallFlag
{
	F_INPUT_INSTALL_FLAG_NONE							= 0,			// No flags
	F_INPUT_INSTALL_FLAG_GAMEPAD						= F_BIT(0),		// Enable gamepad support
	F_INPUT_INSTALL_FLAG_FOCUS_CLICKTHROUGH				= F_BIT(1),		// Mouse clicks pass through when window gains focus
};

// Flags
enum FInputFlag
{
	F_INPUT_FLAG_PRESS									= F_BIT(0),		// Pressed flag
	F_INPUT_FLAG_RELEASE								= F_BIT(1),		// Released flag
	F_INPUT_FLAG_REPEAT									= F_BIT(2),		// Repeat flag
	F_INPUT_FLAG_VALUE_CHANGED							= F_BIT(3),		// Value changed flag
	F_INPUT_FLAG_DOUBLE_CLICK							= F_BIT(4),		// Double-click flag
};

// Scan codes
enum FInputScanCode : uint16
{
	// Mouse
	F_INPUT_MOUSE_0	= F_INPUT_SCANCODE_MOUSE_START,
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

	// Gamepad
	F_INPUT_GAMEPAD_A = F_INPUT_SCANCODE_GAMEPAD_START,
	F_INPUT_GAMEPAD_B,
	F_INPUT_GAMEPAD_X,
	F_INPUT_GAMEPAD_Y,
	F_INPUT_GAMEPAD_BACK,
	F_INPUT_GAMEPAD_GUIDE,
	F_INPUT_GAMEPAD_START,
	F_INPUT_GAMEPAD_LSTICK,
	F_INPUT_GAMEPAD_RSTICK,
	F_INPUT_GAMEPAD_LSHOULDER,
	F_INPUT_GAMEPAD_RSHOULDER,
	F_INPUT_GAMEPAD_DPAD_UP,
	F_INPUT_GAMEPAD_DPAD_DOWN,
	F_INPUT_GAMEPAD_DPAD_LEFT,
	F_INPUT_GAMEPAD_DPAD_RIGHT,
	F_INPUT_GAMEPAD_LEFTX_POS,
	F_INPUT_GAMEPAD_LEFTX_NEG,
	F_INPUT_GAMEPAD_LEFTY_POS,
	F_INPUT_GAMEPAD_LEFTY_NEG,
	F_INPUT_GAMEPAD_RIGHTX_POS,
	F_INPUT_GAMEPAD_RIGHTX_NEG,
	F_INPUT_GAMEPAD_RIGHTY_POS,
	F_INPUT_GAMEPAD_RIGHTY_NEG,
	F_INPUT_GAMEPAD_LTRIGGER,
	F_INPUT_GAMEPAD_RTRIGGER,

	// Keyboard
	F_INPUT_KEY_0 = F_INPUT_SCANCODE_KEYBOARD_START,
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
	F_INPUT_KEY_RETURN,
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

// Event types
enum FInputEventType
{
	F_INPUT_EVENTTYPE_SCANCODE,						// Scancode event
	F_INPUT_EVENTTYPE_TEXT,							// One or multiple characters
};

// ----------------------------------------------------------------
// Class:		FInputEventScanCode
// Description:	N/A
// ----------------------------------------------------------------
class FInputEventScanCode
{
public:
	// Construct event
	void Construct(FInputScanCode ScanCode, float32 Value, uint8 Flags);

	// Returns true if the scan code was pressed
	int IsPress() const { return m_Flags & F_INPUT_FLAG_PRESS; }
	// Returns true if the scan code was a repeat
	int IsRepeat() const { return m_Flags & F_INPUT_FLAG_REPEAT; }
	// Returns true if the scan code was released
	int IsRelease() const { return m_Flags & F_INPUT_FLAG_RELEASE; }
	// Returns true if the value of the scan code was changed on this input frame
	int IsValueChanged() const { return m_Flags & F_INPUT_FLAG_VALUE_CHANGED; }
	// Returns true if this press is a double-click
	int IsDoubleClick() const { return m_Flags & F_INPUT_FLAG_DOUBLE_CLICK; }

	// Returns true if this is a mouse scan code
	bool IsMouseScanCode() const;
	// Returns true if this is a mouse button scan code
	bool IsMouseButtonScanCode() const;
	// Returns true if this is a joystick scan code
	bool IsJoystickScanCode() const;
	// Returns true if this is a keyboard scan code
	bool IsKeyboardScanCode() const;

	// Returns the actual scan code
	FInputScanCode GetScanCode() const { return m_ScanCode; }
	// Returns the analog value of the scan code
	float32 GetValue() const { return m_Value; }

private:
	FInputScanCode m_ScanCode;
	uint16 m_Flags;
	float32 m_Value;
};

// ----------------------------------------------------------------
// Class:		FInputEventText
// Description:	N/A
// ----------------------------------------------------------------
class FInputEventText
{
public:
	// Construct event
	void Construct(const char Char);
	// Construct event
	void Construct(const char* pText);

	// Returns text
	FString GetText() const { return m_Text; }

private:
	char m_Text[F_INPUT_MAX_TEXT_LENGTH];
};

// ----------------------------------------------------------------
// Class:		FInputEvent
// Description:	N/A
// ----------------------------------------------------------------
class FInputEvent
{
public:
	// Construct scan code event
	void ConstructScanCodeEvent(int iDevice, int hWindow, FInputScanCode ScanCode, float32 Value, uint8 Flags);
	// Construct text event
	void ConstructTextEvent(int iDevice, int hWindow, const char Char);
	// Construct text event
	void ConstructTextEvent(int iDevice, int hWindow, const char* pText);

	// Returns the device index that emitted this event
	int GetDeviceIndex() const { return m_iDevice; }

	// Returns true if this is a scan code event
	bool IsScanCodeEvent() const { return m_Type == F_INPUT_EVENTTYPE_SCANCODE; }
	// Returns true if this is a text event
	bool IsTextEvent() const { return m_Type == F_INPUT_EVENTTYPE_TEXT; }

	// Return the scan code event
	const FInputEventScanCode& GetScanCodeEvent() const;
	// Return the text event
	const FInputEventText& GetTextEvent() const;

private:
	int m_iDevice;
	int m_hWindow;
	FInputEventType m_Type;

	union
	{
		FInputEventScanCode m_ScanCodeEvent;
		FInputEventText m_TextEvent;
	};
};

// ----------------------------------------------------------------
// Class:		FInputState
// Description:	N/A
// ----------------------------------------------------------------
class FInputState
{
	static constexpr int KEYSTATE_DOWN = F_BIT(0);

	struct LRepeatState
	{
		LRepeatState() : m_Key(-1), m_iDevice(0), m_hWindow(-1), m_TimeLeft() { }

		int m_Key;
		int m_iDevice;
		int m_hWindow;
		FDuration m_TimeLeft;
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
	// Returns the value of the specified key in [0, 1]
	float32 GetValue(FInputScanCode ScanCode, int iDevice = 0) const;
	// Returns the mouse cursor position
	ivec2 GetMousePosition(int iDevice = 0) const;
	// Returns mouse movement accumulated during the current input frame
	vec2 GetMouseMovement(int iDevice = 0) const;

	// Add an event to the queue
	void AddEvent(const FInputEvent&);
	// Get an event from the queue. Returns false if queue was empty
	bool PollEvent(FInputEvent& rEvent);
	// Clear event queue
	void ClearEvents();

	// Update mouse movement
	void UpdateMouse(int iDevice, int hWindow, const vec2& Position, const vec2& Movement);
	// Update scan code state
	void UpdateScanCode(int iDevice, int hWindow, FInputScanCode ScanCode, float32 Value, int ForcePressOrRelease = 0, int ExtraEventFlags = 0);
	// Update analog scan code value (no press/release semantics)
	void UpdateAnalogScanCode(int iDevice, int hWindow, FInputScanCode ScanCode, float32 Value);

	// Start emitting char repeat events if enabled
	void RepeatStart(int iDevice, int hWindow, char Char);
	// Stop emitting char repeat events if enabled. Pass 0 as char to force
	void RepeatStop(int iDevice, int hWindow, char Char);
	// Start emitting scan code repeat events if enabled
	void RepeatStart(int iDevice, int hWindow, FInputScanCode ScanCode);
	// Stop emitting scan code repeat events if enabled
	void RepeatStop(int iDevice, int hWindow, FInputScanCode ScanCode);

private:
	// Sent repeat event
	void RepeatUpdate(const FStepInfo&);

private:
	FArray<FInputEvent> m_Events;

	LRepeatState m_RepeatChar;
	LRepeatState m_RepeatScanCode;

	uint32 m_Frame;

	uint32 m_ScanCodeFrame[F_INPUT_MAX_SCANCODES][F_INPUT_MAX_DEVICES];
	float32 m_ScanCodeValue[F_INPUT_MAX_SCANCODES][F_INPUT_MAX_DEVICES];
	uint8 m_ScanCodeState[F_INPUT_MAX_SCANCODES][F_INPUT_MAX_DEVICES];
	vec2 m_MouseMovement[F_INPUT_MAX_DEVICES];
};

// ----------------------------------------------------------------
// Class:		FInputDriver
// Description:	N/A
// ----------------------------------------------------------------
class FInputDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FInputDriver, FDeviceDriver);

public:
	FInputDriver();
	~FInputDriver();

	// Install driver
	virtual bool Install(uint Flags /*FInputInstallFlag*/) pure;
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

	// Returns the input state object
	FSharedPtr<FInputState> GetState() { return m_State; }

	// Translate scan code to string
	static FString TranslateScanCodeToName(FInputScanCode);
	// Translate string to scan code
	static FInputScanCode TranslateNameToScanCode(const FString&);

protected:
	FSharedPtr<FInputState> m_State;
};
