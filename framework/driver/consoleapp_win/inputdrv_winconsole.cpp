// ----------------------------------------------------------------
// File: inputdrv_winconsole.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/driver/base_win/windows_h_pre.h>
#include <windows.h>
#include <framework/driver/base_win/windows_h_post.h>
#include <framework/base/system/system.h>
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

	virtual bool Install(uint /*Flags*/) override;
	virtual void Uninstall() override { }

	virtual void StartTextInput() override { }
	virtual void StopTextInput() override { }

	virtual void OnSystemUpdate(const FStepInfo&) override;

private:
	static constexpr DWORD MAX_EVENT_RECORDS = 8;
	INPUT_RECORD m_aEventRecords[MAX_EVENT_RECORDS];
};

F_CLASS_REGISTER_EX(FInputDriver_WinConsole, "ConsoleInputDrv");

// ----------------------------------------------------------------
// Function:	TranslateWindowsKeyCode
// Description: N/A
// ----------------------------------------------------------------
static FInputScanCode TranslateWindowsKeyCode(WORD VirtualKeyCode)
{
	switch (VirtualKeyCode)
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
		default:			return F_INPUT_UNASSIGNED;
	}
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FInputDriver_WinConsole::Install(uint /*Flags*/)
{
	const HANDLE hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
	if (hStdOut == INVALID_HANDLE_VALUE)
		return false;

	CONSOLE_SCREEN_BUFFER_INFO Info;
	if (!GetConsoleScreenBufferInfo(hStdOut, &Info))
		return false;

	// Broadcast initial console size
	const int nConsoleColumns = Info.srWindow.Right - Info.srWindow.Left + 1;
	const int nConsoleRows = Info.srWindow.Bottom - Info.srWindow.Top + 1;

	GetSystem().BroadcastMessage({ FSystemMessage::CONSOLE_SIZE_CHANGE, nConsoleColumns, nConsoleRows });

	return true;
}

// ----------------------------------------------------------------
// Function:	OnSystemUpdate
// Description: N/A
// ----------------------------------------------------------------
void FInputDriver_WinConsole::OnSystemUpdate(const FStepInfo& StepInfo)
{
	m_State->ClearEvents();
	m_State->Tick(StepInfo);

	DWORD nEvents = 0;
	DWORD nEventsRead = 0;

	// Get standard input handle
	const HANDLE hStdIn = GetStdHandle(STD_INPUT_HANDLE);
	F_ASSERT(hStdIn != INVALID_HANDLE_VALUE);

	// Wait for input with timeout
	const int TimeoutMsec = 250;
	WaitForSingleObject(hStdIn, TimeoutMsec);
	GetNumberOfConsoleInputEvents(hStdIn, &nEvents);

	if (nEvents > 0)
	{
		// Limit the number of events that can be read
		nEvents = FMin(nEvents, MAX_EVENT_RECORDS);

		// Read input events
		ReadConsoleInput(hStdIn, m_aEventRecords, nEvents, &nEventsRead);

		// Process events
		for (int i = 0; i < nEventsRead; i++)
		{
			const INPUT_RECORD& Record = m_aEventRecords[i];

			if (Record.EventType == KEY_EVENT && Record.Event.KeyEvent.bKeyDown)
			{
				const CHAR AsciiChar = Record.Event.KeyEvent.uChar.AsciiChar;
				const WORD VirtualKeyCode = Record.Event.KeyEvent.wVirtualKeyCode;

				if (FStringTools::IsPrint(AsciiChar))
				{
					FInputEvent Event;
					Event.ConstructTextEvent(0, F_INPUT_INVALID_WINDOW, AsciiChar);
					m_State->AddEvent(Event);
				}

				const FInputScanCode ScanCode = TranslateWindowsKeyCode(VirtualKeyCode);
				if (ScanCode != F_INPUT_UNASSIGNED)
				{
					FInputEvent Event;
					Event.ConstructScanCodeEvent(0, F_INPUT_INVALID_WINDOW, ScanCode, 1.0f, F_INPUT_FLAG_PRESS);
					m_State->AddEvent(Event);
				}
			}
			else if (Record.EventType == WINDOW_BUFFER_SIZE_EVENT)
			{
				// Resize event, update console size
				const COORD& NewSize = Record.Event.WindowBufferSizeEvent.dwSize;
				GetSystem().BroadcastMessage({ FSystemMessage::CONSOLE_SIZE_CHANGE, NewSize.X, NewSize.Y });
			}
		}
	}
}
