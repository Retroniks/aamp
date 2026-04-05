// ----------------------------------------------------------------
// File: application_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/app/application.h>
#include <framework/base/system/system.h>
#include "inputdrv_sdl.h"
#include "window_sdl.h"

#if F_WITH_INPUTDRV_SDL
	F_CLASS_LINK(FInputDriver_SDL);
#endif

#ifdef F_PLATFORM_WINDOWS
#	define WINDOW_RESIZE_HACK
#endif

#if defined WINDOW_RESIZE_HACK
// ----------------------------------------------------------------
// Function:	SDLEventFilter
// Description:	N/A
// ----------------------------------------------------------------
static bool SDLEventFilter(void* pUserdata, SDL_Event* pEvent)
{
	if (pEvent->type == SDL_EVENT_WINDOW_RESIZED || pEvent->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
	{
		SDL_Window* pSDLWindow = SDL_GetWindowFromID(pEvent->window.windowID);
		FWindow_SDL* pWindow = (FWindow_SDL*)SDL_GetPointerProperty(SDL_GetWindowProperties(pSDLWindow), "FWindow", nullptr);
		if (pWindow && pWindow->m_bResizeContent)
		{
			pWindow->OnEvent(pEvent->window);
			static_cast<FApplication*>(pUserdata)->Render(pWindow, FStepInfo());

			// I really do not know why this sleep is needed, but it fixes rendering glitches when resizing the window.
			// What also work is to dispatch all GL commands on this thread.
			// Note: NVIDIA only
			//FSystem::ThreadSleep(1.0 / 120.0);

			return 0;
		}
	}

	return 1;
}
#endif

// ----------------------------------------------------------------
// Function:	PlatformInitialize
// Description:	N/A
// ----------------------------------------------------------------
void FApplication::PlatformInitialize()
{
	// Init SDL video subsystem
	if (SDL_InitSubSystem(SDL_INIT_VIDEO) == false)
	{
		const FString ErrorMessage = FStringFormat("SDL_InitSubSystem(SDL_INIT_VIDEO) failed with error message '%s'", SDL_GetError());

		FLog::Error("[FApplication] %s", ErrorMessage.GetPtr());
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "FApplication", ErrorMessage.GetPtr(), 0);
	}

#if defined WINDOW_RESIZE_HACK
	SDL_SetEventFilter(SDLEventFilter, this);
#endif
}

// ----------------------------------------------------------------
// Function:	PlatformFinalize
// Description:	N/A
// ----------------------------------------------------------------
void FApplication::PlatformFinalize()
{
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
int FApplication::Initialize(int /*nArgs*/, const char** /*ppArgs*/, LOptions Options)
{
	// Create input driver
	FSharedPtr<FInputDriver> InputDrv = FClassFactory::Create("InputDrv");
	if (InputDrv == nullptr || InputDrv->Install(Options.m_InputInstallFlags) == false)
	{
		if (InputDrv != nullptr)
			FLog::Error("Failed to install input driver '%s'", InputDrv->GetClassName());

		return 1;
	}

	m_InputDrv = InputDrv;

	return 0;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FApplication::Update(const FStepInfo&)
{
	SDL_Event Event;
	FInputDriver_SDL* pInputDrv = FSafeCast<FInputDriver_SDL>(m_InputDrv.GetPtr());

	while (SDL_PollEvent(&Event))
	{
		if (Event.type == SDL_EVENT_QUIT || Event.type == SDL_EVENT_TERMINATING)
		{
			Terminate(0);
		}
		else if (Event.type >= SDL_EVENT_WINDOW_FIRST && Event.type <= SDL_EVENT_WINDOW_LAST)
		{
			SDL_Window* pSDLWindow = SDL_GetWindowFromID(Event.window.windowID);
			FWindow_SDL* pWindow = (FWindow_SDL*)SDL_GetPointerProperty(SDL_GetWindowProperties(pSDLWindow), "FWindow", nullptr);
#if defined WINDOW_RESIZE_HACK
			if (pWindow && !pWindow->m_bResizeContent)
#endif
				pWindow->OnEvent(Event.window);
			break;
		}
		else if (Event.type >= SDL_EVENT_DROP_FILE && Event.type <= SDL_EVENT_DROP_POSITION)
		{
			SDL_Window* pSDLWindow = SDL_GetWindowFromID(Event.drop.windowID);
			FWindow_SDL* pWindow = (FWindow_SDL*)SDL_GetPointerProperty(SDL_GetWindowProperties(pSDLWindow), "FWindow", nullptr);
			if (pWindow)
				pWindow->OnDropEvent(Event.drop);
			break;
		}
		else
		{
			// Feed input driver
			pInputDrv->HandleSDLEvent(Event);
		}
	}
}

// ----------------------------------------------------------------
// Function:	CreateWindow
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWindow> FApplication::CreateWindow(const FWindowInfo& Info)
{
	FSharedPtr<FWindow_SDL> Window(new FWindow_SDL);
	if (Window->Create(Info))
	{
		m_Windows.PushBack(Window);
		return Window;
	}

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	CreateWindow
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<FWindow> FApplication::GetWindowFromHandle(int hWindow) const
{
	SDL_Window* pSDLWindow = SDL_GetWindowFromID(hWindow);
	FWindow* pWindow = (FWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(pSDLWindow), "FWindow", nullptr);
	if (pWindow)
		pWindow->GetThis();

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetDisplayCount
// Description:	N/A
// ----------------------------------------------------------------
int FApplication::GetDisplayCount() const
{
	int nDisplays = 0;
	SDL_GetDisplays(&nDisplays);
	return nDisplays;
}

// ----------------------------------------------------------------
// Function:	GetDisplayProperties
// Description:	N/A
// ----------------------------------------------------------------
FApplication::LDisplayProperties FApplication::GetDisplayProperties(int iDisplay) const
{
	LDisplayProperties Properties{};

	int nDisplays = 0;
	SDL_DisplayID* pDisplayIDs = SDL_GetDisplays(&nDisplays);

	if (F_VERIFY(iDisplay < nDisplays))
	{
		const SDL_DisplayMode* pDisplayMode = SDL_GetDesktopDisplayMode(pDisplayIDs[iDisplay]);
		if (pDisplayMode)
		{
			Properties.m_Resolution = ivec2(pDisplayMode->w, pDisplayMode->h);
			Properties.m_RefreshRate = pDisplayMode->refresh_rate;
		}
	}

	return Properties;
}
