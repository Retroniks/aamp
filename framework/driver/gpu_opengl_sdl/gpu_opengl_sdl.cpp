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
#include <framework/driver/gpu_opengl/gpu_opengl.h>
#include <framework/driver/app_sdl/window_sdl.h>

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL_SDL
// Description: OpenGL with SDL context handling
// ----------------------------------------------------------------
class FGpuContext_OpenGL_SDL : public FGpuContext_OpenGL
{
	F_CLASS_DECLARE(FGpuContext_OpenGL_SDL, FGpuContext_OpenGL);

public:
	FGpuContext_OpenGL_SDL() : m_pWindow(nullptr), m_pGLContext(nullptr) { }

	virtual bool Create(FWindow*, bool bShare) override;
	virtual void Destroy() override;
	virtual void Activate() override;
	virtual void Deactivate() override;
	virtual void PageFlip() override;

private:
	SDL_Window* m_pWindow;
	SDL_GLContext m_pGLContext;
	bool m_bFirstPageFlip;
};

F_CLASS_REGISTER_EX(FGpuContext_OpenGL_SDL, "OpenGLDrv");

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FGpuContext_OpenGL_SDL::Create(FWindow* pWindow, bool bShare)
{
#if defined F_CONFIG_DEBUG
	m_bDebugContext = true;
#endif
	m_bFirstPageFlip = true;
	m_pWindow = safe_cast<FWindow_SDL>(pWindow)->GetSDLWindow();

	int ContextFlags = SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG;
	if (m_bDebugContext)
		ContextFlags |= SDL_GL_CONTEXT_DEBUG_FLAG; 

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, ContextFlags);
	SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, bShare);

	m_pGLContext = SDL_GL_CreateContext(m_pWindow);
	if (m_pGLContext == nullptr)
	{
		FLog::Print("[OpenGLDrv] Context creation failed with error message '%s'\n", SDL_GetError());
		return false;
	}

	return LSuperClass::Create(pWindow, bShare);
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Destroy()
{
	LSuperClass::Destroy();

	if (m_pGLContext)
		SDL_GL_DeleteContext(m_pGLContext);

	m_pGLContext = nullptr;
	m_pWindow = nullptr;
}

// ----------------------------------------------------------------
// Function:	Activate
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Activate()
{
	F_ASSERT(m_pGLContext != nullptr);
	SDL_GL_MakeCurrent(m_pWindow, m_pGLContext);
}

// ----------------------------------------------------------------
// Function:	Deactivate
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Deactivate()
{
	SDL_GL_MakeCurrent(m_pWindow, nullptr);
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::PageFlip()
{
	F_ASSERT(m_pGLContext != nullptr);
	F_PROFILER_SCOPE();

	// Page flip
	SDL_GL_SwapWindow(m_pWindow);

	// Show window after first page flip to avoid a white flash
	if (m_bFirstPageFlip)
	{
		SDL_ShowWindow(m_pWindow);
		m_bFirstPageFlip = false;
	}

	LSuperClass::PageFlip();
}
