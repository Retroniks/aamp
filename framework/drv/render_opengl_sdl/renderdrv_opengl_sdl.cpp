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
	const bool bDebugContext = F_CONFIG_DEBUG ? true : false;

	m_pWindow = SDL_CreateWindow(pName, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, Width, Height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (m_pWindow == nullptr)
	{
		FTraceMessage("[OpenGLDrv] Window creation failed\n");
		return false;
	}

	m_pGLContext = SDL_GL_CreateContext(m_pWindow);
	if (m_pGLContext == nullptr)
	{
		FTraceMessage("[OpenGLDrv] Context creation failed\n");
		return false;
	}

	/*
	glfwOpenWindowHint(GLFW_OPENGL_VERSION_MAJOR, 3);
	glfwOpenWindowHint(GLFW_OPENGL_VERSION_MINOR, 2);
	glfwOpenWindowHint(GLFW_OPENGL_FORWARD_COMPAT, 0);
	glfwOpenWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
	if (bDebugContext)
		glfwOpenWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, 1);

	if (Flags & F_RENDER_FLAG_MSAA_X1)
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 1);
	else if (Flags & F_RENDER_FLAG_MSAA_X2)
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 2);
	else if (Flags & F_RENDER_FLAG_MSAA_X4)
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 4);
	else
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 0);

	if (!glfwOpenWindow(Width, Height, 8, 8, 8, 8, 16, 8, (Flags & F_RENDER_FLAG_FULLSCREEN) ? GLFW_FULLSCREEN : GLFW_WINDOW))
	{
		FTraceMessage("[OpenGLDrv] Context creation failed\n");
		return false;
	}

	glfwSetWindowTitle(pName);
	glfwSetWindowSizeCallback(::OnContextResize);
	glfwSetWindowCloseCallback(::OnContextDestroy);
	*/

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
			OnContextDestroy();
			break;
		}
	}

	FRenderDriver_OpenGL::PageFlip();
}
