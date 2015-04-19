// ----------------------------------------------------------------
// File: gpu_opengl_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#undef CreateWindow

#include <framework/base/debug/profile.h>
#include <framework/base/system/system.h>
#include <framework/driver/input_sdl/inputdrv_sdl.h>
#include <framework/driver/gpu_opengl/gpu_opengl.h>

F_ASSERT_STATIC(F_INPUT_MAX_TEXT_LENGTH >= SDL_TEXTINPUTEVENT_TEXT_SIZE);

// ----------------------------------------------------------------
// Class:		FRenderDriver_OpenGL_SDL
// Description: OpenGL with SDL context handling
// ----------------------------------------------------------------
class FRenderDriver_OpenGL_SDL : public FGpuDriver_OpenGL
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL_SDL, FGpuDriver_OpenGL);

public:
	FRenderDriver_OpenGL_SDL() : m_pWindow(nullptr), m_pGLContext(nullptr) { }

	virtual bool Install(int Width, int Height, int Flags, const char* pName);
	virtual void Uninstall();
	virtual FGpuContext* CreateWindow(const FGpuCreateWindowParams&);
	virtual void PageFlip();

	void PollEvents();

private:
	SDL_Window* m_pWindow;
	SDL_GLContext m_pGLContext;
	bool m_bFirstPageFlip;
};

F_CLASS_REGISTER_EX(FRenderDriver_OpenGL_SDL, "OpenGLDrv");

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FRenderDriver_OpenGL_SDL::Install(int Width, int Height, int Flags, const char* pName)
{
	SDL_Init(SDL_INIT_VIDEO);

#if defined F_CONFIG_DEBUG
	m_bDebugContext = true;
#endif
	m_bFirstPageFlip = true;

	m_pWindow = SDL_CreateWindow(pName, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, Width, Height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
	if (m_pWindow == nullptr)
	{
		FLog::Print("[OpenGLDrv] Window creation failed\n");
		return false;
	}

	int ContextFlags = SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG;
	if (m_bDebugContext)
		ContextFlags |= SDL_GL_CONTEXT_DEBUG_FLAG; 

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, ContextFlags);

	m_pGLContext = SDL_GL_CreateContext(m_pWindow);
	if (m_pGLContext == nullptr)
	{
		FLog::Print("[OpenGLDrv] Context creation failed with error message '%s'\n", SDL_GetError());
		return false;
	}

	return FGpuDriver_OpenGL::Install(Width, Height, Flags, pName);
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL_SDL::Uninstall()
{
	FGpuDriver_OpenGL::Uninstall();

	SDL_GL_DeleteContext(m_pGLContext);
	SDL_DestroyWindow(m_pWindow);

	m_pGLContext = nullptr;
	m_pWindow = nullptr;
}

// ----------------------------------------------------------------
// Function:	CreateWindow
// Description: N/A
// ----------------------------------------------------------------
FGpuContext* FRenderDriver_OpenGL_SDL::CreateWindow(const FGpuCreateWindowParams&)
{
	return nullptr;
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL_SDL::PageFlip()
{
	F_PROFILER_SCOPE();

	// Page flip
	SDL_GL_SwapWindow(m_pWindow);

	// Show window after first page flip to avoid a white flash
	if (m_bFirstPageFlip)
	{
		SDL_ShowWindow(m_pWindow);
		m_bFirstPageFlip = false;
	}

	PollEvents();

	FGpuDriver_OpenGL::PageFlip();
}

// ----------------------------------------------------------------
// Function:	PollEvents
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL_SDL::PollEvents()
{
	FInputDriver_SDL* pInputDrv = m_pSystem->FindSubsystem<FInputDriver_SDL>();
	SDL_Event Event;

	while (SDL_PollEvent(&Event))
	{
		switch (Event.type)
		{
			case SDL_QUIT:
			case SDL_APP_TERMINATING:
				OnContextDestroy();
				break;
			case SDL_WINDOWEVENT:
				switch (Event.window.event)
				{
					case SDL_WINDOWEVENT_CLOSE:
						OnContextDestroy();
						break;
					case SDL_WINDOWEVENT_RESIZED:
						OnContextResize(ivec2(Event.window.data1, Event.window.data2));
						break;
				}
				break;
			default:
				// Feed input driver
				if (pInputDrv)
					pInputDrv->HandleSDLEvent(Event);
				break;
		}
	}
}
