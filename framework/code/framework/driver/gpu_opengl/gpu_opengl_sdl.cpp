// ----------------------------------------------------------------
// File: gpu_opengl_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <glad/gl.h>
#include <framework/base/debug/profile.h>
#include <framework/base/system/system.h>
#include <framework/driver/gpu_opengl/gpu_opengl_context.h>
#include <framework/driver/app_sdl/window_sdl.h>

#define F_GL_FINISH_ON_RESIZE // Windows can stall or crash driver when resizing and copying a redirection bitmap with outstanding GPU work (Tested on both Intel and NVIDIA drivers)

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL_SDL
// Description:	OpenGL with SDL context handling
// ----------------------------------------------------------------
class FGpuContext_OpenGL_SDL : public FGpuContext_OpenGL
{
	F_CLASS_DECLARE(FGpuContext_OpenGL_SDL, FGpuContext_OpenGL);

public:
	virtual bool Create(FWindow*, const FGpuContextDesc&) override final;
	virtual void Destroy() override final;
	virtual void Activate() override final;
	virtual void Deactivate() override final;
	virtual void PageFlip() override final;

protected:
	virtual void ApplySwapInterval(FGpuSwapInterval Interval) override final;

private:
	SDL_Window* m_pSDLWindow = nullptr;
	SDL_GLContext m_pSDLGLContext = nullptr;
#ifdef F_GL_FINISH_ON_RESIZE
	ivec2 m_LastSwapchainSize = { 0, 0 };
#endif
};

// ----------------------------------------------------------------
// Function:	Create
// Description:	N/A
// ----------------------------------------------------------------
bool FGpuContext_OpenGL_SDL::Create(FWindow* pWindow, const FGpuContextDesc& Info)
{
	F_ASSERT(m_OpenGLVersion > 0);

	const int MajorVersion = m_OpenGLVersion / 100;
	const int MinorVersion = (m_OpenGLVersion / 10) % 10;

	int ContextFlags = SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG;
	if (Info.m_ValidationLevel > 0)
		ContextFlags |= SDL_GL_CONTEXT_DEBUG_FLAG;

	if (Info.m_pShareContext)
	{
		Info.m_pShareContext->Activate();
		m_ShaderRegistry = FSafeCast<FGpuContext_OpenGL_SDL>(Info.m_pShareContext)->m_ShaderRegistry;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, MajorVersion);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, MinorVersion);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, ContextFlags);
	SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, Info.m_pShareContext != nullptr);
	SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, 1);

	m_pSDLWindow = FSafeCast<FWindow_SDL>(pWindow)->GetSDLWindow();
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

	SDL_GL_MakeCurrent(m_pSDLWindow, m_pSDLGLContext);
	int bSRGBCapable = 0;
	SDL_GL_GetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, &bSRGBCapable);
	m_Capabilities.m_bSwapchainSRGB = bSRGBCapable != 0;
	ApplySwapInterval(Info.m_SwapInterval);

	const int LoadedVersion = gladLoadGL(SDL_GL_GetProcAddress);
	if (LoadedVersion == 0)
	{
		FLog::Error("[OpenGLDrv] gladLoadGL failed");
		return false;
	}

	// Check loaded OpenGL version
	if (LoadedVersion < GLAD_MAKE_VERSION(MajorVersion, MinorVersion))
	{
		const FString ErrorMessage = FStringFormat(
			"OpenGL %i.%i is required but only %i.%i is supported. Try updating your graphics drivers.",
			MajorVersion,
			MinorVersion,
			GLAD_VERSION_MAJOR(LoadedVersion),
			GLAD_VERSION_MINOR(LoadedVersion)
		);

		FLog::Error("[OpenGLDrv] %s", ErrorMessage.GetPtr());

		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenGLDrv", ErrorMessage.GetPtr(), 0);

		SDL_GL_DestroyContext(m_pSDLGLContext);
		m_pSDLGLContext = nullptr;

		return false;
	}

	return LSuperClass::Create(pWindow, Info);
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Destroy()
{
	LSuperClass::Destroy();

	if (m_pSDLGLContext)
		SDL_GL_DestroyContext(m_pSDLGLContext);

	m_pSDLGLContext = nullptr;
	m_pSDLWindow = nullptr;

#ifdef F_GL_FINISH_ON_RESIZE
	m_LastSwapchainSize = ivec2(0, 0);
#endif
}

// ----------------------------------------------------------------
// Function:	Activate
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Activate()
{
	F_ASSERT(m_pSDLGLContext != nullptr);

	if (!SDL_GL_MakeCurrent(m_pSDLWindow, m_pSDLGLContext))
		FLog::Error("[OpenGLDrv] Failed to make the context current with error message \"%s\"", SDL_GetError());
}

// ----------------------------------------------------------------
// Function:	Deactivate
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::Deactivate()
{
	if (SDL_GL_GetCurrentContext() == m_pSDLGLContext)
		SDL_GL_MakeCurrent(m_pSDLWindow, nullptr);
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::PageFlip()
{
	F_ASSERT(m_pSDLGLContext != nullptr);
	F_PROFILER_SCOPE();

#ifdef F_GL_FINISH_ON_RESIZE
	if (m_LastSwapchainSize != m_SwapchainDesc.m_Size)
	{
		glFinish();
		m_LastSwapchainSize = m_SwapchainDesc.m_Size;
	}
#endif

	if (!SDL_GL_SwapWindow(m_pSDLWindow))
		FLog::Error("[OpenGLDrv] SDL_GL_SwapWindow failed with error message \"%s\"", SDL_GetError());
}

// ----------------------------------------------------------------
// Function:	ApplySwapInterval
// Description:	N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL_SDL::ApplySwapInterval(FGpuSwapInterval Interval)
{
	int SDLInterval = 1;
	switch (Interval)
	{
		case FGpuSwapInterval::VSYNC:
			SDLInterval = 1;
			break;
		case FGpuSwapInterval::IMMEDIATE:
			SDLInterval = 0;
			break;
		case FGpuSwapInterval::MAILBOX:
			// OpenGL has no mailbox mode
			FLog::Warning("[OpenGLDrv] Requested present mode not supported, falling back to VSYNC");
			SDLInterval = 1;
			break;
		default:
			F_ASSERT_MSG(false, "Invalid swap interval");
			break;
	}

	if (!SDL_GL_SetSwapInterval(SDLInterval))
		FLog::Warning("[OpenGLDrv] SDL_GL_SetSwapInterval failed: %s", SDL_GetError());
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL3_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuContext_OpenGL3_SDL : public FGpuContext_OpenGL_SDL
{
	F_CLASS_DECLARE(FGpuContext_OpenGL3_SDL, FGpuContext_OpenGL_SDL);

public:
	FGpuContext_OpenGL3_SDL()
	{
		m_OpenGLVersion = 330;
	}
};

F_CLASS_REGISTER_EX(FGpuContext_OpenGL3_SDL, "OpenGL3Drv");

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		FGpuContext_OpenGL4_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FGpuContext_OpenGL4_SDL : public FGpuContext_OpenGL_SDL
{
	F_CLASS_DECLARE(FGpuContext_OpenGL4_SDL, FGpuContext_OpenGL_SDL);

public:
	FGpuContext_OpenGL4_SDL()
	{
		m_OpenGLVersion = 460;
	}
};

F_CLASS_REGISTER_EX(FGpuContext_OpenGL4_SDL, "OpenGLDrv");
