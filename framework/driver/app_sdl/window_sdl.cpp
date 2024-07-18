// ----------------------------------------------------------------
// File: window_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <framework/base/system/filesystem.h>
#include <framework/graphics/gpu/gpu_context.h>
#include "window_sdl.h"

// ----------------------------------------------------------------
// Function:	FWindow_SDL
// Description: N/A
// ----------------------------------------------------------------
FWindow_SDL::FWindow_SDL()
{
	m_pSDLWindow = nullptr;
	m_pGpuContext = nullptr;
	m_bMouseFocus = false;
	m_bKeyboardFocus = true;
	m_bResizeContent = false;
}

// ----------------------------------------------------------------
// Function:	~FWindow_SDL
// Description: N/A
// ----------------------------------------------------------------
FWindow_SDL::~FWindow_SDL()
{
	if (m_pGpuContext)
	{
		m_pGpuContext->Destroy();
		delete m_pGpuContext;
		m_pGpuContext = nullptr;
	}

	SDL_DestroyWindow(m_pSDLWindow);
	m_pSDLWindow = nullptr;
}

// ----------------------------------------------------------------
// Function:	Show
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::Show()
{
	SDL_ShowWindow(m_pSDLWindow);
}

// ----------------------------------------------------------------
// Function:	Hide
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::Hide()
{
	SDL_HideWindow(m_pSDLWindow);
}

// ----------------------------------------------------------------
// Function:	SetCaption
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::SetCaption(const FString& Caption)
{
	SDL_SetWindowTitle(m_pSDLWindow, Caption.GetPtr());
}

// ----------------------------------------------------------------
// Function:	SetPosition
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::SetPosition(const ivec2& Position) const
{
	SDL_SetWindowPosition(m_pSDLWindow, Position.x, Position.y);
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
ivec2 FWindow_SDL::GetPosition() const
{
	ivec2 Position;
	SDL_GetWindowPosition(m_pSDLWindow, &Position.x, &Position.y);
	return Position;
}

// ----------------------------------------------------------------
// Function:	GetSize
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
ivec2 FWindow_SDL::GetDrawableSize() const
{
	int Width = 0;
	int Height = 0;
	SDL_GL_GetDrawableSize(m_pSDLWindow, &Width, &Height);
	return ivec2(Width, Height);
}

// ----------------------------------------------------------------
// Function:	LockFramebuffer
// Description: N/A
// ----------------------------------------------------------------
uint32* FWindow_SDL::LockFramebuffer()
{
	SDL_Surface* pWindowSurface = SDL_GetWindowSurface(m_pSDLWindow);
	SDL_LockSurface(pWindowSurface);
	return reinterpret_cast<uint32*>(pWindowSurface->pixels);
}

// ----------------------------------------------------------------
// Function:	UnlockFramebuffer
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::UnlockFramebuffer()
{
	SDL_Surface* pWindowSurface = SDL_GetWindowSurface(m_pSDLWindow);
	SDL_UnlockSurface(pWindowSurface);
	SDL_UpdateWindowSurface(m_pSDLWindow);
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::Create(const FWindowInfo& Info)
{
	uint32 Flags = 0;

	if (Info.m_bHidden)
		Flags |= SDL_WINDOW_HIDDEN;
	if (Info.m_bResizeable)
		Flags |= SDL_WINDOW_RESIZABLE;
	if (Info.m_FramebufferType == FWindowFramebufferType::GPU)
		Flags |= SDL_WINDOW_OPENGL;

	// Create window
	m_bResizeContent = Info.m_bResizeContent;
	m_pSDLWindow = SDL_CreateWindow(
		Info.m_Caption.GetPtr(),
		Info.m_bCentered ? SDL_WINDOWPOS_CENTERED : Info.m_Position.x,
		Info.m_bCentered ? SDL_WINDOWPOS_CENTERED : Info.m_Position.y,
		Info.m_Size.x,
		Info.m_Size.y,
		Flags
	);

	SDL_SetWindowData(m_pSDLWindow, "FWindow", this);

	if (Info.m_Icon.IsValid() && Info.m_Icon.GetFormat() == FBitmap::FMT_RGBA8)
	{
		SDL_Surface* pSurface = SDL_CreateRGBSurfaceFrom(
			(void*)Info.m_Icon.GetDataPtr(),
			Info.m_Icon.GetWidth(),
			Info.m_Icon.GetHeight(),
			32,
			Info.m_Icon.GetPitch(),
			0x000000FF,
			0x0000FF00,
			0x00FF0000,
			0xFF000000
		);

		SDL_SetWindowIcon(m_pSDLWindow, pSurface);
		SDL_FreeSurface(pSurface);
	}

	// Create GPU context
	if (Info.m_FramebufferType == FWindowFramebufferType::GPU)
	{
		m_pGpuContext = FSafeCast<FGpuContext>(FClassFactory::CreateRaw(Info.m_GpuContextInfo.m_ClassName));

		if (!m_pGpuContext)
		{
			FString ErrorMessage = FStringFormat(
				"Failed to create GPU context class '%s'",
				Info.m_GpuContextInfo.m_ClassName.GetPtr()
			);

			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, Info.m_Caption.GetPtr(), ErrorMessage.GetPtr(), 0);
		}

		if (m_pGpuContext && !m_pGpuContext->Create(this, Info.m_GpuContextInfo))
		{
			delete m_pGpuContext;
			m_pGpuContext = nullptr;
		}
	}
}

// ----------------------------------------------------------------
// Function:	OnEvent
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::OnEvent(const SDL_WindowEvent& Event)
{
	switch (Event.event)
	{
	case SDL_WINDOWEVENT_CLOSE:
		if (m_pCallbacks)
			m_pCallbacks->OnWindowClose(this);
		break;
	case SDL_WINDOWEVENT_EXPOSED:
		if (m_pCallbacks)
			m_pCallbacks->OnWindowExposed(this);
		break;
	case SDL_WINDOWEVENT_ENTER:
		m_bMouseFocus = true;
		break;
    case SDL_WINDOWEVENT_LEAVE:
		m_bMouseFocus = false;
		break;
    case SDL_WINDOWEVENT_FOCUS_GAINED:
		m_bKeyboardFocus = true;
		if (m_pCallbacks)
			m_pCallbacks->OnWindowFocusChanged(this, true);
		break;
	case SDL_WINDOWEVENT_FOCUS_LOST:
		m_bKeyboardFocus = false;
		if (m_pCallbacks)
			m_pCallbacks->OnWindowFocusChanged(this, false);
		break;
	case SDL_WINDOWEVENT_RESIZED:
	case SDL_WINDOWEVENT_SIZE_CHANGED:
		if (m_pGpuContext)
			m_pGpuContext->OnWindowResize(this);
		if (m_pCallbacks)
			m_pCallbacks->OnWindowResize(this, ivec2(Event.data1, Event.data2));
		break;
	}
}

// ----------------------------------------------------------------
// Function:	OnDropEvent
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::OnDropEvent(const SDL_DropEvent& Event)
{
#if SDL_VERSION_ATLEAST(2,0,5)
	if (m_pCallbacks && Event.file)
	{
		const FString Filename = Event.file;
		if (Event.type == SDL_DROPFILE)
		{
			if (FFileSystem::DirectoryExists(Filename))
				m_pCallbacks->OnDropFile(this, FPath::ConstructDirectory(Filename));
			else
				m_pCallbacks->OnDropFile(this, FPath::ConstructFilename(Filename));
		}
		else if (Event.type == SDL_DROPTEXT)
			m_pCallbacks->OnDropText(this, Filename);
	}
#endif
}
