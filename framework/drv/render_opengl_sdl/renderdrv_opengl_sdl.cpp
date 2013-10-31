// ----------------------------------------------------------------
// File: renderdrv_opengl_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <framework/base/debug/profile.h>
#include <framework/drv/render_opengl/renderdrv_opengl.h>

// ----------------------------------------------------------------
// Class:		FRenderDriver_OpenGL_SDL
// Description: OpenGL with GLFW context handling
// ----------------------------------------------------------------
class FRenderDriver_OpenGL_SDL : public FRenderDriver_OpenGL
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL_SDL, FRenderDriver_OpenGL);

public:
	FRenderDriver_OpenGL_SDL() : m_pWindow(nullptr), m_pGLContext(nullptr) { }

	virtual bool Install(int Width, int Height, int Flags, const char* pName);
	virtual void Uninstall();
	virtual void PageFlip();

private:
	SDL_Window* m_pWindow;
	SDL_GLContext m_pGLContext;
};

F_CLASS_REGISTER_EX(FRenderDriver_OpenGL_SDL, "OpenGLDrv");

// ----------------------------------------------------------------
// Function:	OnContextResize
// Description: GLFW callback
// ----------------------------------------------------------------
static void OnContextResize(int w, int h)
{
	FRenderDriver_OpenGL* pDrv = FRenderDriver_OpenGL::ms_pInstance;
	pDrv->OnContextResize(ivec2(w, h));
}

// ----------------------------------------------------------------
// Function:	OnContextDestroy
// Description: GLFW callback
// ----------------------------------------------------------------
static int OnContextDestroy()
{
	FRenderDriver_OpenGL* pDrv = FRenderDriver_OpenGL::ms_pInstance;
	pDrv->OnContextDestroy();

	return 0;
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FRenderDriver_OpenGL_SDL::Install(int Width, int Height, int Flags, const char* pName)
{
#if defined F_CONFIG_DEBUG
	m_bDebugContext = true;
#endif

	m_pWindow = SDL_CreateWindow(pName, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, Width, Height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (m_pWindow == nullptr)
	{
		FTraceMessage("[OpenGLDrv] Window creation failed\n");
		return false;
	}

	int ContextFlags = SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG;
	if (m_bDebugContext)
		ContextFlags |= SDL_GL_CONTEXT_DEBUG_FLAG; 

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, ContextFlags);

	m_pGLContext = SDL_GL_CreateContext(m_pWindow);
	if (m_pGLContext == nullptr)
	{
		FTraceMessage("[OpenGLDrv] Context creation failed\n");
		return false;
	}

	return FRenderDriver_OpenGL::Install(Width, Height, Flags, pName);
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL_SDL::Uninstall()
{
	FRenderDriver_OpenGL::Uninstall();

	SDL_GL_DeleteContext(m_pGLContext);
	SDL_DestroyWindow(m_pWindow);

	m_pGLContext = nullptr;
	m_pWindow = nullptr;
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL_SDL::PageFlip()
{
	F_PROFILER_SCOPE();

	SDL_GL_SwapWindow(m_pWindow);

	SDL_Event Event;
    while (SDL_PollEvent(&Event))
	{
		switch (Event.type)
		{
		case SDL_QUIT:
		case SDL_APP_TERMINATING:
			OnContextDestroy();
			break;
		}
	}

	FRenderDriver_OpenGL::PageFlip();
}
