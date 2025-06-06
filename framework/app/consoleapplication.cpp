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
// Description: N/A
// ----------------------------------------------------------------
FConsoleApplication::FConsoleApplication()
{
	PlatformInitialize();
}

// ----------------------------------------------------------------
// Function:	~FConsoleApplication
// Description: N/A
// ----------------------------------------------------------------
FConsoleApplication::~FConsoleApplication()
{
	PlatformFinalize();
}

// ----------------------------------------------------------------
// Function:	Main
// Description: N/A
// ----------------------------------------------------------------
int FConsoleApplication::Main(int nArgs, const char** ppArgs)
{
	if (!Initialize(nArgs, ppArgs))
		return 1;

	// Create input driver
	FSharedPtr<FInputDriver> InputDrv = FClassFactory::Create("ConsoleInputDrv");
	if (InputDrv == nullptr || InputDrv->Install(F_INPUT_FLAG_NONE) == false)
	{
		if (InputDrv != nullptr)
			FLog::Error("Failed to install input driver '%s'", InputDrv->GetClassName());

		Terminate();
		Finalize();
		return 1;
	}

	FSystem* pSystem = &FSystem::GetInstance();
	FStepInfo StepInfo;
	FInputEvent Event;

	m_InputState = InputDrv->GetState();

	// Main loop
	while (!IsTerminating())
	{
		// Update system and all it's subsystems
		pSystem->Update(StepInfo);

		// Process input
		while (m_InputState->PollEvent(Event))
			OnInputEvent(*m_InputState, Event);

		StepInfo.Step();
	}

	Finalize();

	return 0;
}

// ----------------------------------------------------------------
// Function:	OnSystemMessage
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::OnSystemMessage(const FSystemMessage& Msg)
{
	switch (Msg.m_Type)
	{				
	case FSystemMessage::BREAK:
	case FSystemMessage::TERMINATE:
		m_bTerminate = true;
		break;
	}
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FConsoleApplication::Terminate()
{
	GetSystem().BroadcastMessage({ FSystemMessage::TERMINATE });
}
