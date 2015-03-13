// ----------------------------------------------------------------
// File: application.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/time/stepinfo.h>
#include <framework/base/types/sharedptr.h>
#include <framework/base/log/filelogger.h>
#include <framework/base/system/subsystem.h>

class FStepInfo;
class FInputEvent;
class FInputState;
class FInputDriver;

// ----------------------------------------------------------------
// Class:		FApplication
// Description: N/A
// ----------------------------------------------------------------
class FApplication : public FSubsystem
{
	F_CLASS_DECLARE(FApplication, FSubsystem);

public:
	FApplication();
	~FApplication();

	// Main entry
	int Main(int nArgs, const char** ppArgs);

	// Initialize app
	virtual bool Initialize() { return true; }
	// Finalize app
	virtual void Finalize() { }
	// Tick application
	virtual void Tick(const FStepInfo&) { }
	// Called when a input event is received
	virtual void HandleInputEvent(const FInputState&, const FInputEvent&) { }
	// System message
	virtual void OnSystemMessage(const FSystemMessage&);

	// Set the maximum frames-per-second we want the application to run at
	void SetMaxFPS(int FPS);
	// Returns the step info structure
	const FStepInfo& GetStepInfo() const { return m_StepInfo; }
	// Returns the input state
	const FInputState& GetInputState() const;
	// Returns true if we are terminating
	bool IsTerminating() const { return m_bTerminate; }

private:
	void CreateFileLogger(const char* pExePath);

	FSharedPtr<FInputState> m_InputState;
	FAtomicFlag m_bTerminate;
	FFileLogger m_FileLogger;
	FStepInfo m_StepInfo;
	fp32 m_DesiredFrameTime;
};
