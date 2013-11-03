// ----------------------------------------------------------------
// File: inputdrv_nixconsole.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_PLATFORM_LINUX

#include <framework/input/inputdrv.h>

// ----------------------------------------------------------------
// Class:		FInputDriver_NixConsole
// Description: N/A
// ----------------------------------------------------------------
class FInputDriver_NixConsole : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_NixConsole, FInputDriver);

public:
	~FInputDriver_NixConsole() { Uninstall(); }

	virtual bool Install() { return true; }
	virtual void Uninstall() { }

	virtual void StartTextInput() { }
	virtual void StopTextInput() { }

	virtual void OnSystemUpdate(const FStepInfo&) { FSystem::ThreadSleep(1.0f); }
};

F_CLASS_REGISTER_EX(FInputDriver_NixConsole, "ConsoleInputDrv");

#endif
