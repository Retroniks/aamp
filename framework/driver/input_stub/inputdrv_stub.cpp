// ----------------------------------------------------------------
// File: inputdrv_stub.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>

// ----------------------------------------------------------------
// Class:		FInputDriver_Stub
// Description: N/A
// ----------------------------------------------------------------
class FInputDriver_Stub : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_Stub, FInputDriver);

public:
	// Install driver
	virtual bool Install(bool bSupportGameController) override { return true; }
	// Uninstall driver
	virtual void Uninstall() override { }

	// Start emitting text events
	virtual void StartTextInput() override { }
	// Stop emitting text events
	virtual void StopTextInput() override { }

	// Shows the operating system mouse cursor
	virtual void ShowSystemMouseCursor() override { }
	// Hides the operating system mouse cursor
	virtual void HideSystemMouseCursor() override { }
};

F_CLASS_REGISTER_EX(FInputDriver_Stub, "StubInputDrv");
