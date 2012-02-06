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
// Function:	Main
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FApplication::Main(int nArgs, char** ppArgs)
{
	FSystem* pSystem = &FSystem::GetInstance();

	// Initialize
	if (!Initialize())
		return 1;

	FInputEvent Event;
	FInputDriver* pInputDrv = pSystem->GetSubsystem<FInputDriver>();

	m_InputState = pInputDrv->CreateState();
	m_StepInfo.Reset();

	// Main loop
	while (!m_bTerminate)
	{
		// Update system and all it's subsystems
		pSystem->Update(m_StepInfo);

		// Process input
		while (m_InputState->PollEvent(Event))
			HandleInputEvent(*m_InputState, Event);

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
