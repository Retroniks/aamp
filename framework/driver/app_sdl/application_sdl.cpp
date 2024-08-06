// ----------------------------------------------------------------
// File: application_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <framework/app/application.h>
#include <framework/base/system/system.h>
#include <framework/driver/input_sdl/inputdrv_sdl.h>
#include "window_sdl.h"

#ifdef F_PLATFORM_WINDOWS
#	define WINDOW_RESIZE_HACK
#endif

#if defined WINDOW_RESIZE_HACK
// ----------------------------------------------------------------
// Function:	SDLEventFilter
// Description: N/A
// ----------------------------------------------------------------
static int SDLEventFilter(void* pUserdata, SDL_Event* pEvent)
{
	if (pEvent->type == SDL_WINDOWEVENT)
	{
		FWindow_SDL* pWindow = (FWindow_SDL*)SDL_GetWindowData(SDL_GetWindowFromID(pEvent->window.windowID), "FWindow");
		if (pWindow && pWindow->m_bResizeContent)
		{
			pWindow->OnEvent(pEvent->window);

			if (pEvent->window.event == SDL_WINDOWEVENT_RESIZED || pEvent->window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
			{
				static_cast<FApplication*>(pUserdata)->Render(pWindow, FStepInfo());

				// I really do not know why this sleep is needed, but it fixes rendering glitches when resizing the window.
				// What also work is to dispatch all GL commands on this thread.
				// Note: NVIDIA only
				//FSystem::ThreadSleep(1.0f / 120.0f);
			}

			return 0;
		}
	}

	return 1;
}
#endif

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool FApplication::Initialize(int nArgs, const char** ppArgs, LOptions Options)
{
	// Log version	
	{
		SDL_version CompiledVersion;
		SDL_version RuntimeVersion;

		SDL_VERSION(&CompiledVersion);
		SDL_GetVersion(&RuntimeVersion);

		FLog::Info("[SDLApp] SDL version %d.%d.%d (runtime %d.%d.%d)",
			CompiledVersion.major, CompiledVersion.minor, CompiledVersion.patch,
			RuntimeVersion.major, RuntimeVersion.minor, RuntimeVersion.patch
		);

		F_ASSERT_MSG(CompiledVersion.major == RuntimeVersion.major && CompiledVersion.minor == RuntimeVersion.minor, "sdl2.dll version mismatch");
	}

	// Init SDL video subsystem
	SDL_Init(SDL_INIT_VIDEO);

#if defined WINDOW_RESIZE_HACK
	SDL_SetEventFilter(SDLEventFilter, this);
#endif

	m_InputDrv.Reset(new FInputDriver_SDL);
	m_InputDrv->Install(Options.m_InputInstallFlags);

	return true;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description: N/A
// ----------------------------------------------------------------
void FApplication::Finalize()
{
	if (m_InputDrv)
	{
		m_InputDrv->Uninstall();
		m_InputDrv.Reset();
	}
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
#if defined WINDOW_RESIZE_HACK
			if (pWindow && !pWindow->m_bResizeContent)
#endif
				pWindow->OnEvent(Event.window);
			break;
		}
#if SDL_VERSION_ATLEAST(2,0,5)
		case SDL_DROPBEGIN:
		case SDL_DROPFILE:
		case SDL_DROPTEXT:
		case SDL_DROPCOMPLETE:
		{
			FWindow_SDL* pWindow = (FWindow_SDL*)SDL_GetWindowData(SDL_GetWindowFromID(Event.drop.windowID), "FWindow");
			if (pWindow)
				pWindow->OnDropEvent(Event.drop);
			break;
		}
#endif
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
	FSharedPtr<FWindow_SDL> Window(new FWindow_SDL);
	Window->Create(Info);
	m_Windows.PushBack(Window);
	return Window;
}

// ----------------------------------------------------------------
// Function:	CreateWindow
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FWindow> FApplication::GetWindowFromHandle(int hWindow) const
{
	FClass* pWindow = (FWindow*)SDL_GetWindowData(SDL_GetWindowFromID(hWindow), "FWindow");
	if (pWindow)
		pWindow->GetThis();

	return nullptr;
}
