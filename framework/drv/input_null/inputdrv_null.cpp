// ----------------------------------------------------------------
// File: inputdrv_null.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>

// ----------------------------------------------------------------
// Class:		FInputDriver_Null
// Description: N/A
// ----------------------------------------------------------------
class FInputDriver_Null : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_Null, FInputDriver);

public:
	// Install driver
	virtual bool Install() { return true; }
	// Uninstall driver
	virtual void Uninstall() { }

	// Start emitting text events
	virtual void StartTextInput() { }
	// Stop emitting text events
	virtual void StopTextInput() { }

	// Shows the operating system mouse cursor
	virtual void ShowSystemMouseCursor() { }
	// Hides the operating system mouse cursor
	virtual void HideSystemMouseCursor() { }

	// Returns the input state object
	FSharedPtr<FInputState> GetState() { return m_State; }

protected:
	FSharedPtr<FInputState> m_State;
};

F_CLASS_REGISTER_EX(FInputDriver_Null, "NullInputDriver");
