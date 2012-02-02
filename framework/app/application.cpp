// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: application.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/io/file.h>
#include <framework/base/stepinfo.h>
#include <framework/base/tracelog.h>
#include "application.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FTraceLogFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FTraceLogFile : public FTraceLog::FTraceCallback
{
public:
	FTraceLogFile() { m_File.Open("tracelog.txt"); }
	void OnTrace(const char* pStr) { m_File.Write(pStr, FCStringLength(pStr)); m_File.Flush(); }

private:
	FFileWriter m_File;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FApplication
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FApplication::FApplication()
{
	m_bTerminate = false;

	FTraceLog::Attach(FSharedPtr<FTraceLog::FTraceCallback>(FNew FTraceLogFile));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FApplication
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FApplication::~FApplication()
{
}
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	MainLoop
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FApplication::MainLoop(int nArgs, char** ppArgs)
{
	FSystem* pSystem = &FSystem::GetInstance();

	FInputEvent Event;
	FStepInfo m_StepInfo;

	// Initialize
	if (!Initialize())
		return 1;

	m_StepInfo.Reset();

	while (!m_bTerminate)
	{
		// Update system and all it's subsystems
		pSystem->Update(m_StepInfo);

		// Process input
		while (m_InputState->PollEvent(Event))
		{
			ProcessInput(Event);
		}

		Tick(m_StepInfo);

		// Step time
		m_StepInfo.Step();
	}

	Finalize();

	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnSystemMessage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FApplication::OnSystemMessage(const FSystemMessage& Msg)
{
	switch (Msg.m_Type)
	{				
	case F_SYSTEM_MSG_TERMINATE:
		m_bTerminate = true;
		break;
	}
}
