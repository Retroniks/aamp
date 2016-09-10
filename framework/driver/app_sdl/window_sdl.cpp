// ----------------------------------------------------------------
// File: window_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <framework/gpu/gpu_context.h>
#include "window_sdl.h"

// ----------------------------------------------------------------
// Function:	FWindow_SDL
// Description: N/A
// ----------------------------------------------------------------
FWindow_SDL::FWindow_SDL()
{
	m_pWindow = nullptr;
	m_pGpuContext = nullptr;
	m_bMouseFocus = false;
	m_bKeyboardFocus = true;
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

	SDL_DestroyWindow(m_pWindow);
	m_pWindow = nullptr;
}

// ----------------------------------------------------------------
// Function:	Show
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::Show()
{
	SDL_ShowWindow(m_pWindow);
}

// ----------------------------------------------------------------
// Function:	Hide
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::Hide()
{
	SDL_HideWindow(m_pWindow);
}

// ----------------------------------------------------------------
// Function:	SetCaption
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::SetCaption(const FString& Caption)
{
	SDL_SetWindowTitle(m_pWindow, Caption.GetPtr());
}

// ----------------------------------------------------------------
// Function:	GetSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FWindow_SDL::GetSize() const
{
	int Width = 0;
	int Height = 0;
	SDL_GetWindowSize(m_pWindow, &Width, &Height);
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
	SDL_GL_GetDrawableSize(m_pWindow, &Width, &Height);
	return ivec2(Width, Height);
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
void FWindow_SDL::Create(const FWindowInfo& Info)
{
	uint32 Flags = SDL_WINDOW_OPENGL;

	if (Info.m_bHidden)
		Flags |= SDL_WINDOW_HIDDEN;
	if (Info.m_bResizeable)
		Flags |= SDL_WINDOW_RESIZABLE;

	// Create window
	m_pWindow = SDL_CreateWindow(Info.m_Caption.GetPtr(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, Info.m_Width, Info.m_Height, Flags);

	SDL_SetWindowData(m_pWindow, "FWindow", this);

	// Create GPU context
	if (Info.m_GpuContextInfo.m_ClassName)
	{
		m_pGpuContext = FSafeCast<FGpuContext>(FClassFactory::CreateRaw(Info.m_GpuContextInfo.m_ClassName));
		if (!m_pGpuContext->Create(this, Info.m_GpuContextInfo))
		{
			m_pGpuContext = nullptr;
			delete m_pGpuContext;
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
		m_OnClose();
		break;

	case SDL_WINDOWEVENT_ENTER:
		m_bMouseFocus = true;
		break;
    case SDL_WINDOWEVENT_LEAVE:
		m_bMouseFocus = false;
		break;
    case SDL_WINDOWEVENT_FOCUS_GAINED:
		m_bKeyboardFocus = true;
		break;
	case SDL_WINDOWEVENT_FOCUS_LOST:
		m_bKeyboardFocus = false;
		break;

	case SDL_WINDOWEVENT_RESIZED:
	case SDL_WINDOWEVENT_SIZE_CHANGED:
		if (m_pGpuContext)
			m_pGpuContext->OnWindowResize(this);

		m_OnResize(ivec2(Event.data1, Event.data2));
		break;
	}
}
