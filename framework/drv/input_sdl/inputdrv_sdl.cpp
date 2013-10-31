// ----------------------------------------------------------------
// File: inputdrv_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/libc.h>
#include <framework/base/adt/string.h>
#include <framework/base/time/stepinfo.h>
#include <framework/input/inputdrv.h>

// ----------------------------------------------------------------
// Class:		FInputDriver_SDL
// Description: N/A
// ----------------------------------------------------------------
class FInputDriver_SDL : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_SDL, FInputDriver);

public:
	~FInputDriver_SDL() { Uninstall(); }

	virtual bool Install() { return true; }
	virtual void Uninstall() { }

	virtual void StartTextInput() { }
	virtual void StopTextInput() { }

	virtual void ShowSystemMouseCursor() { }
	virtual void HideSystemMouseCursor() { }

	virtual void OnSystemUpdate(const FStepInfo&) { }

	FInputState& GetLocalState() { return m_LocalState; }

	static FInputDriver_SDL* ms_pThis;

private:
	FInputState m_LocalState;
};

F_CLASS_REGISTER_EX(FInputDriver_SDL, "InputDrv");
