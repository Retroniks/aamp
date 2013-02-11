// ----------------------------------------------------------------
// File: renderdrv_opengl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_IPHONE
#	define F_RENDER_OPENGL_ES2 // OpenGL ES 2.0
#endif

#include <cstdlib>

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>

#include <framework/base/debug/profile.h>
#include <framework/graphics/render/renderdrv.h>
#include <framework/graphics/raster/image.h>

#include "renderdrv_opengl_shadercontext.h"

// ----------------------------------------------------------------
// Class:		FRenderDriver_OpenGL
// Description: OpenGL implementation
// ----------------------------------------------------------------
class FRenderDriver_OpenGL : public FRenderDriver
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL, FRenderDriver);

public:
	FRenderDriver_OpenGL();
	~FRenderDriver_OpenGL();

	virtual bool Install(int Width, int Height, int Flags, const char* pName);
	virtual void Uninstall();

	virtual void LoadPrograms(const FString& Path);
	virtual void ReloadPrograms();

	virtual void Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags);
	virtual void PageFlip();

	virtual int GetFeature(FRenderFeature);
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(m_BackbufferWidth, m_BackbufferHeight); }
	virtual FRenderDeviceVendor GetVendor() const { return m_Vendor; };
	virtual const FRenderDriverStats& GetInfo() const { return m_Stat; }

	void SetViewport(const ivec2& Position, const ivec2& Dimensions);

	void Command_Clear(int ClearFlags);
	void Command_SetRenderTarget(FRenderCommand_Target*);
	void Command_RenderGeometry(const FRenderGeometry*, const FRenderAttrib*);

	void OnContextResize(const ivec2& Size);
	void OnContextDestroy();

	void AddToDeleteQueue(FRenderBackendResource*);
	void ProcessDeleteQueue();

	static int TranslateUsage(FRenderDriverUsage);
	static int TranslateDataType(FRenderDriverDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(FRenderDriverStencilOp);
	static int TranslateStencilTest(FRenderTest);
	static int TranslateTexFormat(FRenderTextureFormat);
	static int TranslateTexClamp(FRenderTextureClamp);
	static int TranslateTexture(FRenderTextureType);
	static int TranslatePrimitive(FRenderPrimitive);
	static int TranslateBufferType(FRenderBufferType);

	static FRenderDriver_OpenGL* ms_pInstance;

private:
	void ReplicateAttrib(const FRenderGeometry*, const FRenderAttrib*, bool bForce = false);

	void RefreshBuffer(FRenderBuffer*);
	void RefreshTexture(FTexture*);
	void RefreshRenderTarget(FRenderTarget*);

private:
	FArray<FRenderBackendResource*> m_DeleteQueue;

	FShaderContext_OpenGL m_ShaderContext;
	FShaderContext_OpenGL::LShader* m_pLastShader;

	FRenderDeviceVendor m_Vendor;
	FRenderDriverStats m_Stat;
	FRenderAttrib m_CachedState;
	FRenderTarget* m_pRenderTarget;

	GLint m_UniformBufferAlignment;

	ivec2 m_ViewportPos;
	ivec2 m_ViewportDim;

	int32 m_BackbufferWidth;
	int32 m_BackbufferHeight;

	int32 m_RenderTargetHeight;
};

F_CLASS_REGISTER_EX(FRenderDriver_OpenGL, "OpenGLDrv");

// ----------------------------------------------------------------
// Class:		FRenderGL_Resource
// Description: N/A
// ----------------------------------------------------------------
class FRenderGL_Resource : public FRenderBackendResource
{
public:
	void OnDestroy()
	{
		FRenderDriver_OpenGL* pRenderGL = FRenderDriver_OpenGL::ms_pInstance;
		pRenderGL->AddToDeleteQueue(this);
	}
};

// ----------------------------------------------------------------
// Class:		FRenderGL_Buffer
// Description: Buffer resource (index, vertex, uniform buffers)
// ----------------------------------------------------------------
class FRenderGL_Buffer : public FRenderGL_Resource
{
public:
	FRenderGL_Buffer(FRenderBuffer* pBuffer, const void* pBufferData)
	{
		F_ASSERT(!pBuffer->m_pReferenceBuffer);

		GLenum UsageGL = FRenderDriver_OpenGL::TranslateUsage(pBuffer->m_Usage);
		m_TargetGL = FRenderDriver_OpenGL::TranslateBufferType(pBuffer->m_Type);

		glGenBuffers(1, &m_hBufferGL);
		glBindBuffer(m_TargetGL, m_hBufferGL);
		glBufferData(m_TargetGL, pBuffer->m_ByteWidth, pBufferData, UsageGL);
	}

	~FRenderGL_Buffer()
	{
		glDeleteBuffers(1, &m_hBufferGL);
	}

	void Update(void* pData, int ByteOffset, int ByteWidth)
	{
		glBindBuffer(m_TargetGL, m_hBufferGL);
		glBufferSubData(m_TargetGL, ByteOffset, ByteWidth, nullptr);
		glBufferSubData(m_TargetGL, ByteOffset, ByteWidth, pData);
	}

	static FRenderGL_Buffer* Get(FRenderBuffer* pBuffer)
	{
		FRenderBackendResource* pResource;

		if (pBuffer->m_pReferenceBuffer)
			pResource = pBuffer->m_pReferenceBuffer->m_pResource;
		else
			pResource = pBuffer->m_pResource;

		return static_cast<FRenderGL_Buffer*>(pResource);
	}

	GLuint m_TargetGL;
	GLuint m_hBufferGL;
};

// ----------------------------------------------------------------
// Class:		FRenderGL_Texture
// Description: Texture resource
// ----------------------------------------------------------------
class FRenderGL_Texture : public FRenderGL_Resource
{
public:
	FRenderGL_Texture(FTexture* pTexture, const void* pTextureData)
	{
		F_ASSERT(pTexture != nullptr);

		int TexFlags = pTexture->m_Flags;

		glGenTextures(1, &m_hTextureGL);
		glBindTexture(GL_TEXTURE_2D, m_hTextureGL);

		SetGLClamp(pTexture->m_Clamp);
		SetGLFilter(pTexture->m_Filter);

		GLenum TypeGL = GetGLType(pTexture->m_Format);
		GLenum FormatGL = GetGLFormat(pTexture->m_Format);
		GLint InternalFormatGL = FRenderDriver_OpenGL::TranslateTexFormat(pTexture->m_Format);

		glTexImage2D(GL_TEXTURE_2D, 0, InternalFormatGL, pTexture->m_Width, pTexture->m_Height, 0, FormatGL, TypeGL, pTextureData);

		if (TexFlags & F_RENDER_TEXTURE_FLAG_SHADOWMAP)
		{
			F_ASSERT2(pTexture->m_Format & R_RENDER_ZFMT_BIT, "Shadow texture must have depth format");
			//glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		}
		else
		{
			F_ASSERT(!(TexFlags & F_RENDER_TEXTURE_FLAG_SHADOWMAP));
		}

		if (pTexture->HasMipmapFilter())
			glGenerateMipmap(GL_TEXTURE_2D);
	}

	~FRenderGL_Texture()
	{
		glDeleteTextures(1, &m_hTextureGL);
	}

	void SetGLClamp(FRenderTextureClamp Clamp)
	{
		switch (Clamp)
		{
			case F_RENDER_TEXTURE_CLAMP_NONE:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_REPEAT);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
				break;
			case F_RENDER_TEXTURE_CLAMP_EDGE:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
				break;
			default:
				F_BREAKPOINT;
		}
	}

	void SetGLFilter(FRenderTextureFilter Filter)
	{
		switch (Filter)
		{
			case F_RENDER_TEXTURE_FILTER_NEAREST:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
				break;
			case F_RENDER_TEXTURE_FILTER_NEAREST_MIPMAP:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
				break;
			case F_RENDER_TEXTURE_FILTER_BILINEAR:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				break;
			case F_RENDER_TEXTURE_FILTER_BILINEAR_MIPMAP:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				break;
			case F_RENDER_TEXTURE_FILTER_SHADOW:
				if (FRenderDriver_OpenGL::ms_pInstance->GetFeature(F_RENDER_FEATURE_HARDWARE_PCF))
					SetGLFilter(F_RENDER_TEXTURE_FILTER_BILINEAR); // Supports hardware PCF
				else
					SetGLFilter(F_RENDER_TEXTURE_FILTER_NEAREST);
				break;
			default:
				F_BREAKPOINT;
		}
	}

	int GetGLType(FRenderTextureFormat Fmt)
	{
		switch (Fmt)
		{
			case F_RENDER_TEXTURE_FMT_R16F:
			case F_RENDER_TEXTURE_FMT_R32F:
				return GL_FLOAT;

			case F_RENDER_TEXTURE_FMT_Z24_S8:
				return GL_UNSIGNED_INT_24_8;

			default:
				return GL_UNSIGNED_BYTE;
		}
	}

	int GetGLFormat(FRenderTextureFormat Fmt)
	{
		switch (Fmt)
		{
			case F_RENDER_TEXTURE_FMT_R8:
			case F_RENDER_TEXTURE_FMT_R16F:
			case F_RENDER_TEXTURE_FMT_R32F:
				return GL_RED;

			case F_RENDER_TEXTURE_FMT_RGB8:
			case F_RENDER_TEXTURE_FMT_SRGB8:
				return GL_RGB;

			case F_RENDER_TEXTURE_FMT_RGBA8:
			case F_RENDER_TEXTURE_FMT_RGB10_A2:
			case F_RENDER_TEXTURE_FMT_RGBA16F:
			case F_RENDER_TEXTURE_FMT_RGBA32F:
			case F_RENDER_TEXTURE_FMT_SRGB8_A8:
				return GL_RGBA;

			case F_RENDER_TEXTURE_FMT_Z16:
			case F_RENDER_TEXTURE_FMT_Z24:
			case F_RENDER_TEXTURE_FMT_Z32:
				return GL_DEPTH_COMPONENT;

			case F_RENDER_TEXTURE_FMT_Z24_S8:
				return GL_DEPTH_STENCIL;
		}

		F_BREAKPOINT;
		return 0;
	}

	GLuint m_hTextureGL;
};

// ----------------------------------------------------------------
// Class:		FRenderGL_FBO
// Description: Framebuffer object resource
// ----------------------------------------------------------------
class FRenderGL_FBO : public FRenderGL_Resource
{
public:
	FRenderGL_FBO(FRenderTarget* pRenderTarget) : m_pRenderTarget(pRenderTarget)
	{
		glGenFramebuffers(1, &m_hFramebufferGL);
		glBindFramebuffer(GL_FRAMEBUFFER, m_hFramebufferGL);

		int nColorAttachments = pRenderTarget->GetNumColorAttachments();

		// Attach color textures
		for (int i = 0; i < nColorAttachments; i++)
		{
			FTexture* pTexture = pRenderTarget->GetColorAttachment(i);
			FRenderGL_Texture* pTextureGL = (FRenderGL_Texture*)pTexture->m_pResource;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0+i, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, 0);
		}

		// Attach depth texture
		if (pRenderTarget->GetDepthAttachment())
		{
			FTexture* pTexture = pRenderTarget->GetDepthAttachment();
			FRenderGL_Texture* pTextureGL = (FRenderGL_Texture*)pTexture->m_pResource;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, 0);
			if (pTexture->m_Format == F_RENDER_TEXTURE_FMT_Z24_S8)
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, 0);
		}

		// Verify
		if (nColorAttachments == 0)
		{
			glDrawBuffer(GL_NONE);
			glReadBuffer(GL_NONE);
		}

		CheckStatus();

		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		if (nColorAttachments == 0)
		{
			glDrawBuffer(GL_BACK);
			glReadBuffer(GL_BACK);
		}
	}

	~FRenderGL_FBO()
	{
		glDeleteFramebuffers(1, &m_hFramebufferGL);
	}

	void Bind(int ColorAttachmentMipLevel)
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_hFramebufferGL);

		// Reattach textures with correct mip level
		int nColorAttachments = m_pRenderTarget->GetNumColorAttachments();

		for (int i = 0; i < nColorAttachments; i++)
		{
			FTexture* pTexture = m_pRenderTarget->GetColorAttachment(i);
			FRenderGL_Texture* pTextureGL = (FRenderGL_Texture*)pTexture->m_pResource;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0+i, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, ColorAttachmentMipLevel);
		}
	}

	void CheckStatus()
	{
		F_RENDER_CHECKERRORS;
		int Status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		F_ASSERT(Status == GL_FRAMEBUFFER_COMPLETE);
	}

	GLuint m_hFramebufferGL;
	FRenderTarget* m_pRenderTarget;
};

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
// Function:	ReplicateZTest
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE static void ReplicateZTest(int ZTest)
{
	switch (ZTest)
	{
		case F_RENDER_TEST_LESS:
			glDepthFunc(GL_LESS);
			break;
		case F_RENDER_TEST_LESS_EQUAL:
			glDepthFunc(GL_LEQUAL);
			break;
		case F_RENDER_TEST_EQUAL:
			glDepthFunc(GL_EQUAL);
			break;
		case F_RENDER_TEST_NOT_EQUAL:
			glDepthFunc(GL_NOTEQUAL);
			break;
		case F_RENDER_TEST_GREATER:
			glDepthFunc(GL_GREATER);
			break;
		case F_RENDER_TEST_GREATER_EQUAL:
			glDepthFunc(GL_GEQUAL);
			break;
		case F_RENDER_TEST_ALWAYS:
			glDepthFunc(GL_ALWAYS);
			break;
	}
}

// ----------------------------------------------------------------
// Function:	ReplicateCullMode
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE static void ReplicateCullMode(int CullMode)
{
	switch (CullMode)
	{
		case F_RENDER_FACECULL_NEVER:
			glDisable(GL_CULL_FACE);
			break;
		case F_RENDER_FACECULL_BACKFACE:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
			break;
		case F_RENDER_FACECULL_FRONTFACE:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_FRONT);
			break;
	}
}

// ----------------------------------------------------------------
// Function:	ReplicateBlendMode
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE static void ReplicateBlendMode(int BlendMode)
{
	switch (BlendMode)
	{
		case F_RENDER_BLENDMODE_REPLACE:
			glDisable(GL_BLEND);
			break;
		case F_RENDER_BLENDMODE_ADD:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE);
			break;
		case F_RENDER_BLENDMODE_SCREEN:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
			break;
		case F_RENDER_BLENDMODE_MODULATE:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ZERO, GL_SRC_COLOR);
			break;
		case F_RENDER_BLENDMODE_ALPHAADD:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
			break;
		case F_RENDER_BLENDMODE_ALPHABLEND:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			break;
		case F_RENDER_BLENDMODE_ALPHABLEND_PREMULT:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
			break;
	}
}

// ----------------------------------------------------------------
// Function:	ReplicateRasterMode
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE static void ReplicateRasterMode(int RasterMode)
{
	switch (RasterMode)
	{
		case F_RENDER_RASTERMODE_WIRE:
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			break;
		case F_RENDER_RASTERMODE_FILL:
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			break;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

FRenderDriver_OpenGL* FRenderDriver_OpenGL::ms_pInstance = nullptr;

static void APIENTRY GL_DebugMessage(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, GLvoid* userParam)
{
	const char* pSeverity;
	if (severity == GL_DEBUG_SEVERITY_HIGH_AMD)
		pSeverity = "HIGH";
	else if (severity == GL_DEBUG_SEVERITY_MEDIUM_AMD)
		pSeverity = "MEDIUM";
	else if (severity == GL_DEBUG_SEVERITY_LOW_AMD)
		pSeverity = "LOW";

	FTraceMessage("[OpenGLDrv] Debug message (%s) '%s'\n", pSeverity, message);
}

// ----------------------------------------------------------------
// Function:	FRenderDriver_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FRenderDriver_OpenGL::FRenderDriver_OpenGL()
{
	m_Stat.Reset();

	m_pLastShader = nullptr;
	ms_pInstance = this;
}

// ----------------------------------------------------------------
// Function:	~FRenderDriver_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FRenderDriver_OpenGL::~FRenderDriver_OpenGL()
{
	Uninstall();

	ms_pInstance = nullptr;
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FRenderDriver_OpenGL::Install(int Width, int Height, int Flags, const char* pName)
{
#ifdef F_CONFIG_RELEASE
	bool bDebugContext = false;
#else
	bool bDebugContext = true;
#endif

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

	m_BackbufferWidth = Width;
	m_BackbufferHeight = Height;
	m_pRenderTarget = nullptr;

	glfwSetWindowTitle(pName);
	glfwSetWindowSizeCallback(::OnContextResize);
	glfwSetWindowCloseCallback(::OnContextDestroy);

	if (glewInit() != GLEW_OK)
	{
		FTraceMessage("[OpenGLDrv] GLEW initialization failed\n");
		return false;
	}

	F_RENDER_CHECKERRORS;

	// Check vendor
	const char* pVendorString = (const char*)glGetString(GL_VENDOR);

	if (FStringTools::Find(pVendorString, "NVIDIA") != -1)
		m_Vendor = F_RENDER_VENDOR_NVIDIA;
	else if (FStringTools::Find(pVendorString, "Intel") != -1)
		m_Vendor = F_RENDER_VENDOR_INTEL;
	else if (FStringTools::Find(pVendorString, "ATI") != -1)
		m_Vendor = F_RENDER_VENDOR_ATI;
	else
		m_Vendor = F_RENDER_VENDOR_UNKNOWN;

	FTraceMessage("[OpenGLDrv] GL_VENDOR: %s\n", pVendorString);
	FTraceMessage("[OpenGLDrv] GL_VERSION: %s\n", glGetString(GL_VERSION));
	FTraceMessage("[OpenGLDrv] GL_RENDERER: %s\n", glGetString(GL_RENDERER));

	// Initialize
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClearDepth(1);
	glClearStencil(0);

	glDepthMask(1);
	glColorMask(1,1,1,1);
	glStencilMask(~0);

	glReadBuffer(GL_BACK);
	glDrawBuffer(GL_BACK);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glEnable(GL_DEPTH_TEST);

	// Hints
	glHint(GL_GENERATE_MIPMAP_HINT, GL_NICEST);

	// Set default states
	ReplicateAttrib(nullptr, &m_CachedState, true);
	SetViewport(ivec2(0, 0), ivec2(Width, Height));

	// Get capabilities
	glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &m_UniformBufferAlignment);

	// Enable debug output
	if (bDebugContext && GLEW_ARB_debug_output)
	{
		glDebugMessageCallbackARB(GL_DebugMessage, nullptr);
		glDebugMessageControlARB(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_MEDIUM_ARB, 0, nullptr, GL_TRUE);
	}

	// Check errros
	F_RENDER_CHECKERRORS;

	m_ShaderContext.Initialize(this);

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::Uninstall()
{
	ProcessDeleteQueue();

	m_ShaderContext.UnloadShaders();

	glfwCloseWindow();
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::PageFlip()
{
	F_PROFILER_SCOPE();

	F_RENDER_CHECKERRORS;

	glfwSwapBuffers();

	m_Stat.Reset();

	ProcessDeleteQueue();
}

// ----------------------------------------------------------------
// Function:	LoadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::LoadPrograms(const FString& Path)
{
	m_ShaderContext.LoadShaders(Path);
}

// ----------------------------------------------------------------
// Function:	ReloadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::ReloadPrograms()
{
	m_ShaderContext.ReloadShaders();
}

// ----------------------------------------------------------------
// Function:	Command_Clear
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::Command_Clear(int ClearFlags)
{
	int glClearFlags = TranslateClearFlags(ClearFlags);

	bool bScissorSet = m_CachedState.m_ScissorRect != 0;
	bool bSetDepthMask = (ClearFlags & F_RENDER_CLEARFLAG_DEPTH) && !m_CachedState.m_bWriteZ;
	bool bSetColorMask = (ClearFlags & F_RENDER_CLEARFLAG_COLOR) && !m_CachedState.m_bWriteColor;

	if (bScissorSet)
		glDisable(GL_SCISSOR_TEST);
	if (bSetDepthMask)
		glDepthMask(1);
	if (bSetColorMask)
		glColorMask(1,1,1,1);

	glClear(glClearFlags);

	if (bScissorSet)
		glEnable(GL_SCISSOR_TEST);
	if (bSetDepthMask)
		glDepthMask(0);
	if (bSetColorMask)
		glColorMask(0,0,0,0);
}

int Compare(const void* pA, const void* pB)
{
	FRenderCommand* pCmdA = *(FRenderCommand**)pA;
	FRenderCommand* pCmdB = *(FRenderCommand**)pB;

	return pCmdA->m_Priority - pCmdB->m_Priority;
}

// ----------------------------------------------------------------
// Function:	Command_RenderGeometry
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags)
{
	uint64 Viewport = 0;	

	if (!(Flags & F_RENDER_SUBMIT_FLAG_NOSORT))
		qsort((void*)ppCommands, nCommands, sizeof(FRenderCommand*), Compare);

	for (int i = 0; i < nCommands; i++)
	{
		const FRenderCommand* pCommand = ppCommands[i];

		// Update viewport if necessary
		if (pCommand->m_Viewport && pCommand->m_Viewport != Viewport)
		{
			Viewport = pCommand->m_Viewport;
			ivec2 ViewportPos(Viewport >> 48, (Viewport >> 32) & 0xffff);
			ivec2 ViewportDim((Viewport >> 16) & 0xffff, Viewport & 0xffff);
			SetViewport(ViewportPos, ViewportDim);
		}

		switch (pCommand->m_Type)
		{
		case F_RENDER_COMMAND_CHAIN:
			{
				FRenderCommand_Chain* pCommandData = (FRenderCommand_Chain*)pCommand;
				Submit(pCommandData->m_ppCommands, pCommandData->m_nCommands, F_RENDER_SUBMIT_FLAG_NOSORT);
				break;
			}
		case F_RENDER_COMMAND_CLEAR:
			{
				FRenderCommand_Clear* pCommandData = (FRenderCommand_Clear*)pCommand;
				uint8 ClearFlags = pCommandData->m_ClearFlags;
				if (ClearFlags & F_RENDER_CLEARFLAG_COLOR)
					glClearColor(pCommandData->m_Color.GetRf(), pCommandData->m_Color.GetGf(), pCommandData->m_Color.GetBf(), pCommandData->m_Color.GetAf());
				if (ClearFlags & F_RENDER_CLEARFLAG_DEPTH)
					glClearDepth(pCommandData->m_Depth);
				if (ClearFlags & F_RENDER_CLEARFLAG_STENCIL)
					glClearStencil(pCommandData->m_Stencil);
				Command_Clear(ClearFlags);
				break;
			}
		case F_RENDER_COMMAND_TARGET:
			{
				FRenderCommand_Target* pCommandData = (FRenderCommand_Target*)pCommand;
				Command_SetRenderTarget(pCommandData);
				Viewport = 0; // Reset viewport
				break;
			}
		case F_RENDER_COMMAND_GEOMETRY:
			{
				FRenderCommand_Geometry* pCommandData = (FRenderCommand_Geometry*)pCommand;
				Command_RenderGeometry(pCommandData->m_pGeometry, pCommandData->m_pAttrib);
				break;
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	Command_RenderGeometry
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::Command_RenderGeometry(const FRenderGeometry* pGeometry, const FRenderAttrib* pAttrib)
{
	GLenum PrimitiveGL = FRenderDriver_OpenGL::TranslatePrimitive(pGeometry->m_Primitive);

	if (pGeometry->m_pIB)
	{
		RefreshBuffer(pGeometry->m_pIB);
		RefreshBuffer(pGeometry->m_pVB);

		FRenderGL_Buffer* pIBGL = FRenderGL_Buffer::Get(pGeometry->m_pIB);
		FRenderGL_Buffer* pVBGL = FRenderGL_Buffer::Get(pGeometry->m_pVB);

		glBindBuffer(GL_ARRAY_BUFFER, pVBGL->m_hBufferGL);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pIBGL->m_hBufferGL);

		ReplicateAttrib(pGeometry, pAttrib);

		glDrawElements(PrimitiveGL, pGeometry->m_nCount, GL_UNSIGNED_SHORT, (void*)(pGeometry->m_pIB->m_ByteOffset + pGeometry->m_iFirst*2));
	}
	else
	{
		RefreshBuffer(pGeometry->m_pVB);

		FRenderGL_Buffer* pVBGL = FRenderGL_Buffer::Get(pGeometry->m_pVB);

		glBindBuffer(GL_ARRAY_BUFFER, pVBGL->m_hBufferGL);

		ReplicateAttrib(pGeometry, pAttrib);

		glDrawArrays(PrimitiveGL, pGeometry->m_iFirst, pGeometry->m_nCount);
	}

	// Update stats
	{
		m_Stat.m_nGeometryCommands++;
		if (pGeometry->m_Primitive == F_RENDER_PRIMITIVE_TRIANGLE_LIST)
			m_Stat.m_nTriangles += pGeometry->m_nCount / 3;
		else if (pGeometry->m_Primitive == F_RENDER_PRIMITIVE_TRIANGLE_STRIP)
			m_Stat.m_nTriangles += pGeometry->m_nCount - 2;
	}
}

// ----------------------------------------------------------------
// Function:	ReplicateAttrib
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::ReplicateAttrib(const FRenderGeometry* pGeometry, const FRenderAttrib* pAttrib, bool bForce)
{
	FShaderContext_OpenGL::LShader* pShader = m_pLastShader;

	bool bNewShader = false;

	// Shader
	if (pShader == nullptr || m_CachedState.m_Program != pAttrib->m_Program || m_CachedState.m_ProgramVariation != pAttrib->m_ProgramVariation)
	{
		m_CachedState.m_Program = pAttrib->m_Program;
		m_CachedState.m_ProgramVariation = pAttrib->m_ProgramVariation;

		pShader = m_ShaderContext.GetShader(pAttrib->m_Program, pAttrib->m_ProgramVariation);
		m_pLastShader = pShader;
		bNewShader = true;

#ifdef F_CONFIG_DEBUG
		if (!bForce && !pShader)
		{
			FTraceMessage("[OpenGLDrv] Shader '%s' not found\n", pAttrib->m_Program.GetString());
			return;
		}
#endif
	}

	// Z-Test
	if (m_CachedState.m_ZTest != pAttrib->m_ZTest || bForce)
	{
		m_CachedState.m_ZTest = pAttrib->m_ZTest;
		ReplicateZTest(m_CachedState.m_ZTest);
	}
	// Cull mode
	if (m_CachedState.m_FaceCull != pAttrib->m_FaceCull || bForce)
	{
		m_CachedState.m_FaceCull = pAttrib->m_FaceCull;
		ReplicateCullMode(m_CachedState.m_FaceCull);
	}
	// Blend mode
	if (m_CachedState.m_BlendMode != pAttrib->m_BlendMode || bForce)
	{
		m_CachedState.m_BlendMode = pAttrib->m_BlendMode;
		ReplicateBlendMode(m_CachedState.m_BlendMode);
	}
	// Raster mode
	if (m_CachedState.m_RasterMode != pAttrib->m_RasterMode || bForce)
	{
		m_CachedState.m_RasterMode = pAttrib->m_RasterMode;
		ReplicateRasterMode(m_CachedState.m_RasterMode);
	}
	// Depth offset
	if (m_CachedState.m_DepthOffset != pAttrib->m_DepthOffset || bForce)
	{
		m_CachedState.m_DepthOffset = pAttrib->m_DepthOffset;
		if (m_CachedState.m_DepthOffset)
		{
			glEnable(GL_POLYGON_OFFSET_FILL);
			glPolygonOffset(fp32(m_CachedState.m_DepthOffset >> 4), fp32(m_CachedState.m_DepthOffset & 0xF));
		}
		else
			glDisable(GL_POLYGON_OFFSET_FILL);
	}
	// Z-Write
	if (m_CachedState.m_bWriteZ != pAttrib->m_bWriteZ || bForce)
	{
		m_CachedState.m_bWriteZ = pAttrib->m_bWriteZ;
		if (m_CachedState.m_bWriteZ)
			glDepthMask(1);
		else
			glDepthMask(0);
	}
	// Color write
	if (m_CachedState.m_bWriteColor != pAttrib->m_bWriteColor || bForce)
	{
		m_CachedState.m_bWriteColor = pAttrib->m_bWriteColor;
		if (m_CachedState.m_bWriteColor)
			glColorMask(1, 1, 1, 1);
		else
			glColorMask(0, 0, 0, 0);
	}
	// Scissor
	if (m_CachedState.m_ScissorRect != pAttrib->m_ScissorRect || bForce)
	{
		m_CachedState.m_ScissorRect = pAttrib->m_ScissorRect;
		if (m_CachedState.m_ScissorRect)
		{
			int MinX = (m_CachedState.m_ScissorRect      ) & 0xFFF;
			int MinY = (m_CachedState.m_ScissorRect >> 12) & 0xFFF;
			int MaxX = (m_CachedState.m_ScissorRect >> 24) & 0xFFF;
			int MaxY = (m_CachedState.m_ScissorRect >> 36) & 0xFFF;

			glEnable(GL_SCISSOR_TEST);
			glScissor(MinX, m_BackbufferHeight-MaxY, MaxX-MinX, MaxY-MinY);
		}
		else
			glDisable(GL_SCISSOR_TEST);
	}
	// Stencil
	if (m_CachedState.m_bStencil != pAttrib->m_bStencil || bForce)
	{
		m_CachedState.m_bStencil = pAttrib->m_bStencil;
		if (m_CachedState.m_bStencil)
			glEnable(GL_STENCIL_TEST);
		else
			glDisable(GL_STENCIL_TEST);
	}
	if (m_CachedState.m_bStencil)
	{
		// Stencil mask
		if (m_CachedState.m_StencilMask != pAttrib->m_StencilMask || bForce)
		{
			m_CachedState.m_StencilMask = pAttrib->m_StencilMask;
			glStencilMask(m_CachedState.m_StencilMask);
		}
		// Stencil test back
		if (m_CachedState.m_StencilTestBack != pAttrib->m_StencilTestBack || bForce)
		{
			m_CachedState.m_StencilTestBack = pAttrib->m_StencilTestBack;

			int Test = (m_CachedState.m_StencilTestBack) & 0x0F;
			int Ref = (m_CachedState.m_StencilTestBack >> 4) & 0xFF;
			int Mask = (m_CachedState.m_StencilTestBack >> 12) & 0xFF;

			Test = TranslateStencilTest(FRenderTest(Test));

			glStencilFuncSeparate(GL_BACK, Test, Ref, Mask);
		}
		// Stencil test front
		if (m_CachedState.m_StencilTestFront != pAttrib->m_StencilTestFront || bForce)
		{
			m_CachedState.m_StencilTestFront = pAttrib->m_StencilTestFront;

			int Test = (m_CachedState.m_StencilTestFront) & 0x0F;
			int Ref = (m_CachedState.m_StencilTestFront >> 4) & 0xFF;
			int Mask = (m_CachedState.m_StencilTestFront >> 12) & 0xFF;

			Test = TranslateStencilTest(FRenderTest(Test));

			glStencilFuncSeparate(GL_FRONT, Test, Ref, Mask);
		}
		// Stencil operation back
		if (m_CachedState.m_StencilOpBack != pAttrib->m_StencilOpBack || bForce)
		{
			m_CachedState.m_StencilOpBack = pAttrib->m_StencilOpBack;

			int StencilFail	= (m_CachedState.m_StencilOpBack) & 0xF;
			int ZFail = (m_CachedState.m_StencilOpBack >> 4)  & 0xF;
			int ZPass = (m_CachedState.m_StencilOpBack >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(FRenderDriverStencilOp(StencilFail));
			ZFail = TranslateStencilOp(FRenderDriverStencilOp(ZFail));
			ZPass = TranslateStencilOp(FRenderDriverStencilOp(ZPass));

			glStencilOpSeparate(GL_BACK, StencilFail, ZFail, ZPass);
		}
		// Stencil operation front
		if (m_CachedState.m_StencilOpFront != pAttrib->m_StencilOpFront || bForce)
		{
			m_CachedState.m_StencilOpFront = pAttrib->m_StencilOpFront;

			int StencilFail	= (m_CachedState.m_StencilOpFront) & 0xF;
			int ZFail = (m_CachedState.m_StencilOpFront >> 4)  & 0xF;
			int ZPass = (m_CachedState.m_StencilOpFront >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(FRenderDriverStencilOp(StencilFail));
			ZFail = TranslateStencilOp(FRenderDriverStencilOp(ZFail));
			ZPass = TranslateStencilOp(FRenderDriverStencilOp(ZPass));

			glStencilOpSeparate(GL_FRONT, StencilFail, ZFail, ZPass);
		}
	}
	// Shader
	if (pShader)
	{
		if (bNewShader)
			glUseProgram(pShader->m_hProgram);

		for (int i = 0; i < F_RENDER_MAX_CONSTANTBINDINGS; i++)
		{
			FRenderBuffer* pBuffer = pAttrib->m_pProgramConstants[i];
			if (pBuffer)
			{
				RefreshBuffer(pBuffer);

				FRenderGL_Buffer* pBufferGL = FRenderGL_Buffer::Get(pBuffer);
				glBindBufferRange(GL_UNIFORM_BUFFER, i, pBufferGL->m_hBufferGL, pBuffer->m_ByteOffset, pBuffer->m_ByteWidth);
			}
		}
	}
	// Vertex attributes
	if (pGeometry)
	{
		uint32 VertexAttribUsageMask = pAttrib->m_VertexAttribUsageMask;

		for (int i = 0; i < F_RENDER_MAX_VATTRIB; i++)
		{
			uint32 VertexAttrib = pGeometry->m_VertexAttribs[i];

			if (VertexAttrib > 0 && (VertexAttribUsageMask & (1<<i)))
			{
				int Offset = (VertexAttrib) & 0xFFFFFF;
				int nComp = (VertexAttrib >> 24) & 0xF;
				int Type = (VertexAttrib >> 28) & 0xF;

				Type = TranslateDataType((FRenderDriverDataType)Type);
				Offset += pGeometry->GetVertexBuffer()->m_ByteOffset;

				glEnableVertexAttribArray(i);
				glVertexAttribPointer(i, nComp, Type, GL_FALSE, pGeometry->m_Stride, (void*)Offset);
			}
			else
				glDisableVertexAttribArray(i);
		}
	}
	// Textures
	for (int i = 0; i < F_RENDER_MAX_TEXTUREBINDINGS; i++)
	{
		if (m_CachedState.m_pTextures[i] != pAttrib->m_pTextures[i] || bForce)
		{
			FTexture* pTexture = m_CachedState.m_pTextures[i] = pAttrib->m_pTextures[i];

			glActiveTexture(GL_TEXTURE0 + i);

			if (pTexture)
			{
				RefreshTexture(pTexture);

				if (pTexture->m_pResource)
					glBindTexture(GL_TEXTURE_2D, static_cast<FRenderGL_Texture*>(pTexture->m_pResource)->m_hTextureGL);
				else
					glBindTexture(GL_TEXTURE_2D, 0);
			}
			else
				glBindTexture(GL_TEXTURE_2D, 0);
		}
	}

	F_RENDER_CHECKERRORS;
}

// ----------------------------------------------------------------
// Function:	SetViewport
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::SetViewport(const ivec2& Position, const ivec2& Dimensions)
{
	int RenderTargetHeight = m_pRenderTarget ? m_RenderTargetHeight : m_BackbufferHeight;

	//glViewport(Position.x, Position.y, Dimensions.x, Dimensions.y);
	glViewport(Position.x, RenderTargetHeight-Position.y-Dimensions.y, Dimensions.x, Dimensions.y);

	m_ViewportPos = Position;
	m_ViewportDim = Dimensions;
}

// ----------------------------------------------------------------
// Function:	Command_SetRenderTarget
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::Command_SetRenderTarget(FRenderCommand_Target* pCmd)
{
	FRenderTarget* pRenderTarget = pCmd->m_pTarget;

	m_pRenderTarget = pRenderTarget;

	if (pRenderTarget)
	{
		RefreshRenderTarget(pRenderTarget);

		FRenderGL_FBO* pFBO = static_cast<FRenderGL_FBO*>(pRenderTarget->m_pResource);
		pFBO->Bind(pCmd->m_ColorAttachmentMipLevel);

		const uint DrawBuffersConstants[] =
		{
			GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1,
			GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3,
			GL_COLOR_ATTACHMENT4, GL_COLOR_ATTACHMENT5,
			GL_COLOR_ATTACHMENT6, GL_COLOR_ATTACHMENT7
		};

		int nColorAttachments = pRenderTarget->GetNumColorAttachments();
		if (nColorAttachments > 0)
		{
			glDrawBuffers(nColorAttachments, DrawBuffersConstants);
			glReadBuffer(GL_COLOR_ATTACHMENT0);
		}
		else
		{
			glDrawBuffer(GL_NONE);
			glReadBuffer(GL_NONE);
		}

		m_RenderTargetHeight = pRenderTarget->GetHeight() >> pCmd->m_ColorAttachmentMipLevel;
	}
	else
	{
		// Set backbuffer
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		glDrawBuffer(GL_BACK);
		glReadBuffer(GL_BACK);
	}

  	F_RENDER_CHECKERRORS;
}

#ifndef F_CONFIG_RELEASE
// ----------------------------------------------------------------
// Function:	F_RENDER_CheckErrors
// Description: N/A
// ----------------------------------------------------------------
void F_RENDER_CheckErrors(const char* pFile, int Line)
{
#ifndef F_CONFIG_RELEASE
	int Error;

	while ((Error = glGetError()) != GL_NO_ERROR)
	{
		FTraceMessage("[OpenGLDrv] %s (%i) : OpenGL error ", pFile, Line);

		switch (Error)
		{
			case GL_INVALID_ENUM:					FTraceMessage("'GL_INVALID_ENUM'"); break;
			case GL_INVALID_VALUE:					FTraceMessage("'GL_INVALID_VALUE'"); break;
			case GL_INVALID_OPERATION:				FTraceMessage("'GL_INVALID_OPERATION'"); break;
			case GL_OUT_OF_MEMORY:					FTraceMessage("'GL_OUT_OF_MEMORY'"); break;
			case GL_INVALID_FRAMEBUFFER_OPERATION:	FTraceMessage("'GL_INVALID_FRAMEBUFFER_OPERATION'"); break;
			default:								FTraceMessage("UNKNOWN ERROR (FIXME)"); break;
		};

		FTraceMessage(" catched\n");
		F_BREAKPOINT;
	}
#endif
}
#endif

// ----------------------------------------------------------------
// Function:	TranslateUsage
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateUsage(FRenderDriverUsage VBType)
{
	switch (VBType)
	{
		case F_RENDER_USAGE_STATIC:		return GL_STATIC_DRAW;
		case F_RENDER_USAGE_DYNAMIC:	return GL_DYNAMIC_DRAW;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateDataType
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateDataType(FRenderDriverDataType DataType)
{
	switch (DataType)
	{
		case F_RENDER_DATATYPE_INT8:	return GL_BYTE;
		case F_RENDER_DATATYPE_INT16:	return GL_SHORT;
		case F_RENDER_DATATYPE_INT32:	return GL_INT;
		case F_RENDER_DATATYPE_UINT8:	return GL_UNSIGNED_BYTE;
		case F_RENDER_DATATYPE_UINT16:	return GL_UNSIGNED_SHORT;
		case F_RENDER_DATATYPE_UINT32:	return GL_UNSIGNED_INT;
		case F_RENDER_DATATYPE_FLOAT32:	return GL_FLOAT;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateClearFlags
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateClearFlags(int ClearFlags)
{
	int glClearFlags = 0;

	if (ClearFlags & F_RENDER_CLEARFLAG_COLOR)
		glClearFlags |= GL_COLOR_BUFFER_BIT;
	if (ClearFlags & F_RENDER_CLEARFLAG_DEPTH)
		glClearFlags |= GL_DEPTH_BUFFER_BIT;
	if (ClearFlags & F_RENDER_CLEARFLAG_STENCIL)
		glClearFlags |= GL_STENCIL_BUFFER_BIT;

	return glClearFlags;
}

// ----------------------------------------------------------------
// Function:	TranslateStencilOp
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateStencilOp(FRenderDriverStencilOp StencilOp)
{
	switch (StencilOp)
	{
		case F_RENDER_STENCILOP_ZERO:		return GL_ZERO;
		case F_RENDER_STENCILOP_KEEP:		return GL_KEEP;
		case F_RENDER_STENCILOP_REPLACE:	return GL_REPLACE;
		case F_RENDER_STENCILOP_INCR:		return GL_INCR;
		case F_RENDER_STENCILOP_DECR:		return GL_DECR;
		case F_RENDER_STENCILOP_INCR_WRAP:	return GL_INCR_WRAP;
		case F_RENDER_STENCILOP_DECR_WRAP:	return GL_DECR_WRAP;
		case F_RENDER_STENCILOP_INVERT:		return GL_INVERT;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateStencilTest
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateStencilTest(FRenderTest StencilTest)
{
	switch (StencilTest)
	{
		case F_RENDER_TEST_LESS:			return GL_LESS;
		case F_RENDER_TEST_LESS_EQUAL:		return GL_LEQUAL;
		case F_RENDER_TEST_EQUAL:			return GL_EQUAL;
		case F_RENDER_TEST_NOT_EQUAL:		return GL_NOTEQUAL;
		case F_RENDER_TEST_GREATER:			return GL_GREATER;
		case F_RENDER_TEST_GREATER_EQUAL:	return GL_GEQUAL;
		case F_RENDER_TEST_ALWAYS:			return GL_ALWAYS;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateTexFormat
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateTexFormat(FRenderTextureFormat FmtColor)
{
	switch (FmtColor)
	{
		case F_RENDER_TEXTURE_FMT_R8:		return GL_R8;
		case F_RENDER_TEXTURE_FMT_RGB8:		return GL_RGB8;
		case F_RENDER_TEXTURE_FMT_RGBA8:	return GL_RGBA8;
		case F_RENDER_TEXTURE_FMT_RGB10_A2:	return GL_RGB10_A2;
		case F_RENDER_TEXTURE_FMT_SRGB8:	return GL_SRGB8;
		case F_RENDER_TEXTURE_FMT_SRGB8_A8:	return GL_SRGB8_ALPHA8;
		case F_RENDER_TEXTURE_FMT_R16F:		return GL_R16F;
		case F_RENDER_TEXTURE_FMT_R32F:		return GL_R32F;
		case F_RENDER_TEXTURE_FMT_RGBA16F:	return GL_RGBA16F;
		case F_RENDER_TEXTURE_FMT_RGBA32F:	return GL_RGBA32F;

		case F_RENDER_TEXTURE_FMT_Z16:		return GL_DEPTH_COMPONENT16;
		case F_RENDER_TEXTURE_FMT_Z24:		return GL_DEPTH_COMPONENT24;
		case F_RENDER_TEXTURE_FMT_Z32:		return GL_DEPTH_COMPONENT32;
		case F_RENDER_TEXTURE_FMT_Z24_S8:	return GL_DEPTH24_STENCIL8;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateTexClamp
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateTexClamp(FRenderTextureClamp TexClamp)
{
	switch (TexClamp)
	{
		case F_RENDER_TEXTURE_CLAMP_NONE:	return GL_REPEAT;
		case F_RENDER_TEXTURE_CLAMP_EDGE:	return GL_CLAMP_TO_EDGE;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateTexture
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateTexture(FRenderTextureType Tex)
{
	switch (Tex)
	{
		case F_RENDER_TEXTURE_2D:		return GL_TEXTURE_2D;
		case F_RENDER_TEXTURE_3D:		return GL_TEXTURE_3D;
		case F_RENDER_TEXTURE_CUBEMAP:	return GL_TEXTURE_CUBE_MAP;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslatePrimitive
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslatePrimitive(FRenderPrimitive Prim)
{
	switch (Prim)
	{
		case F_RENDER_PRIMITIVE_LINE_LIST:		return GL_LINES;
		case F_RENDER_PRIMITIVE_POINT_LIST:		return GL_POINTS;
		case F_RENDER_PRIMITIVE_TRIANGLE_LIST:	return GL_TRIANGLES;
		case F_RENDER_PRIMITIVE_TRIANGLE_STRIP:	return GL_TRIANGLE_STRIP;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateBufferType
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::TranslateBufferType(FRenderBufferType Type)
{
	switch (Type)
	{
		case F_RENDER_BUFFER_INDEX:		return GL_ELEMENT_ARRAY_BUFFER;
		case F_RENDER_BUFFER_VERTEX:	return GL_ARRAY_BUFFER;
		case F_RENDER_BUFFER_CONSTANT:	return GL_UNIFORM_BUFFER;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	OnContextResize
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::OnContextResize(const ivec2& Size)
{
	if (Size.x > 0 && Size.y > 0)
	{
		m_BackbufferWidth = Size.x;
		m_BackbufferHeight = Size.y;

		FSystemMessage Msg(F_SYSTEM_MSG_DISPLAYCHANGE, m_BackbufferWidth, m_BackbufferHeight);
		m_pSystem->BroadcastMessage(Msg);
	}
}

// ----------------------------------------------------------------
// Function:	OnContextDestroy
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::OnContextDestroy()
{
	m_pSystem->BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
}

// ----------------------------------------------------------------
// Function:	RefreshBuffer
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::RefreshBuffer(FRenderBuffer* pBuffer)
{
	void* pLocalData = FAtomicExchange(pBuffer->m_PendingUpdate.m_pLocalData, nullptr);

	if (!pBuffer->m_pReferenceBuffer && !pBuffer->m_pResource)
	{
		pBuffer->m_pResource = FNew FRenderGL_Buffer(pBuffer, pLocalData);
	}
	else if (pLocalData)
	{
		int RealByteOffset = pBuffer->m_ByteOffset;;

		if (pBuffer->m_pReferenceBuffer)
		{
			RefreshBuffer(pBuffer->m_pReferenceBuffer);
			RealByteOffset += pBuffer->m_pReferenceBuffer->m_ByteOffset;
		}

		FRenderGL_Buffer* pBufferGL = FRenderGL_Buffer::Get(pBuffer);
		pBufferGL->Update(pLocalData, RealByteOffset + pBuffer->m_PendingUpdate.m_ByteOffset, pBuffer->m_PendingUpdate.m_ByteWidth);
	}

	if (pLocalData && (pBuffer->m_PendingUpdate.m_bNeedFree))
		FDelete [] pLocalData;
}

// ----------------------------------------------------------------
// Function:	RefreshTexture
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::RefreshTexture(FTexture* pTexture)
{
	void* pData = FAtomicExchange(pTexture->m_pLocalData, nullptr);

	if ((pData || !pTexture->m_pResource) && pTexture->m_Width > 0 && pTexture->m_Height > 0)
	{
		FDelete pTexture->m_pResource;
		pTexture->m_pResource = FNew FRenderGL_Texture(pTexture, pData);
		FDelete [] pData;
	}
}

// ----------------------------------------------------------------
// Function:	RefreshRenderTarget
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::RefreshRenderTarget(FRenderTarget* pRenderTarget)
{
	if (!pRenderTarget->m_pResource)
	{
		if (pRenderTarget->m_DepthAttachment)
			RefreshTexture(pRenderTarget->m_DepthAttachment);

		for (int i = pRenderTarget->GetNumColorAttachments(); i--;)
			RefreshTexture(pRenderTarget->m_ColorAttachments[i]);

		pRenderTarget->m_pResource = FNew FRenderGL_FBO(pRenderTarget);
	}
}

// ----------------------------------------------------------------
// Function:	AddToDeleteQueue
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::AddToDeleteQueue(FRenderBackendResource* pResource)
{
	F_ASSERT2(this != nullptr, "Please free resources before destroying the render driver");

	// FIXME: Needs lock
	m_DeleteQueue.PushBack(pResource);
}

// ----------------------------------------------------------------
// Function:	ProcessDeleteQueue
// Description: N/A
// ----------------------------------------------------------------
void FRenderDriver_OpenGL::ProcessDeleteQueue()
{
	// FIXME: Needs lock
	for (int i = m_DeleteQueue.GetLength(); i--;)
		FDelete m_DeleteQueue[i];

	m_DeleteQueue.Clear();
}

// ----------------------------------------------------------------
// Function:	GetFeature
// Description: N/A
// ----------------------------------------------------------------
int FRenderDriver_OpenGL::GetFeature(FRenderFeature Cap)
{
	switch (Cap)
	{
#if defined RS_OPENGL_ES2
		case F_RENDER_FEATURE_PROGRAM_GEOMETRY:
		case F_RENDER_FEATURE_PROGRAM_TESSELLATION:
			return 0;
#else
		case F_RENDER_FEATURE_PROGRAM_GEOMETRY:
			return GLEW_ARB_geometry_shader4;
		case F_RENDER_FEATURE_PROGRAM_TESSELLATION:
			return GLEW_ARB_tessellation_shader;
#endif
		case F_RENDER_FEATURE_ALIGNMENT_INDEXBUFFER:
			return 32;
		case F_RENDER_FEATURE_ALIGNMENT_VERTEXBUFFER:
			return 32;
		case F_RENDER_FEATURE_ALIGNMENT_CONSTANTBUFFER:
			return m_UniformBufferAlignment;
		case F_RENDER_FEATURE_HARDWARE_PCF:
			return m_Vendor == F_RENDER_VENDOR_NVIDIA;
		default:
			F_BREAKPOINT;
	}

	return 0;
}
