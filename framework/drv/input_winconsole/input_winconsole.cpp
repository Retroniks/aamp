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

	int BlockingReadKey();

private:
	FInputState m_LocalState;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnSystemUpdate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FInputDriver_WinConsole::OnSystemUpdate(const FStepInfo& StepInfo)
{
	int Key;
	while(1)
	{
		Key = BlockingReadKey();

		if (FIsGraph(Key))
		{
			FInputEvent Event;
			Event.ConstructCharEvent(0, (char)Key);
			m_LocalState.AddEvent(Event);
			break;
		}
	}

	for (int i = m_States.GetSize(); i--;)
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
// Function:	BlockingReadKey
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FInputDriver_WinConsole::BlockingReadKey()
{
	DWORD events = 0;
	INPUT_RECORD record;

	while (true)
	{
		if (!ReadConsoleInput(GetStdHandle(STD_INPUT_HANDLE), &record, 1, &events))
		{
			return 0;
		}

		if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown)
		{
			return record.Event.KeyEvent.wVirtualKeyCode;
		}
	}
}

F_CLASS_REGISTER_EX(FInputDriver_WinConsole, "WinConsoleInputDrv");

#endif
