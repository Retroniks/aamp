// ----------------------------------------------------------------
// File: application.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/time/stepinfo.h>
#include <framework/base/system/system.h>
#include <framework/base/debug/profile.h>
#include <framework/input/inputdrv.h>
#include <framework/app/window.h>
#include "application.h"

// ----------------------------------------------------------------
// Function:	FApplication
// Description:	N/A
// ----------------------------------------------------------------
FApplication::FApplication()
{
	PlatformInitialize();

#ifdef F_PROFILE
	FProfiler::Reset();
#endif
}

// ----------------------------------------------------------------
// Function:	~FApplication
// Description:	N/A
// ----------------------------------------------------------------
FApplication::~FApplication()
{
	CloseConsole();

	PlatformFinalize();
}

// ----------------------------------------------------------------
// Function:	Main
// Description:	N/A
// ----------------------------------------------------------------
int FApplication::Main(int nArgs, const char** ppArgs)
{
	m_CommandLineDefCollector.Clear();
	if (!CollectCommandLineDefs(m_CommandLineDefCollector))
		return 1;

	for (const FCommandLineSwitchDef* pSwitchDef : m_CommandLineDefCollector.GetSwitchDefs())
	{
		if (!m_CommandLine.RegisterSwitch(*pSwitchDef))
			return 1;
	}

	if (!m_CommandLine.Parse(nArgs, ppArgs, m_CommandLineDefCollector.GetCommandDefs()))
		return 1;

	const int InitExitCode = Initialize(nArgs, ppArgs, LOptions());
	if (InitExitCode != 0)
		return Terminate(InitExitCode);

	FSystem* pSystem = &FSystem::GetInstance();
	FInputEvent Event;

	m_InputState = m_InputDrv->GetState();
	m_bRunning = true;
	m_StepInfo.Reset();
	m_FrameRateLimiter.Reset(m_StepInfo);

	// Main loop
	while (!IsTerminating())
	{
#ifdef F_PROFILE
		FProfiler::Reset();
#endif

		// Update system and all it's subsystems
		pSystem->Update(m_StepInfo);

		// Process input
		while (m_InputState->PollEvent(Event))
			OnInputEvent(*m_InputState, Event);

		// Update
		Update(m_StepInfo);

		// Update may request termination, so check before rendering
		if (IsTerminating())
			break;

		// Render windows
		BeginRender();

		for (int i = m_Windows.GetNum(); i--;)
		{
			FSharedPtr<FWindow> Window = m_Windows[i].Lock();
			if (Window)
				Render(Window, m_StepInfo);
			else
				m_Windows.RemoveAtSwap(i);
		}

		// Run frame rate limiter if enabled
		m_FrameRateLimiter.Wait(m_StepInfo, m_Windows.IsEmpty() ? nullptr : m_Windows[0].Lock());

		// Step time
		m_StepInfo.Step();
	}

	m_bRunning = false;
	Finalize();

	return m_ExitCode;
}

// ----------------------------------------------------------------
// Function:	OnSystemMessage
// Description:	N/A
// ----------------------------------------------------------------
void FApplication::OnSystemMessage(const FSystemMessage& Msg)
{
	switch (Msg.m_Type)
	{
	case FSystemMessage::TERMINATE:
		m_ExitCode = Msg.m_aParameters[0];
		m_bTerminating = true;
		break;
	}
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description:	N/A
// ----------------------------------------------------------------
int FApplication::Terminate(int ExitCode)
{
	GetSystem().BroadcastMessage({ FSystemMessage::TERMINATE, { ExitCode } });

	return ExitCode;
}

// ----------------------------------------------------------------
// Function:	GetInputState
// Description:	N/A
// ----------------------------------------------------------------
const FInputState& FApplication::GetInputState() const
{
	F_ASSERT(m_InputState != nullptr);
	return *m_InputState;
}

// ----------------------------------------------------------------
// Function:	CollectCommandLineDefs
// Description:	N/A
// ----------------------------------------------------------------
bool FApplication::CollectCommandLineDefs(FCommandLineDefCollector&) const
{
	return true;
}
