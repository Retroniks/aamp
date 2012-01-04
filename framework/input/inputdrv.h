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

// Key codes
enum FInputKey
{
	// Keyboard
	F_INPUT_KEY_SPACE					= 0x20,
	F_INPUT_KEY_ESC						= 0x100 + 1,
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
	F_INPUT_KEY_UP						= 0x100 + 27,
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

	// Mouse
	F_INPUT_MOUSE_0						= 0x200,
	F_INPUT_MOUSE_1,
	F_INPUT_MOUSE_2,
	F_INPUT_MOUSE_3,
	F_INPUT_MOUSE_4,
	F_INPUT_MOUSE_5,
	F_INPUT_MOUSE_6,
	F_INPUT_MOUSE_7,
	F_INPUT_MOUSE_WHEEL_POS,
	F_INPUT_MOUSE_WHEEL_NEG,

	// Joystick / Gamepad
	F_INPUT_JOY_0,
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

	F_INPUT_MAX_KEYS
};

// Event types
enum FInputEventType
{
	F_INPUT_EVENTTYPE_MOUSE,			// Mouse event
	F_INPUT_EVENTTYPE_KEYBOARD,			// Keyboard event
	F_INPUT_EVENTTYPE_JOYSTICK,			// Joystick event
	F_INPUT_EVENTTYPE_TEXTINPUT,		// Text input event
};

// Flags
enum FInputFlag
{
	F_INPUT_FLAG_DOWN					= F_BIT(0),
	F_INPUT_FLAG_PRESS					= F_BIT(1),
	F_INPUT_FLAG_RELEASE				= F_BIT(2),
	F_INPUT_FLAG_REPEAT					= F_BIT(3),
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct FInputEvent
{
	FInputEventType m_Type:4;
	uint8 m_iDevice:4;
	uint8 m_Flags;
	int16 m_Key;
	int16 m_Value;
	uint8 m_TextInput;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputState
{
public:
	// Returns true if the specified key is down
	bool IsKeyDown(int Key) const;
	// Returns true if the specified key was pressed
	bool IsKeyPressed(int Key) const;
	// Returns true if the specified key was released
	bool IsKeyReleased(int Key) const;
	// Returns the value of the specified key
	int16 GetKeyValue(int Key) const;
	// Returns the mouse cursor position
	ivec2 GetMousePosition() const;
	// Returns the mouse cursor movement
	ivec2 GetMouseMovement() const;
	// Returns the mouse cursor movement in floating point
	vec2 GetMouseMovementf() const;

	// Add an event to the queue
	void AddEvent(const FInputEvent&);
	// Get an event from the queue. Returns false if queue was empty
	bool PollEvent(FInputEvent& rEvent);
	// Clear event queue
	void ClearEvents();

private:
	FArray<FInputEvent> m_Events;
	uint32 m_KeyState[F_INPUT_MAX_KEYS];
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputDriver
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FInputDriver, FDeviceDriver);

public:
	// Creates a new input state
	virtual FSharedPtr<FInputState> CreateState();

	// Start emitting text input events
	virtual void StartTextInput() pure;
	// Stop emitting text input events
	virtual void StopTextInput() pure;

	// Shows the operating system mouse cursor
	virtual void ShowSystemMouseCursor() { }
	// Hides the operating system mouse cursor
	virtual void HideSystemMouseCursor() { }
};
