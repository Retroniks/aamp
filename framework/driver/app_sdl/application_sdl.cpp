// ----------------------------------------------------------------
// File: application_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <sdk/sdl2/SDL.h>
#include <framework/app/application.h>
#include <framework/base/system/system.h>
#include <framework/driver/input_sdl/inputdrv_sdl.h>
#include "window_sdl.h"

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool FApplication::Initialize()
{
	SDL_Init(SDL_INIT_VIDEO);

	m_InputDrv.Reset(new FInputDriver_SDL);
	m_InputDrv->Install();

	return true;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description: N/A
// ----------------------------------------------------------------
void FApplication::Finalize()
{
	m_InputDrv->Uninstall();
	m_InputDrv.Reset();
}

// ----------------------------------------------------------------
// Function:	Tick
// Description: N/A
// ----------------------------------------------------------------
void FApplication::Tick(const FStepInfo&)
{
	SDL_Event Event;
	FInputDriver_SDL* pInputDrv = safe_cast<FInputDriver_SDL>((FInputDriver*)m_InputDrv);

	while (SDL_PollEvent(&Event))
	{
		switch (Event.type)
		{
		case SDL_QUIT:
		case SDL_APP_TERMINATING:
			GetSystem().BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
			break;
		case SDL_WINDOWEVENT:
		{
			FWindow_SDL* pWindow = (FWindow_SDL*)SDL_GetWindowData(SDL_GetWindowFromID(Event.window.windowID), "FWindow");
			pWindow->OnEvent(Event.window);
			break;
		}
		default:
			// Feed input driver
			pInputDrv->HandleSDLEvent(Event);
		}
	}
}

// ----------------------------------------------------------------
// Function:	CreateWindow
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWindow> FApplication::CreateWindow(const FWindowCreateInfo& Info)
{
	return FSharedPtr<FWindow>(new FWindow_SDL(Info));
}
