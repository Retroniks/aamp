// ----------------------------------------------------------------
// File: consoleapplication.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/sharedptr.h>
#include <framework/base/system/subsystem.h>

class FInputEvent;
class FInputState;
class FInputDriver;

// ----------------------------------------------------------------
// Class:		FConsoleApplication
// Description: N/A
// ----------------------------------------------------------------
class FConsoleApplication : public FSubsystem
{
	F_CLASS_DECLARE(FConsoleApplication, FSubsystem);

public:
	FConsoleApplication();
	~FConsoleApplication();

	// Main entry
	int Main(int nArgs, const char** ppArgs);

	// Initialize app
	virtual bool Initialize(int /*nArgs*/, const char** /*ppArgs*/) { return true; }
	// Finalize app
	virtual void Finalize() { }
	// Called when a input event is received
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) { }
	// System message
	virtual void OnSystemMessage(const FSystemMessage&) override;
	// Returns true if we are terminating
	bool IsTerminating() const { return m_bTerminate; }

private:
	FSharedPtr<FInputState> m_InputState;
	bool m_bTerminate;
};
