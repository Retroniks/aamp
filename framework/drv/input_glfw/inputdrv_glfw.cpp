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

	virtual void OnSystemUpdate(const FStepInfo&);

	virtual FSharedPtr<FInputState> CreateState();

	virtual void StartTextInput() { }
	virtual void StopTextInput() { }

	virtual void ShowSystemMouseCursor();
	virtual void HideSystemMouseCursor();

	virtual bool IsResponding() const { return true; }

	FInputState& GetLocalState() { return m_State; }

	static FInputDriver_GLFW* ms_pThis;

private:
	FInputState m_State;
	FArray< FWeakPtr<FInputState> > m_States;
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
	FInputState& rLocalState = FInputDriver_GLFW::ms_pThis->GetLocalState();

	if (Action == GLFW_PRESS)
		rLocalState.UpdateScanCode(0, FInputScanCode(F_INPUT_MOUSE_0 + Button), F_INPUT_VALUE_ONE);
	else if (Action == GLFW_RELEASE)
		rLocalState.UpdateScanCode(0, FInputScanCode(F_INPUT_MOUSE_0 + Button), F_INPUT_VALUE_ZERO);
}

static void MouseWheelCallback(int Pos)
{
	static int LastPos = Pos;
	int Delta = Pos - LastPos;
	LastPos = Pos;

	FInputState& rLocalState = FInputDriver_GLFW::ms_pThis->GetLocalState();

	if (Delta > 0)
	{
		rLocalState.UpdateScanCode(0, F_INPUT_MOUSE_WHEEL_POS, Delta, F_INPUT_FLAG_PRESS);
		rLocalState.UpdateScanCode(0, F_INPUT_MOUSE_WHEEL_POS, Delta, F_INPUT_FLAG_RELEASE);
	}
	else if (Delta < 0)
	{
		rLocalState.UpdateScanCode(0, F_INPUT_MOUSE_WHEEL_NEG, -Delta, F_INPUT_FLAG_PRESS);
		rLocalState.UpdateScanCode(0, F_INPUT_MOUSE_WHEEL_NEG, -Delta, F_INPUT_FLAG_RELEASE);
	}
}

static void KeyCallback(int Key, int Action)
{
	Key = TranslateKey(Key);
	if (Key < 0)
		return;

	FInputState& rLocalState = FInputDriver_GLFW::ms_pThis->GetLocalState();
	FInputScanCode ScanCode = FInputScanCode(Key);

	if (Action == GLFW_PRESS)
	{
		rLocalState.UpdateScanCode(0, ScanCode, F_INPUT_VALUE_ONE);
		rLocalState.RepeatStart(0, ScanCode);
	}
	else if (Action == GLFW_RELEASE)
	{
		rLocalState.UpdateScanCode(0, ScanCode, F_INPUT_VALUE_ZERO);
		rLocalState.RepeatStop(0, ScanCode);

		if (FIsGraph(Key))
			rLocalState.RepeatStop(0, (char)Key);
	}
}

void CharCallback(int Char, int Action)
{
	FInputState& rLocalState = FInputDriver_GLFW::ms_pThis->GetLocalState();

	if (Action == GLFW_PRESS)
	{
		FInputEvent Event;
		Event.ConstructCharEvent(0, Char);

		rLocalState.AddEvent(Event);
		rLocalState.RepeatStart(0, Char);
	}
	else if (Action == GLFW_RELEASE)
	{
		rLocalState.RepeatStop(0, Char);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Install
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FInputDriver_GLFW::Install()
{
	ms_pThis = this;

	glfwSetKeyCallback(KeyCallback);
	glfwSetCharCallback(CharCallback);
	glfwSetMouseWheelCallback(MouseWheelCallback);
	glfwSetMouseButtonCallback(MouseButtonCallback);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Uninstall
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::Uninstall()
{
	glfwSetKeyCallback(0x0);
	glfwSetCharCallback(0x0);
	glfwSetMouseWheelCallback(0x0);
	glfwSetMouseButtonCallback(0x0);

	ms_pThis = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnSystemUpdate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_GLFW::OnSystemUpdate(const FStepInfo& StepInfo)
{
	// Get mouse position
	ivec2 MousePosition;
	glfwGetMousePos(&MousePosition.x, &MousePosition.y);

	static ivec2 LastMousePosition = MousePosition;
	ivec2 MouseMovement = MousePosition - LastMousePosition;

	m_State.UpdateMouse(0, MousePosition, MouseMovement);

	for (int i = m_States.GetSize(); i--;)
	{
		FSharedPtr<FInputState> State = m_States[i].Lock();

		if (State)
			*State = m_State;
		else
			m_States.RemoveAt(i);
	}

	m_State.ClearEvents();
	m_State.Tick(StepInfo);

	LastMousePosition = MousePosition;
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
/*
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
*/