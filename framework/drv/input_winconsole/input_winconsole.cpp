// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: inputdrv_winconsole.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef F_PLATFORM_WINDOWS

#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN

#include <windows.h>
#include <framework/input/inputdrv.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FInputDriver_WinConsole
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FInputDriver_WinConsole : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_WinConsole, FInputDriver);

public:
	~FInputDriver_WinConsole() { Uninstall(); }

	virtual bool Install() { return true; }
	virtual void Uninstall() { }

	virtual void StartTextInput() { }
	virtual void StopTextInput() { }

	virtual bool IsResponding() const { return true; }

	virtual void OnSystemUpdate(const FStepInfo&);

	int ReadKey();

private:
	FInputState m_LocalState;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnSystemUpdate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_WinConsole::OnSystemUpdate(const FStepInfo& StepInfo)
{
	int Key = ReadKey();

	if (FIsGraph(Key))
	{
		FInputEvent Event;
		Event.ConstructCharEvent(0, (char)Key);
		m_LocalState.AddEvent(Event);
	}

	for (int i = m_States.GetLength(); i--;)
	{
		FSharedPtr<FInputState> State = m_States[i].Lock();

		if (State)
			*State = m_LocalState;
		else
			m_States.RemoveAt(i);
	}

	m_LocalState.ClearEvents();
	m_LocalState.Tick(StepInfo);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReadKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FInputDriver_WinConsole::ReadKey()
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
			return Record.Event.KeyEvent.wVirtualKeyCode;
	}

	// No key was pressed, just return 0 and cycle the main loop
	return 0;
}

F_CLASS_REGISTER_EX(FInputDriver_WinConsole, "ConsoleInputDrv");

#endif
