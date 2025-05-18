// ----------------------------------------------------------------
// File: inputdrv_sdl.h
//
// Copyright (C) Marcus Buretorp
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

	virtual bool Install(uint Flags) override;
	virtual void Uninstall() override;

	virtual void StartTextInput() override { }
	virtual void StopTextInput() override { }

	virtual void ShowSystemMouseCursor() override;
	virtual void HideSystemMouseCursor() override;

	virtual void OnSystemUpdate(const FStepInfo&) override;

	bool HandleSDLEvent(const union SDL_Event&);

private:
	uint m_SDLSubSystems = 0;
};
