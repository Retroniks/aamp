// ----------------------------------------------------------------
// File: application.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/path.h>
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

	FLog::RemoveLogger(&m_FileLogger);
}

// ----------------------------------------------------------------
// Function:	Main
// Description:	N/A
// ----------------------------------------------------------------
int FApplication::Main(int nArgs, const char** ppArgs)
{
	CreateFileLogger(ppArgs[0]);

	m_CommandLineDefCollector.Clear();
	if (!CollectCommandLineDefs(m_CommandLineDefCollector))
		return 1;

	if (!m_CommandLine.Parse(nArgs, ppArgs, m_CommandLineDefCollector.GetCommandDefs(), m_CommandLineDefCollector.GetSwitchDefs()))
		return 1;

	const int InitExitCode = Initialize(nArgs, ppArgs, LOptions());
	if (InitExitCode != 0)
		return Terminate(InitExitCode);

	FSystem* pSystem = &FSystem::GetInstance();
	FTimer FrameLimiterTimer;
	FInputEvent Event;

	m_InputState = m_InputDrv->GetState();
	m_StepInfo.Reset();

	// Main loop
	while (!IsTerminating())
	{
#ifdef F_PROFILE
		FProfiler::Reset();
#endif

		// Restart frame limiter
		const bool bFrameLimiter = m_DesiredFrameTime.IsPositive();
		if (bFrameLimiter)
			FrameLimiterTimer.Restart();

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

		// Limit frame time
		if (bFrameLimiter)
		{
			const FDuration FrameTime = FrameLimiterTimer.GetElapsed();
			const FDuration SleepDuration = m_DesiredFrameTime - FrameTime;

			if (SleepDuration.IsPositive())
				FPlatform::ThreadSleep(SleepDuration);
		}

		// Step time
		m_StepInfo.Step();
	}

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
// Function:	SetMaxFPS
// Description:	N/A
// ----------------------------------------------------------------
void FApplication::SetMaxFPS(int FPS)
{
	if (FPS > 0)
		m_DesiredFrameTime = FDuration::FromSecondsF64(1.0 / float64(FPS));
	else
		m_DesiredFrameTime = FDuration();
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

// ----------------------------------------------------------------
// Function:	CreateFileLogger
// Description:	N/A
// ----------------------------------------------------------------
void FApplication::CreateFileLogger(const char* pExePath)
{
	FPath LogPath = FPath::ConstructFilename(pExePath);
	LogPath.SetFileExtension("log");

	if (m_FileLogger.Open(LogPath))
		FLog::AddLogger(&m_FileLogger);
}
