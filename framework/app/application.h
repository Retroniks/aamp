// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: application.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/sys/sys.h>
#include <framework/base/stepinfo.h>
#include <framework/input/inputdrv.h>

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		CApplication
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FApplication : public FSubsystem
{
public:
	FApplication();
	~FApplication();

	// Main loop of the application
	void MainLoop();
	// System message
	void OnSystemMessage(const FSystemMessage&);

private:
	FSharedPtr<FInputState> m_InputState;
	FStepInfo m_StepInfo;

	bool m_bTerminate;
};
