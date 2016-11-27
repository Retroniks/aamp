// ----------------------------------------------------------------
// File: application.cpp
//
// Copyright (C) Markus Buretorp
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
// Description: N/A
// ----------------------------------------------------------------
FApplication::FApplication()
{
	m_DesiredFrameTime = 0.0f;
	m_bTerminate = false;

#ifdef F_ENABLE_PROFILE
	FProfiler::Reset();
#endif
}

// ----------------------------------------------------------------
// Function:	~FApplication
// Description: N/A
// ----------------------------------------------------------------
FApplication::~FApplication()
{
	FLog::RemoveCallback(&m_FileLogger);
}

// ----------------------------------------------------------------
// Function:	Main
// Description: N/A
// ----------------------------------------------------------------
int FApplication::Main(int nArgs, const char** ppArgs)
{
	CreateFileLogger(ppArgs[0]);

	if (!Initialize(nArgs, ppArgs, LOptions()))
	{
		Finalize();
		return 1;
	}

	FSystem* pSystem = &FSystem::GetInstance();
	FTimer FrameLimiterTimer;
	FInputEvent Event;

	m_InputState = m_InputDrv->GetState();
	m_StepInfo.Reset();

	// Main loop
	while (!m_bTerminate)
	{
#ifdef F_ENABLE_PROFILE
		FProfiler::Reset();
#endif

		if (m_DesiredFrameTime > 0)
			FrameLimiterTimer.Start();

		// Update system and all it's subsystems
		pSystem->Update(m_StepInfo);

		// Process input
		while (m_InputState->PollEvent(Event))
			OnInputEvent(*m_InputState, Event);

		// Update
		Update(m_StepInfo);

		// Render windows
		for (int i = m_Windows.GetNum(); i--;)
		{
			FSharedPtr<FWindow> Window = m_Windows[i].Lock();
			if (Window)
				Render(Window, m_StepInfo);
			else
				m_Windows.RemoveAtSwap(i);
		}

		// Limit frame time
		if (m_DesiredFrameTime > 0)
		{
			const fp32 FrameTime = (fp32)FrameLimiterTimer.Reset();
			const fp32 SleepDuration = m_DesiredFrameTime - FrameTime;
			if (SleepDuration > 0.0f)
				FSystem::ThreadSleep(SleepDuration);
		}

		// Step time
		m_StepInfo.Step();
	}

	Finalize();

	return 0;
}

// ----------------------------------------------------------------
// Function:	OnSystemMessage
// Description: N/A
// ----------------------------------------------------------------
void FApplication::OnSystemMessage(const FSystemMessage& Msg)
{
	switch (Msg.m_Type)
	{
	case F_SYSTEM_MSG_TERMINATE:
		m_bTerminate = true;
		break;
	}
}

// ----------------------------------------------------------------
// Function:	Terminate
// Description: N/A
// ----------------------------------------------------------------
void FApplication::Terminate()
{
	GetSystem().BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
}

// ----------------------------------------------------------------
// Function:	SetMaxFPS
// Description: N/A
// ----------------------------------------------------------------
void FApplication::SetMaxFPS(int FPS)
{
	if (FPS > 0)
		m_DesiredFrameTime = 1.0f / (fp32)FPS;
	else
		m_DesiredFrameTime = 0;
}

// ----------------------------------------------------------------
// Function:	GetInputState
// Description: N/A
// ----------------------------------------------------------------
const FInputState& FApplication::GetInputState() const
{
	F_ASSERT(m_InputState != nullptr);
	return *m_InputState;
}

// ----------------------------------------------------------------
// Function:	CreateFileLogger
// Description: N/A
// ----------------------------------------------------------------
void FApplication::CreateFileLogger(const char* pExePath)
{
	FPath LogPath = FPath::ConstructFilename(pExePath);
	LogPath.StripDirectories();
	LogPath.SetFileExtension("log");

	F_VERIFY(m_FileLogger.Open(LogPath));
	FLog::AddCallback(&m_FileLogger);
}
