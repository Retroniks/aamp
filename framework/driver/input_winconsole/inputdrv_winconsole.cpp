// ----------------------------------------------------------------
// File: inputdrv_winconsole.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/driver/base_win/windows_h_pre.h>
#include <windows.h>
#include <framework/driver/base_win/windows_h_post.h>
#include <framework/input/inputdrv.h>

// ----------------------------------------------------------------
// Class:		FInputDriver_WinConsole
// Description: N/A
// ----------------------------------------------------------------
class FInputDriver_WinConsole : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_WinConsole, FInputDriver);

public:
	~FInputDriver_WinConsole() { Uninstall(); }

	virtual bool Install(bool bSupportGameController) override { return true; }
	virtual void Uninstall() override { }

	virtual void StartTextInput() override { }
	virtual void StopTextInput() override { }

	virtual void OnSystemUpdate(const FStepInfo&) override;

	bool ReadKey(int& rKeyCode, char& rChar);
};

F_CLASS_REGISTER_EX(FInputDriver_WinConsole, "ConsoleInputDrv");

// ----------------------------------------------------------------
// Function:	TranslateWindowsKeyCode
// Description: N/A
// ----------------------------------------------------------------
static int TranslateWindowsKeyCode(int KeyCode)
{
	switch (KeyCode)
	{
		case VK_SPACE:		return F_INPUT_KEY_SPACE;
		case VK_ESCAPE:		return F_INPUT_KEY_ESC;
		case VK_F1:			return F_INPUT_KEY_F1;
		case VK_F2:			return F_INPUT_KEY_F2;
		case VK_F3:			return F_INPUT_KEY_F3;
		case VK_F4:			return F_INPUT_KEY_F4;
		case VK_F5:			return F_INPUT_KEY_F5;
		case VK_F6:			return F_INPUT_KEY_F6;
		case VK_F7:			return F_INPUT_KEY_F7;
		case VK_F8:			return F_INPUT_KEY_F8;
		case VK_F9:			return F_INPUT_KEY_F9;
		case VK_F10:		return F_INPUT_KEY_F10;
		case VK_F11:		return F_INPUT_KEY_F11;
		case VK_F12:		return F_INPUT_KEY_F12;
		case VK_UP:			return F_INPUT_KEY_UP;
		case VK_DOWN:		return F_INPUT_KEY_DOWN;
		case VK_LEFT:		return F_INPUT_KEY_LEFT;
		case VK_RIGHT:		return F_INPUT_KEY_RIGHT;
		case VK_LSHIFT:		return F_INPUT_KEY_LSHIFT;
		case VK_RSHIFT:		return F_INPUT_KEY_RSHIFT;
		case VK_LCONTROL:	return F_INPUT_KEY_LCTRL;
		case VK_RCONTROL:	return F_INPUT_KEY_RCTRL;
		//case VK_MENU:		return F_INPUT_KEY_LALT;
		//case VK_MENU:		return F_INPUT_KEY_RALT;
		case VK_TAB:		return F_INPUT_KEY_TAB;
		case VK_RETURN:		return F_INPUT_KEY_RETURN;
		case VK_BACK:		return F_INPUT_KEY_BACKSPACE;
		case VK_INSERT:		return F_INPUT_KEY_INSERT;
		case VK_DELETE:		return F_INPUT_KEY_DELETE;
		case VK_PRIOR:		return F_INPUT_KEY_PAGEUP;
		case VK_NEXT:		return F_INPUT_KEY_PAGEDOWN;
		case VK_HOME:		return F_INPUT_KEY_HOME;
		case VK_END:		return F_INPUT_KEY_END;
		default:			return -1;
	}
}

// ----------------------------------------------------------------
// Function:	OnSystemUpdate
// Description: N/A
// ----------------------------------------------------------------
void FInputDriver_WinConsole::OnSystemUpdate(const FStepInfo& StepInfo)
{
	m_State->ClearEvents();
	m_State->Tick(StepInfo);

	int KeyCode = 0;
	char Char = 0;

	if (ReadKey(KeyCode, Char))
	{
		FInputEvent Event;

		if (FStringTools::IsPrint(Char))
		{
			Event.ConstructTextEvent(0, F_INPUT_INVALID_WINDOW, Char);
			m_State->AddEvent(Event);
		}

		const int ScanCode = TranslateWindowsKeyCode(KeyCode);
		if (ScanCode != -1)
		{
			Event.ConstructScanCodeEvent(0, F_INPUT_INVALID_WINDOW, (FInputScanCode)ScanCode, F_INPUT_VALUE_ONE, F_INPUT_FLAG_PRESS);
			m_State->AddEvent(Event);
		}
	}
}

// ----------------------------------------------------------------
// Function:	ReadKey
// Description: N/A
// ----------------------------------------------------------------
bool FInputDriver_WinConsole::ReadKey(int& rKeyCode, char& rChar)
{
	const int TimeoutMsec = 250;

	DWORD nEvents = 0;
	INPUT_RECORD Record;

	// Wait for input with timeout
	HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
	WaitForSingleObject(hStdin, TimeoutMsec);

	// If a key was pressed return the key code
	GetNumberOfConsoleInputEvents(hStdin, &nEvents);
	if (nEvents > 0 && ReadConsoleInput(hStdin, &Record, 1, &nEvents))
	{
		if (Record.EventType == KEY_EVENT && Record.Event.KeyEvent.bKeyDown)
		{
			rChar = Record.Event.KeyEvent.uChar.AsciiChar;
			rKeyCode = Record.Event.KeyEvent.wVirtualKeyCode;
			return true;
		}
	}

	// No key was pressed, just return false and cycle the main loop
	return false;
}
