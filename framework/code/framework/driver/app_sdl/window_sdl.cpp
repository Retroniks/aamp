// ----------------------------------------------------------------
// File: window_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/base/platform/filesystem.h>
#include <framework/graphics/gpu/gpu_context.h>
#include "window_sdl.h"

// ----------------------------------------------------------------
// Function:	FWindow_SDL
// Description:	N/A
// ----------------------------------------------------------------
FWindow_SDL::FWindow_SDL()
{
	m_pSDLWindow = nullptr;
	m_pGpuContext = nullptr;
	m_bMouseFocus = false;
	m_bKeyboardFocus = false;
	m_bResizeContent = false;
}

// ----------------------------------------------------------------
// Function:	~FWindow_SDL
// Description:	N/A
// ----------------------------------------------------------------
FWindow_SDL::~FWindow_SDL()
{
	if (m_pGpuContext)
	{
		m_pGpuContext->Destroy();
		delete m_pGpuContext;
		m_pGpuContext = nullptr;
	}

	SDL_StopTextInput(m_pSDLWindow);
	SDL_DestroyWindow(m_pSDLWindow);

	m_pSDLWindow = nullptr;
}

// ----------------------------------------------------------------
// Function:	Show
// Description:	N/A
// ----------------------------------------------------------------
void FWindow_SDL::Show()
{
	if (SDL_ShowWindow(m_pSDLWindow))
		SDL_StartTextInput(m_pSDLWindow); // TODO: Move to FUserInterface and FTextBox
}

// ----------------------------------------------------------------
// Function:	Hide
// Description:	N/A
// ----------------------------------------------------------------
void FWindow_SDL::Hide()
{
	if (SDL_HideWindow(m_pSDLWindow))
		SDL_StopTextInput(m_pSDLWindow); // TODO: Move to FUserInterface and FTextBox
}

// ----------------------------------------------------------------
// Function:	SetCaption
// Description:	N/A
// ----------------------------------------------------------------
void FWindow_SDL::SetCaption(const FString& Caption)
{
	SDL_SetWindowTitle(m_pSDLWindow, Caption.GetPtr());
}

// ----------------------------------------------------------------
// Function:	SetPosition
// Description:	N/A
// ----------------------------------------------------------------
void FWindow_SDL::SetPosition(const ivec2& Position) const
{
	SDL_SetWindowPosition(m_pSDLWindow, Position.x, Position.y);
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FWindow_SDL::GetPosition() const
{
	ivec2 Position;
	SDL_GetWindowPosition(m_pSDLWindow, &Position.x, &Position.y);
	return Position;
}

// ----------------------------------------------------------------
// Function:	GetSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FWindow_SDL::GetSize() const
{
	int Width = 0;
	int Height = 0;
	SDL_GetWindowSize(m_pSDLWindow, &Width, &Height);
	return ivec2(Width, Height);
}

// ----------------------------------------------------------------
// Function:	GetDrawableSize
// Description:	N/A
// ----------------------------------------------------------------
ivec2 FWindow_SDL::GetDrawableSize() const
{
	int Width = 0;
	int Height = 0;
	SDL_GetWindowSizeInPixels(m_pSDLWindow, &Width, &Height);
	return ivec2(Width, Height);
}

// ----------------------------------------------------------------
// Function:	GetDisplayScale
// Description:	N/A
// ----------------------------------------------------------------
float32 FWindow_SDL::GetDisplayScale() const
{
	const float32 Scale = SDL_GetWindowDisplayScale(m_pSDLWindow);
	return FMax(Scale, 1.0f);
}

// ----------------------------------------------------------------
// Function:	LockFramebuffer
// Description:	N/A
// ----------------------------------------------------------------
uint32* FWindow_SDL::LockFramebuffer()
{
	SDL_Surface* pWindowSurface = SDL_GetWindowSurface(m_pSDLWindow);
	SDL_LockSurface(pWindowSurface);
	return reinterpret_cast<uint32*>(pWindowSurface->pixels);
}

// ----------------------------------------------------------------
// Function:	UnlockFramebuffer
// Description:	N/A
// ----------------------------------------------------------------
void FWindow_SDL::UnlockFramebuffer()
{
	SDL_Surface* pWindowSurface = SDL_GetWindowSurface(m_pSDLWindow);
	SDL_UnlockSurface(pWindowSurface);
	SDL_UpdateWindowSurface(m_pSDLWindow);
}

// ----------------------------------------------------------------
// Function:	GetOSHandle
// Description:	N/A
// ----------------------------------------------------------------
void* FWindow_SDL::GetOSHandle()
{
#if F_PLATFORM_WINDOWS
	return SDL_GetPointerProperty(SDL_GetWindowProperties(m_pSDLWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
#elif F_PLATFORM_NIX
	if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "x11") == 0)
	{
		Display* xdisplay = (Display*)SDL_GetPointerProperty(SDL_GetWindowProperties(m_pSDLWindow), SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
		return (Window)SDL_GetNumberProperty(SDL_GetWindowProperties(m_pSDLWindow), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
	}
	else if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0)
	{
		struct wl_display* display = (struct wl_display*)SDL_GetPointerProperty(SDL_GetWindowProperties(m_pSDLWindow), SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, NULL);
		struct wl_surface* surface = (struct wl_surface*)SDL_GetPointerProperty(SDL_GetWindowProperties(m_pSDLWindow), SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL);
		return surface;
	}
#elif F_PLATFORM_OSX
	return (__bridge NSWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(m_pSDLWindow), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
#else
#	error "Unsupported platform"
#endif
}

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
bool FWindow_SDL::Create(const FWindowInfo& Info)
{
	uint32 Flags = 0;

	if (Info.m_bHidden)
		Flags |= SDL_WINDOW_HIDDEN;
	if (Info.m_bResizeable)
		Flags |= SDL_WINDOW_RESIZABLE;
	if (Info.m_FramebufferType == FWindowFramebufferType::GPU)
		Flags |= SDL_WINDOW_OPENGL;

	m_bResizeContent = Info.m_bResizeContent;

	// Create window
	SDL_PropertiesID WindowProperties = SDL_CreateProperties();
	SDL_SetStringProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_TITLE_STRING, Info.m_Caption.GetPtr());
	SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_X_NUMBER, Info.m_bCentered ? SDL_WINDOWPOS_CENTERED : Info.m_Position.x);
	SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_Y_NUMBER, Info.m_bCentered ? SDL_WINDOWPOS_CENTERED : Info.m_Position.y);
	SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, Info.m_Size.x);
	SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, Info.m_Size.y);
	SDL_SetNumberProperty(WindowProperties, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, Flags);

	m_pSDLWindow = SDL_CreateWindowWithProperties(WindowProperties);
	if (m_pSDLWindow == nullptr)
	{
		const FString ErrorMessage = FStringFormat("[SDLApp] Failed to create SDL window with error message \"%s\"", SDL_GetError());

		FLog::Error("[SDLApp] %s", ErrorMessage.GetPtr());
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Info.m_Caption.GetPtr(), ErrorMessage.GetPtr(), 0);

		return false;
	}

	SDL_SetPointerProperty(SDL_GetWindowProperties(m_pSDLWindow), "FWindow", this);

	if (Info.m_Icon.IsValid() && Info.m_Icon.GetFormat() == FBitmap::FMT_RGBA8)
	{
		SDL_Surface* pSurface = SDL_CreateSurfaceFrom(
			Info.m_Icon.GetWidth(),
			Info.m_Icon.GetHeight(),
			SDL_PIXELFORMAT_RGBA32,
			(void*)Info.m_Icon.GetDataPtr(),
			Info.m_Icon.GetPitch()
		);

		SDL_SetWindowIcon(m_pSDLWindow, pSurface);
		SDL_DestroySurface(pSurface);
	}

	// Create GPU context
	if (Info.m_FramebufferType == FWindowFramebufferType::GPU)
	{
		const FString ClassName = Info.m_GpuContextInfo.m_pShareContext ? Info.m_GpuContextInfo.m_pShareContext->GetClassName() : Info.m_GpuContextInfo.m_ClassName;

		m_pGpuContext = FSafeCast<FGpuContext>(FClassFactory::CreateRaw(ClassName));

		if (m_pGpuContext == nullptr)
		{
			const FString ErrorMessage = FStringFormat("Failed to create GPU context class '%s'", ClassName.GetPtr());

			FLog::Error("[SDLApp] %s", ErrorMessage.GetPtr());
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Info.m_Caption.GetPtr(), ErrorMessage.GetPtr(), 0);

			return false;
		}

		if (m_pGpuContext && !m_pGpuContext->Create(this, Info.m_GpuContextInfo))
		{
			const FString ErrorMessage = FStringFormat("Failed to initialize GPU context class '%s'", ClassName.GetPtr());

			FLog::Error("[SDLApp] %s", ErrorMessage.GetPtr());
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Info.m_Caption.GetPtr(), ErrorMessage.GetPtr(), 0);

			delete m_pGpuContext;
			m_pGpuContext = nullptr;
			return false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnEvent
// Description:	N/A
// ----------------------------------------------------------------
void FWindow_SDL::OnEvent(const SDL_WindowEvent& Event)
{
	switch (Event.type)
	{
	case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
		if (m_pCallbacks)
			m_pCallbacks->OnWindowClose(this);
		break;
	case SDL_EVENT_WINDOW_EXPOSED:
		if (m_pCallbacks)
			m_pCallbacks->OnWindowExposed(this);
		break;
	case SDL_EVENT_WINDOW_MOUSE_ENTER:
		m_bMouseFocus = true;
		break;
	case SDL_EVENT_WINDOW_MOUSE_LEAVE:
		m_bMouseFocus = false;
		break;
	case SDL_EVENT_WINDOW_FOCUS_GAINED:
		m_bKeyboardFocus = true;
		if (m_pCallbacks)
			m_pCallbacks->OnWindowFocusChanged(this, true);
		break;
	case SDL_EVENT_WINDOW_FOCUS_LOST:
		m_bKeyboardFocus = false;
		if (m_pCallbacks)
			m_pCallbacks->OnWindowFocusChanged(this, false);
		break;
	case SDL_EVENT_WINDOW_RESIZED:
	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
		if (m_pGpuContext)
			m_pGpuContext->OnWindowResize(this);
		if (m_pCallbacks)
			m_pCallbacks->OnWindowResize(this, ivec2(Event.data1, Event.data2));
		break;
	}
}

// ----------------------------------------------------------------
// Function:	OnDropEvent
// Description:	N/A
// ----------------------------------------------------------------
void FWindow_SDL::OnDropEvent(const SDL_DropEvent& Event)
{
	if (m_pCallbacks && Event.data != nullptr)
	{
		const FString Data = Event.data;
		if (Event.type == SDL_EVENT_DROP_FILE)
		{
			if (FFileSystem::DirectoryExists(Data))
				m_pCallbacks->OnDropFile(this, FPath::ConstructDirectory(Data));
			else
				m_pCallbacks->OnDropFile(this, FPath::ConstructFilename(Data));
		}
		else if (Event.type == SDL_EVENT_DROP_TEXT)
			m_pCallbacks->OnDropText(this, Data);
	}
}
