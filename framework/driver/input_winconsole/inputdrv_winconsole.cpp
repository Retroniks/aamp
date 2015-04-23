// ----------------------------------------------------------------
// File: inputdrv_winconsole.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_WINDOWS

#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN

#include <windows.h>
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

	virtual bool Install() override { return true; }
	virtual void Uninstall() override { }

	virtual void StartTextInput() override { }
	virtual void StopTextInput() override { }

	virtual void OnSystemUpdate(const FStepInfo&) override;

	int ReadKey();
};

F_CLASS_REGISTER_EX(FInputDriver_WinConsole, "ConsoleInputDrv");

// ----------------------------------------------------------------
// Function:	OnSystemUpdate
// Description: N/A
// ----------------------------------------------------------------
void FInputDriver_WinConsole::OnSystemUpdate(const FStepInfo& StepInfo)
{
	m_State->ClearEvents();
	m_State->Tick(StepInfo);

	const int Key = ReadKey();
	if (FStringTools::IsGraph(Key))
	{
		FInputEvent Event;
		Event.ConstructTextEvent(0, (char)Key);
		m_State->AddEvent(Event);
	}
}

// ----------------------------------------------------------------
// Function:	ReadKey
// Description: N/A
// ----------------------------------------------------------------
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

#endif
