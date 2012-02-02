// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: application.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/sys/sys.h>
#include <framework/base/adt/smartptr.h>
#include <framework/input/inputdrv.h>

class FStepInfo;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FApplication
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FApplication : public FSubsystem
{
public:
	FApplication();
	~FApplication();

	// Main loop
	int MainLoop(int nArgs, char** ppArgs);

	// Initialize app
	virtual bool Initialize() pure;
	// Finalize app
	virtual void Finalize() pure;
	//
	virtual void ProcessInput(const FInputEvent&);
	// 
	virtual void Tick(const FStepInfo&);

	// System message
	virtual void OnSystemMessage(const FSystemMessage&);

private:
	FSharedPtr<FInputState> m_InputState;
	bool m_bTerminate;
};
