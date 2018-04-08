// ----------------------------------------------------------------
// File: gpu_opengl_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_WINDOWS
#	include <framework/driver/base_win/windows_h_pre.h>
#endif
#include <string.h> // [scan-build]: error: use of undeclared identifier 'memcpy' expanded from macro 'SDL_memcpy'
#include <framework/sdk/SDL2/SDL.h>
#include <framework/sdk/SDL2/SDL_opengl.h>
#if defined F_PLATFORM_WINDOWS
#	include <framework/driver/base_win/windows_h_post.h>
#endif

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
	FGpuContext_OpenGL_SDL() : m_pSDLWindow(nullptr), m_pSDLGLContext(nullptr) { }

	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) override;
	virtual void Destroy() override;
	virtual void Activate() override;
	virtual void Deactivate() override;
	virtual void PageFlip() override;

private:
	SDL_Window* m_pSDLWindow;
	SDL_GLContext m_pSDLGLContext;
};

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FGpuContext_OpenGL_SDL::Create(FWindow* pWindow, const FWindowGpuContextInfo& Info)
{
	F_ASSERT(m_Version > 0);

	const int MajorVersion = m_Version >> 4;
	const int MinorVersion = m_Version & 0xF;

#if defined F_DEBUG
	m_bDebugContext = true;
#endif
	m_pSDLWindow = FSafeCast<FWindow_SDL>(pWindow)->m_pSDLWindow;

	int ContextFlags = SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG;
	if (m_bDebugContext)
		ContextFlags |= SDL_GL_CONTEXT_DEBUG_FLAG;

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, MajorVersion);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, MinorVersion);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, ContextFlags);
	SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, Info.m_bShare);

	m_pSDLGLContext = SDL_GL_CreateContext(m_pSDLWindow);
	if (m_pSDLGLContext == nullptr)
	{
		const FString ErrorMessage = FStringFormat(
			"Failed to initialize OpenGL %i.%i with error message \"%s\". Try updating your graphics drivers.",
			MajorVersion,
			MinorVersion,
			SDL_GetError()
		);

		FLog::Error("[OpenGLDrv] %s", ErrorMessage.GetPtr());

		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenGLDrv", ErrorMessage.GetPtr(), 0);

		return false;
	}

	SDL_GL_SetSwapInterval(Info.m_SwapInterval);

	return LSuperClass::Create(pWindow, Info);
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Destroy()
{
	LSuperClass::Destroy();

	if (m_pSDLGLContext)
		SDL_GL_DeleteContext(m_pSDLGLContext);

	m_pSDLGLContext = nullptr;
	m_pSDLWindow = nullptr;
}

// ----------------------------------------------------------------
// Function:	Activate
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Activate()
{
	F_ASSERT(m_pSDLGLContext != nullptr);
	SDL_GL_MakeCurrent(m_pSDLWindow, m_pSDLGLContext);
}

// ----------------------------------------------------------------
// Function:	Deactivate
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Deactivate()
{
	SDL_GL_MakeCurrent(m_pSDLWindow, nullptr);
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::PageFlip()
{
	F_ASSERT(m_pSDLGLContext != nullptr);
	F_PROFILER_SCOPE();

	// Page flip
	SDL_GL_SwapWindow(m_pSDLWindow);

	LSuperClass::PageFlip();
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL3_SDL
// Description: N/A
// ----------------------------------------------------------------
class FGpuContext_OpenGL3_SDL : public FGpuContext_OpenGL_SDL
{
	F_CLASS_DECLARE(FGpuContext_OpenGL3_SDL, FGpuContext_OpenGL_SDL);

public:
	FGpuContext_OpenGL3_SDL()
	{
		m_Version = 0x33;
		m_ShadingLanguageVersion = "330";
	}
};

F_CLASS_REGISTER_EX(FGpuContext_OpenGL3_SDL, "OpenGL3Drv");

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL4_SDL
// Description: N/A
// ----------------------------------------------------------------
class FGpuContext_OpenGL4_SDL : public FGpuContext_OpenGL_SDL
{
	F_CLASS_DECLARE(FGpuContext_OpenGL4_SDL, FGpuContext_OpenGL_SDL);

public:
	FGpuContext_OpenGL4_SDL()
	{
		m_Version = 0x42;
		m_ShadingLanguageVersion = "420";
	}
};

F_CLASS_REGISTER_EX(FGpuContext_OpenGL4_SDL, "OpenGL4Drv");
