// ----------------------------------------------------------------
// File: consoleapplication.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/time/stepinfo.h>
#include <framework/base/system/system.h>
#include <framework/input/inputdrv.h>
#include "consoleapplication.h"

// ----------------------------------------------------------------
// Function:	FConsoleApplication
// Description:	N/A
// ----------------------------------------------------------------
FConsoleApplication::FConsoleApplication()
{
	PlatformInitialize();
}

// ----------------------------------------------------------------
// Function:	~FConsoleApplication
// Description:	N/A
// ----------------------------------------------------------------
FConsoleApplication::~FConsoleApplication()
{
	PlatformFinalize();
}

// ----------------------------------------------------------------
// Function:	Main
// Description:	N/A
// ----------------------------------------------------------------
int FConsoleApplication::Main(int nArgs, const char** ppArgs)
{
	FSystem* pSystem = &FSystem::GetInstance();
	FStepInfo StepInfo;

	// Initialize
	const int InitExitCode = Initialize(nArgs, ppArgs);
	if (InitExitCode != 0)
		return Terminate(InitExitCode);

	// Main loop
	while (!IsTerminating())
	{
		// Update system and all it's subsystems
		pSystem->Update(StepInfo);

		// Process input
		if (m_InputState)
		{
			FInputEvent Event;
			while (m_InputState->PollEvent(Event))
				OnInputEvent(*m_InputState, Event);
		}

		// Run periodic update after processing input
		Update(StepInfo);

		// Step time
		StepInfo.Step();
	}

	// Finalize
	Finalize();

	return m_ExitCode;
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
int FConsoleApplication::Initialize(int /*nArgs*/, const char** /*ppArgs*/)
{
	return CreateInputDriver() ? 0 : 1;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
// ----------------------------------------------------------------
void FConsoleApplication::Finalize()
{
	DestroyInputDriver();
}

// ----------------------------------------------------------------
// Function:	OnSystemMessage
// Description:	N/A
// ----------------------------------------------------------------
void FConsoleApplication::OnSystemMessage(const FSystemMessage& Msg)
{
	switch (Msg.m_Type)
	{
	case FSystemMessage::BREAK:
		m_ExitCode = 0;
		m_bTerminating = true;
		break;
	case FSystemMessage::TERMINATE:
		m_ExitCode = Msg.m_aParameters[0];
		m_bTerminating = true;
		break;
	case FSystemMessage::CONSOLE_SIZE_CHANGE:
		m_nColumns = Msg.m_aParameters[0];
		m_nRows = Msg.m_aParameters[1];
		break;
	}
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description:	N/A
// ----------------------------------------------------------------
int FConsoleApplication::Terminate(int ExitCode)
{
	GetSystem().BroadcastMessage({ FSystemMessage::TERMINATE, { ExitCode } });

	return ExitCode;
}

// ----------------------------------------------------------------
// Function:	CreateInputDriver
// Description:	N/A
// ----------------------------------------------------------------
bool FConsoleApplication::CreateInputDriver()
{
	FSharedPtr<FInputDriver> InputDrv = FClassFactory::Create("ConsoleInputDrv");

	if (InputDrv == nullptr || InputDrv->Install(F_INPUT_INSTALL_FLAG_NONE) == false)
		return false;

	m_InputState = InputDrv->GetState();
	m_InputDrv = InputDrv;

	return true;
}

// ----------------------------------------------------------------
// Function:	DestroyInputDriver
// Description:	N/A
// ----------------------------------------------------------------
void FConsoleApplication::DestroyInputDriver()
{
	m_InputState.Reset();
	m_InputDrv.Reset();
}
