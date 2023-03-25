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
	m_bTerminate = false;
}

// ----------------------------------------------------------------
// Function:	~FConsoleApplication
// Description: N/A
// ----------------------------------------------------------------
FConsoleApplication::~FConsoleApplication()
{
}

// ----------------------------------------------------------------
// Function:	Main
// Description: N/A
// ----------------------------------------------------------------
int FConsoleApplication::Main(int nArgs, const char** ppArgs)
{
	if (!Initialize(nArgs, ppArgs))
		return 1;

	FSystem* pSystem = &FSystem::GetInstance();

	FStepInfo StepInfo;
	FInputEvent Event;
	FSharedPtr<FInputDriver> InputDrv = FClassFactory::Create("ConsoleInputDrv");

	m_InputState = InputDrv->GetState();

	// Main loop
	while (!m_bTerminate)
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
