// ----------------------------------------------------------------
// File: application_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <framework/app/application.h>
#include <framework/base/system/system.h>
#include <framework/driver/input_sdl/inputdrv_sdl.h>
#include "window_sdl.h"

//// ----------------------------------------------------------------
//// Function:	SDLEventFilter
//// Description: N/A
//// ----------------------------------------------------------------
//static int SDLEventFilter(void* pUserdata, SDL_Event* pEvent)
//{
//	if (pEvent->type == SDL_WINDOWEVENT)
//	{
//		FWindow_SDL* pWindow = (FWindow_SDL*)SDL_GetWindowData(SDL_GetWindowFromID(pEvent->window.windowID), "FWindow");
//		pWindow->OnEvent(pEvent->window);
//
//		if (pEvent->window.event == SDL_WINDOWEVENT_RESIZED || pEvent->window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
//			static_cast<FApplication*>(pUserdata)->Render(FStepInfo());
//
//		return 0;
//	}
//
//	return 1;
//}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool FApplication::Initialize()
{
	SDL_Init(SDL_INIT_VIDEO);
	//SDL_SetEventFilter(SDLEventFilter, this);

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
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void FApplication::Update(const FStepInfo&)
{
	SDL_Event Event;
	FInputDriver_SDL* pInputDrv = FSafeCast<FInputDriver_SDL>(m_InputDrv.GetPtr());

	while (SDL_PollEvent(&Event))
	{
		switch (Event.type)
		{
		case SDL_QUIT:
		case SDL_APP_TERMINATING:
			Terminate();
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
FSharedPtr<FWindow> FApplication::CreateWindow(const FWindowInfo& Info)
{
	return FSharedPtr<FWindow>(new FWindow_SDL(Info));
}
