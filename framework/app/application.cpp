// ----------------------------------------------------------------
// File: application.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/tracelog.h>
#include <framework/base/io/file.h>
#include <framework/base/time/stepinfo.h>
#include <framework/base/debug/profile.h>
#include "application.h"

// ----------------------------------------------------------------
// Class:		FTraceLogFile
// Description: N/A
// ----------------------------------------------------------------
class FTraceLogFile : public FTraceLog::FTraceCallback
{
public:
	FTraceLogFile() { m_File.Open("applog.txt"); }
	void OnTrace(const char* pStr) { m_File.Write(pStr, FStringTools::Length(pStr)); m_File.Flush(); }

private:
	FFileWriter m_File;
};

// ----------------------------------------------------------------
// Function:	FApplication
// Description: N/A
// ----------------------------------------------------------------
FApplication::FApplication()
{
	m_DesiredFrameTime = 0.0f;
	m_bTerminate = false;

	FTraceLog::Attach(FSharedPtr<FTraceLog::FTraceCallback>(FNew FTraceLogFile));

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
}

// ----------------------------------------------------------------
// Function:	Main
// Description: N/A
// ----------------------------------------------------------------
int FApplication::Main(int nArgs, const char** ppArgs)
{
	FSystem* pSystem = &FSystem::GetInstance();

	if (!Initialize())
		return 1;

	FTimer FrameLimiterTimer;
	FInputEvent Event;
	FInputDriver* pInputDrv = pSystem->GetSubsystem<FInputDriver>();

	m_InputState = pInputDrv->CreateState();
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
			HandleInputEvent(*m_InputState, Event);

		Tick(m_StepInfo);

		// Limit frame time
		if (m_DesiredFrameTime > 0)
		{
			fp32 SleepDuration = m_DesiredFrameTime - (fp32)FrameLimiterTimer.Reset();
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
