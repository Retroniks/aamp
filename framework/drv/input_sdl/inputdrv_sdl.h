// ----------------------------------------------------------------
// File: inputdrv_sdl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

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

	virtual void ShowSystemMouseCursor();
	virtual void HideSystemMouseCursor();

	virtual void OnSystemUpdate(const FStepInfo&);

	bool HandleSDLEvent(const union SDL_Event&);
};
