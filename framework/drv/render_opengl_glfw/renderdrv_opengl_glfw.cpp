// ----------------------------------------------------------------
// File: renderdrv_opengl_glfw.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <sdk/glfw/include/GL/glfw.h>
#include <framework/base/debug/profile.h>
#include <framework/drv/render_opengl/renderdrv_opengl.h>

// ----------------------------------------------------------------
// Class:		FRenderDriver_OpenGL_GLFW
// Description: OpenGL with GLFW context handling
// ----------------------------------------------------------------
class FRenderDriver_OpenGL_GLFW : public FRenderDriver_OpenGL
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL_GLFW, FRenderDriver_OpenGL);

public:
	virtual bool Install(int Width, int Height, int Flags, const char* pName);
	virtual void Uninstall();
	virtual void PageFlip();
};

F_CLASS_REGISTER_EX(FRenderDriver_OpenGL_GLFW, "OpenGLDrv");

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
bool FRenderDriver_OpenGL_GLFW::Install(int Width, int Height, int Flags, const char* pName)
{
	const bool bDebugContext = F_CONFIG_DEBUG ? true : false;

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

	return FRenderDriver_OpenGL::Install(Width, Height, Flags, pName);
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL_GLFW::Uninstall()
{
	FRenderDriver_OpenGL::Uninstall();

	glfwCloseWindow();
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL_GLFW::PageFlip()
{
	F_PROFILER_SCOPE();

	glfwSwapBuffers();

	FRenderDriver_OpenGL::PageFlip();
}
