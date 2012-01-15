// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputdrv_glfw.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/libc.h>
#include <framework/base/adt/string.h>
#include <framework/base/stepinfo.h>
#include <framework/input/inputdrv.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputDriver_GLFW
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputDriver_GLFW : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_GLFW, FInputDriver);

public:
	~FInputDriver_GLFW() { Uninstall(); }

	virtual bool Install();
	virtual void Uninstall();

	virtual void OnUpdate(const FStepInfo&);

	virtual FSharedPtr<FInputState> CreateState();

	virtual void StartTextInput() { }
	virtual void StopTextInput() { }

	virtual void ShowSystemMouseCursor();
	virtual void HideSystemMouseCursor();

	virtual bool IsResponding() const { return true; }

	void Press(FInputScanCode Code, int iDevice);
	void Release(FInputScanCode Code, int iDevice);

	static FInputDriver_GLFW* ms_pThis;

private:
	FInputState m_InternalState;
	FArray< FWeakPtr<FInputState> > m_States;
	ivec2 m_LastMousePos;
};

F_CLASS_REGISTER_EX(FInputDriver_GLFW, "GLFWInputDrv");

FInputDriver_GLFW* FInputDriver_GLFW::ms_pThis = 0x0;

static int TranslateKey(int Key)
{
	switch (Key)
	{
	case '0':
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
	case '9':
		return F_INPUT_KEY_0 + Key - '0';
	case 'A':
	case 'B':
	case 'C':
	case 'D':
	case 'E':
	case 'F':
	case 'G':
	case 'H':
	case 'I':
	case 'J':
	case 'K':
	case 'L':
	case 'M':
	case 'N':
	case 'O':
	case 'P':
	case 'Q':
	case 'R':
	case 'S':
	case 'T':
	case 'U':
	case 'V':
	case 'W':
	case 'X':
	case 'Y':
	case 'Z':
		return F_INPUT_KEY_A + Key - 'A';

	case GLFW_KEY_SPACE:		return F_INPUT_KEY_SPACE;
	case GLFW_KEY_ESC:			return F_INPUT_KEY_ESC;
	case GLFW_KEY_F1:			return F_INPUT_KEY_F1;
	case GLFW_KEY_F2:			return F_INPUT_KEY_F2;
	case GLFW_KEY_F3:			return F_INPUT_KEY_F3;
	case GLFW_KEY_F4:			return F_INPUT_KEY_F4;
	case GLFW_KEY_F5:			return F_INPUT_KEY_F5;
	case GLFW_KEY_F6:			return F_INPUT_KEY_F6;
	case GLFW_KEY_F7:			return F_INPUT_KEY_F7;
	case GLFW_KEY_F8:			return F_INPUT_KEY_F8;
	case GLFW_KEY_F9:			return F_INPUT_KEY_F9;
	case GLFW_KEY_F10:			return F_INPUT_KEY_F10;
	case GLFW_KEY_F11:			return F_INPUT_KEY_F11;
	case GLFW_KEY_F12:			return F_INPUT_KEY_F12;
	case GLFW_KEY_UP:			return F_INPUT_KEY_UP;
	case GLFW_KEY_DOWN:			return F_INPUT_KEY_DOWN;
	case GLFW_KEY_LEFT:			return F_INPUT_KEY_LEFT;
	case GLFW_KEY_RIGHT:		return F_INPUT_KEY_RIGHT;
	case GLFW_KEY_LSHIFT:		return F_INPUT_KEY_LSHIFT;
	case GLFW_KEY_RSHIFT:		return F_INPUT_KEY_RSHIFT;
	case GLFW_KEY_LCTRL:		return F_INPUT_KEY_LCTRL;
	case GLFW_KEY_RCTRL:		return F_INPUT_KEY_RCTRL;
	case GLFW_KEY_LALT:			return F_INPUT_KEY_LALT;
	case GLFW_KEY_RALT:			return F_INPUT_KEY_RALT;
	case GLFW_KEY_TAB:			return F_INPUT_KEY_TAB;
	case GLFW_KEY_ENTER:		return F_INPUT_KEY_ENTER;
	case GLFW_KEY_BACKSPACE:	return F_INPUT_KEY_BACKSPACE;
	case GLFW_KEY_INSERT:		return F_INPUT_KEY_INSERT;
	case GLFW_KEY_DEL:			return F_INPUT_KEY_DELETE;
	case GLFW_KEY_PAGEUP:		return F_INPUT_KEY_PAGEUP;
	case GLFW_KEY_PAGEDOWN:		return F_INPUT_KEY_PAGEDOWN;
	case GLFW_KEY_HOME:			return F_INPUT_KEY_HOME;
	case GLFW_KEY_END:			return F_INPUT_KEY_END;

	default:					return -1;
	}
}

static void MouseButtonCallback(int Button, int Action)
{
	if (Action == GLFW_PRESS)
		FInputDriver_GLFW::ms_pThis->Press(FInputScanCode(F_INPUT_MOUSE_0 + Button), 0);
	else if (Action == GLFW_RELEASE)
		FInputDriver_GLFW::ms_pThis->Release(FInputScanCode(F_INPUT_MOUSE_0 + Button), 0);
}

static void KeyCallback(int Key, int Action)
{
	Key = TranslateKey(Key);
	if (Key < 0)
		return;

	if (Action == GLFW_PRESS)
		FInputDriver_GLFW::ms_pThis->Press(FInputScanCode(Key), 0);
	else if (Action == GLFW_RELEASE)
		FInputDriver_GLFW::ms_pThis->Release(FInputScanCode(Key), 0);

	//if (Action == GLFW_PRESS)
	//	g_KeyFlags[Key] = F_INPUT_FLAG_PRESS | F_INPUT_FLAG_DOWN;
	//else
	//	g_KeyFlags[Key] = F_INPUT_FLAG_RELEASE;

	//if (Action == GLFW_RELEASE && FIsGraph(Key))
	//	g_CharFlags[Key] = F_INPUT_FLAG_RELEASE;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Install
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputDriver_GLFW::Install()
{
	ms_pThis = this;

	glfwSetMouseButtonCallback(MouseButtonCallback);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Uninstall
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::Uninstall()
{
	ms_pThis = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnUpdate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::OnUpdate(const FStepInfo&)
{
	// Get mouse position
	ivec2 MousePosition;
	glfwGetMousePos(&MousePosition.x, &MousePosition.y);

	// And mouse movement
	ivec2 MouseMovement = m_LastMousePos - MousePosition;

	m_InternalState.m_MousePosition = MousePosition;
	m_InternalState.m_MouseMovement = MouseMovement;

	for (int i = m_States.GetSize(); i--;)
	{
		FSharedPtr<FInputState> State = m_States[i].Lock();

		if (State)
			*State = m_InternalState;
		else
			m_States.RemoveAt(i);
	}

	m_InternalState.ClearEvents();

	m_LastMousePos = MousePosition;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateState
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSharedPtr<FInputState> FInputDriver_GLFW::CreateState()
{
	FSharedPtr<FInputState> State(FNew FInputState);
	m_States.PushBack(State);
	return State;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ShowSystemMouseCursor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::ShowSystemMouseCursor()
{
	glfwEnable(GLFW_MOUSE_CURSOR);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HideSystemMouseCursor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::HideSystemMouseCursor()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Press
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::Press(FInputScanCode Code, int iDevice)
{
	m_InternalState.Press(Code, iDevice);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Release
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::Release(FInputScanCode Code, int iDevice)
{
	m_InternalState.Release(Code, iDevice);
}

#if 0

namespace
{
uint8 g_KeyFlags[GLFW_KEY_LAST];
uint8 g_CharFlags[128];

FSet<FInputDevice*> g_Controllers;

void KeyCallback(int Key, int Action)
{
	if (Action == GLFW_PRESS)
		g_KeyFlags[Key] = F_INPUT_FLAG_PRESS | F_INPUT_FLAG_DOWN;
	else
		g_KeyFlags[Key] = F_INPUT_FLAG_RELEASE;

	if (Action == GLFW_RELEASE && FIsGraph(Key))
		g_CharFlags[Key] = F_INPUT_FLAG_RELEASE;
}

void CharCallback(int Char, int Action)
{
	char Upper = FToUpper(Char);
	char Lower = FToLower(Char);

	g_CharFlags[Upper] = F_INPUT_FLAG_RELEASE;
	g_CharFlags[Lower] = F_INPUT_FLAG_RELEASE;

	if (Action == GLFW_PRESS)
		g_CharFlags[Char] = F_INPUT_FLAG_PRESS | F_INPUT_FLAG_DOWN;
}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FInputDeviceGamePad
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FInputDeviceGamePad::FInputDeviceGamePad(int iGamePad)
{
	m_iGamePad = GLFW_JOYSTICK_1 + iGamePad;
	m_bConnected = false;
	m_nAxes = 0;
	m_nButtons = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FInputDeviceGamePad
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FInputDeviceGamePad::~FInputDeviceGamePad()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDeviceGamePad::Update(const FStepInfo&)
{
	F_SCOPE(FInputDeviceGamePad::Update);

	if (m_bConnected)
	{
		glfwGetJoystickPos(m_iGamePad, m_Axes, m_nAxes);
		glfwGetJoystickButtons(m_iGamePad, m_Buttons, m_nButtons);

		// Safezones
		for (int i = 0; i < m_nAxes; i++)
		{
			if (FAbs(m_Axes[i]) < 0.05f)
				m_Axes[i] = 0.0f;
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnAdd
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDeviceGamePad::OnAdd()
{
	m_bConnected = glfwGetJoystickParam(m_iGamePad, GLFW_PRESENT) != 0;
	m_nAxes = glfwGetJoystickParam(m_iGamePad, GLFW_AXES);
	m_nButtons = glfwGetJoystickParam(m_iGamePad, GLFW_BUTTONS);

	m_nAxes = FMin(m_nAxes, MAX_AXES);
	m_nButtons = FMin(m_nButtons, MAX_BUTTONS);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnRemove
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDeviceGamePad::OnRemove()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetAxis
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FInputDeviceGamePad::GetAxis(int iAxis) const
{
	F_ASSERT(iAxis >= 0 && iAxis < m_nAxes);
	return m_Axes[iAxis];
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FInputDeviceGamePad::GetButton(int iButton) const
{
	F_ASSERT(iButton >= 0 && iButton < m_nButtons);
	return m_Buttons[iButton];
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
FInputDeviceMouse::FInputDeviceMouse()
{
	m_OldX = 0;
	m_OldY = 0;
	m_MovementX = 0;
	m_MovementY = 0;
	m_bButtonEvents = false;

	FMemZero(m_ButtonFlags, sizeof(m_ButtonFlags));
}

void FInputDeviceMouse::OnAdd()
{
	int x, y;
	glfwGetMousePos(&x, &y);

	m_OldX = x;
	m_OldY = y;
}

void FInputDeviceMouse::Update(const FStepInfo&)
{
	F_SCOPE(FInputDeviceMouse::Update);

	/*
	ClearEvents();

	int x, y;
	glfwGetMousePos(&x, &y);

	m_MovementX = x - m_OldX;
	m_MovementY = y - m_OldY;
	m_OldX = x;
	m_OldY = y;

	// Mouse wheel
	int WheelValue = glfwGetMouseWheel();

	if (WheelValue)
		AddEvent(F_INPUT_MOUSE_WHEEL_POS, -1, 0, WheelValue);

	// Button status
	for (int i = 0; i < F_INPUT_MB_MAX; i++)
	{
		int status = glfwGetMouseButton(i);

		if (status == GLFW_PRESS)
		{
			if (m_ButtonFlags[i] & F_INPUT_FLAG_DOWN)
			{
				m_ButtonFlags[i] &= ~F_INPUT_FLAG_PRESS;
			}
			else
			{
				m_ButtonFlags[i] |= F_INPUT_FLAG_PRESS;

				if (m_bButtonEvents)
					AddEvent(i, -1, F_INPUT_FLAG_PRESS);
			}

			m_ButtonFlags[i] |= F_INPUT_FLAG_DOWN;
		}
		else
		{
			if (m_ButtonFlags[i] & F_INPUT_FLAG_DOWN)
			{
				m_ButtonFlags[i] |= F_INPUT_FLAG_RELEASE;

				if (m_bButtonEvents)
					AddEvent(i, -1, F_INPUT_FLAG_RELEASE);
			}
			else
				m_ButtonFlags[i] &= ~F_INPUT_FLAG_RELEASE;

			m_ButtonFlags[i] &= ~F_INPUT_FLAG_DOWN;
		}
	}
	*/
}

bool FInputDeviceMouse::IsButtonDown(FMouseButton Button) const
{
	return (m_ButtonFlags[Button] & F_INPUT_FLAG_DOWN) != 0;
}

bool FInputDeviceMouse::IsButtonPressed(FMouseButton Button) const
{
	return (m_ButtonFlags[Button] & F_INPUT_FLAG_PRESS) != 0;
}

bool FInputDeviceMouse::IsButtonReleased(FMouseButton Button) const
{
	return (m_ButtonFlags[Button] & F_INPUT_FLAG_RELEASE) != 0;
}

bool FInputDeviceMouse::IsAnyButtonPressed() const
{
	for (int i = 0; i < F_INPUT_MB_MAX; i++)
		if (m_ButtonFlags[i] & F_INPUT_FLAG_PRESS)
			return true;

	return false;
}

void FInputDeviceMouse::SetButtonEvents(bool b)
{
	m_Events.Clear();
	m_bButtonEvents = b;
}

ivec2 FInputDeviceMouse::GetCursorPosition() const
{
	int x, y;
	glfwGetMousePos(&x, &y);
	return ivec2(x, y);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
FInputDeviceKeyboard::FInputDeviceKeyboard()
{
	m_TimeLeft = 0.0f;
	m_bKeyReapat = false;
	m_bKeyEvents = false;
	m_bCharEvents = false;
	m_LastPressedKey = -1;
	m_LastPressedChar = -1;

	SetKeyRepeatRate(0.025f);
	SetKeyRepeatDelay(0.3f);

	FMemZero(g_KeyFlags, sizeof(g_KeyFlags));
}

void FInputDeviceKeyboard::Update(const FStepInfo& StepInfo)
{
	F_SCOPE(FInputDeviceKeyboard::Update);

	ClearEvents();

	// Handle events
	if (m_bKeyEvents)
	{
		for (int i = 0; i < GLFW_KEY_LAST; i++)
		{
			if (g_KeyFlags[i] & F_INPUT_FLAG_PRESS)
				AddEvent(i, -1, F_INPUT_FLAG_PRESS);
			else if (g_KeyFlags[i] & F_INPUT_FLAG_RELEASE)
				AddEvent(i, -1, F_INPUT_FLAG_RELEASE);
		}
	}

	if (m_bCharEvents)
	{
		for (int i = 0; i < 128; i++)
		{
			if (g_CharFlags[i] & F_INPUT_FLAG_PRESS)
				AddEvent(-1, i, F_INPUT_FLAG_PRESS);
			else if (g_CharFlags[i] & F_INPUT_FLAG_RELEASE)
				AddEvent(-1, i, F_INPUT_FLAG_RELEASE);
		}
	}

	// Handle key repeat
	if (m_bKeyReapat && (m_bKeyEvents || m_bCharEvents))
	{
		// Check if a key is pressed
		if (m_bKeyEvents)
		{
			for (int i = 0; i < GLFW_KEY_LAST; i++)
			{
				if (g_KeyFlags[i] & F_INPUT_FLAG_PRESS)
				{
					m_TimeLeft = m_KeyRepeatDelay;
					m_LastPressedKey = i;
					m_LastPressedChar = -1;
					break;
				}
			}
		}

		// Check if a char is pressed
		if (m_bCharEvents)
		{
			for (int i = 0; i < 128; i++)
			{
				if (g_CharFlags[i] & F_INPUT_FLAG_PRESS)
				{
					m_TimeLeft = m_KeyRepeatDelay;
					m_LastPressedKey = -1;
					m_LastPressedChar = i;
					break;
				}
				else if (g_CharFlags[i] & F_INPUT_FLAG_RELEASE)
				{
					m_LastPressedKey = -1;
					m_LastPressedChar = -1;
				}
			}
		}

		int Flags = 0;

		if (m_LastPressedKey != -1)
			Flags = g_KeyFlags[m_LastPressedKey];
		else if (m_LastPressedChar != -1)
			Flags = g_CharFlags[m_LastPressedChar];

		if (Flags & F_INPUT_FLAG_DOWN)
		{
			m_TimeLeft -= StepInfo.GetDeltaTime();

			if (m_TimeLeft <= 0.0f)
			{
				m_TimeLeft = m_KeyRepeatRate;
				AddEvent(m_LastPressedKey, m_LastPressedChar, F_INPUT_FLAG_PRESS | F_INPUT_FLAG_REPEAT);
			}
		}
		else
		{
			m_LastPressedKey = -1;
			m_LastPressedChar = -1;
		}
	}
}

bool FInputDeviceKeyboard::IsKeyDown(int Key) const
{
	F_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & F_INPUT_FLAG_DOWN) != 0;
}

bool FInputDeviceKeyboard::IsKeyPressed(int Key) const
{
	F_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & F_INPUT_FLAG_PRESS) != 0;
}

bool FInputDeviceKeyboard::IsKeyReleased(int Key) const
{
	F_ASSERT(Key < GLFW_KEY_LAST);
	return (g_KeyFlags[Key] & F_INPUT_FLAG_RELEASE) != 0;
}

void FInputDeviceKeyboard::SetKeyRepeat(bool b)
{
	m_bKeyReapat = b;
}

void FInputDeviceKeyboard::SetKeyEvents(bool b)
{
	m_Events.Clear();
	m_bKeyEvents = b;
}

void FInputDeviceKeyboard::SetCharEvents(bool b)
{
	m_Events.Clear();
	m_bCharEvents = b;
}

void FInputDeviceKeyboard::SetKeyRepeatRate(fp32 t)
{
	m_KeyRepeatRate = t;
}

void FInputDeviceKeyboard::SetKeyRepeatDelay(fp32 t)
{
	m_KeyRepeatDelay = t;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FInputDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FInputDevice::~FInputDevice()
{
	NInputKit::RemoveController(this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDevice::AddEvent(int Key, int Char, int Flags, int Value)
{
	LEvent Event;

	Event.m_Key = Key;
	Event.m_Char = Char;
	Event.m_Value = Value;
	Event.m_Flags = Flags;

	m_Events.PushBack(Event);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PeekEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputDevice::PeekEvent(LEvent& rEvent)
{
	if (m_Events.IsEmpty())
		return false;

	rEvent = m_Events.GetLast();
	m_Events.PopBack();

	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NInputKit::Initialize()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
	glfwDisable(GLFW_AUTO_POLL_EVENTS);
	glfwSetKeyCallback(KeyCallback);
	glfwSetCharCallback(CharCallback);
	glfwSetMouseWheel(0);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Finalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool NInputKit::Finalize()
{
	g_Controllers.Clear();

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NInputKit::Update(const FStepInfo& StepInfo)
{
	F_SCOPE(NInputKit::Update);

	for (int i = 0; i < GLFW_KEY_LAST; i++)
	{
		if (g_KeyFlags[i] & F_INPUT_FLAG_PRESS)
			g_KeyFlags[i] &= ~F_INPUT_FLAG_PRESS;

		if (g_KeyFlags[i] & F_INPUT_FLAG_RELEASE)
			g_KeyFlags[i] = 0;
	}

	for (int i = 0; i < 128; i++)
	{
		if (g_CharFlags[i] & F_INPUT_FLAG_PRESS)
			g_CharFlags[i] &= ~F_INPUT_FLAG_PRESS;

		if (g_CharFlags[i] & F_INPUT_FLAG_RELEASE)
			g_CharFlags[i] = 0;
	}

	glfwPollEvents();

	for (int i = 0;  i < g_Controllers.GetSize(); i++)
		g_Controllers[i]->Update(StepInfo);

	glfwSetMouseWheel(0);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddController
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NInputKit::AddController(FInputDevice* pController)
{
	if (g_Controllers.Insert(pController))
		pController->OnAdd();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveController
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NInputKit::RemoveController(FInputDevice* pController)
{
	if (g_Controllers.Remove(pController))
		pController->OnRemove();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ShowMouseCursor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NInputKit::ShowSystemCursor()
{
	glfwEnable(GLFW_MOUSE_CURSOR);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HideMouseCursor
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NInputKit::HideSystemCursor()
{
	glfwDisable(GLFW_MOUSE_CURSOR);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int NInputKit::TranslateKey(const FString& Name)
{
	int Len = Name.GetLength();

	if (Len > 1)
	{
		FString NameLower = Name.GetLowerCase();
		STranslateKey* pT = g_pTranslateKey;

		while (pT)
		{
			if (NameLower == pT->m_pName)
				return pT->m_Key;

			pT++;
		}

		return -1;
	}
	else
		return FToUpper(Name[0]);
}

#endif
