// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: renderdrv_opengl.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#if defined F_PLATFORM_IPHONE
#	define RD_OPENGL_ES2 // OpenGL ES 2.0
#endif

#include <cstdlib>

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>

#include <framework/render/renderdrv.h>
#include <framework/render/image.h>

#include "renderdrv_opengl_shadercontext.h"

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderDriver_OpenGL
// Description: OpenGL implementation
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderDriver_OpenGL : public FRenderDriver
{
	F_CLASS_DECLARE(FRenderDriver_OpenGL, FRenderDriver);

public:
	FRenderDriver_OpenGL();
	~FRenderDriver_OpenGL();

	virtual bool Open(int Width, int Height, int Flags, const char* pName);
	virtual void Close();

	virtual void LoadPrograms(const FString& Path);
	virtual void ReloadPrograms();

	virtual void SetViewport(const ivec2& Position, const ivec2& Dimensions);
	virtual void SetRenderTarget(FRenderTarget*, FRenderTargetInfo*);
	virtual void SetColorClear(const vec4& ClearColor);
	virtual void SetStencilClear(int Value);

	virtual void Clear(int ClearFlags);
	virtual void Render(const FRenderGeometry*, const FRenderAttrib*);

	virtual void Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags);
	virtual void PageFlip();

	virtual bool IsResponding() const { return m_bAlive; }
	virtual int GetCapability(ERenderDriverCapability);
	virtual ivec2 GetBackbufferDimensions() const { return ivec2(m_BackbufferWidth, m_BackbufferHeight); }
	virtual ERenderDriverVendor GetVendor() const { return m_Vendor; };
	virtual const FRenderDriverInfo& GetInfo() const { return m_Stat; }

	void OnContextResize(const ivec2& Size);
	void OnContextDestroy();

	void AddToDeleteQueue(FRenderResource*);
	void ProcessDeleteQueue();

	static FRenderDriver_OpenGL* GetInstance();
	static int TranslateUsage(ERenderDriverUsage);
	static int TranslateDataType(ERenderDriverDataType);
	static int TranslateClearFlags(int);
	static int TranslateStencilOp(ERenderDriverStencilOp);
	static int TranslateStencilTest(ERenderDriverTest);
	static int TranslateTexFormat(ERenderDriverTexFormat);
	static int TranslateTexClamp(ERenderDriverTexClamp);
	static int TranslateTexture(ERenderDriverTexType);
	static int TranslatePrimitive(ERenderDriverPrimitive);
	static int TranslateBufferType(FRD_BufferType);

private:
	void ReplicateAttrib(const FRenderGeometry*, const FRenderAttrib*, bool bForce = false);

	void RefreshBuffer(FRenderBuffer*);
	void RefreshTexture(FTexture*);
	void RefreshRenderTarget(FRenderTarget*);

private:
	FArray<FRenderResource*> m_DeleteQueue;

	FShaderContext_OpenGL m_ShaderContext;
	FShaderContext_OpenGL::LShader* m_pLastShader;

	ERenderDriverVendor m_Vendor;
	FRenderDriverInfo m_Stat;
	FRenderAttrib m_CachedState;
	FRenderTarget* m_pRenderTarget;

	GLint m_UniformBufferAlignment;

	ivec2 m_ViewportPos;
	ivec2 m_ViewportDim;

	int32 m_BackbufferWidth;
	int32 m_BackbufferHeight;

	bool m_bAlive;

	static FRenderDriver_OpenGL* ms_pInstance;
};

F_CLASS_REGISTER_EX(FRenderDriver_OpenGL, "OpenGLDrv");

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderGL_Resource
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderGL_Resource : public FRenderResource
{
public:
	void OnDestroy()
	{
		FRenderDriver_OpenGL* pRenderGL = FRenderDriver_OpenGL::GetInstance();
		pRenderGL->AddToDeleteQueue(this);
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderGL_Buffer
// Description: Buffer resource (index, vertex, uniform buffers)
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderGL_Buffer : public FRenderGL_Resource
{
public:
	FRenderGL_Buffer(FRenderBuffer* pBuffer, const void* pBufferData)
	{
		F_ASSERT(!pBuffer->m_pSuperSet);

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
		glBufferSubData(m_TargetGL, ByteOffset, ByteWidth, 0x0);
		glBufferSubData(m_TargetGL, ByteOffset, ByteWidth, pData);
	}

	static FRenderGL_Buffer* Get(FRenderBuffer* pBuffer)
	{
		FRenderResource* pResource;

		if (pBuffer->m_pSuperSet)
			pResource = pBuffer->m_pSuperSet->m_pResource;
		else
			pResource = pBuffer->m_pResource;

		return static_cast<FRenderGL_Buffer*>(pResource);
	}

	GLuint m_TargetGL;
	GLuint m_hBufferGL;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderGL_Texture
// Description: Texture resource
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FRenderGL_Texture : public FRenderGL_Resource
{
public:
	FRenderGL_Texture(FTexture* pTexture, const void* pTextureData)
	{
		F_ASSERT(pTexture != 0x0);

		int TexFlags = pTexture->m_Flags;
		int bShadowMap = TexFlags & RD_TEXTURE_FLAG_SHADOWMAP;

		glActiveTexture(GL_TEXTURE0);
		glGenTextures(1, &m_hTextureGL);
		glBindTexture(GL_TEXTURE_2D, m_hTextureGL);

		SetGLClamp(pTexture->m_Clamp);
		SetGLFilter(pTexture->m_Filter);

		GLenum TypeGL = GetGLType(pTexture->m_Format);
		GLenum FormatGL = GetGLFormat(pTexture->m_Format);
		GLint InternalFormatGL = FRenderDriver_OpenGL::TranslateTexFormat(pTexture->m_Format);

		glTexImage2D(GL_TEXTURE_2D, 0, InternalFormatGL, pTexture->m_Width, pTexture->m_Height, 0, FormatGL, TypeGL, pTextureData);

		if (TexFlags & RD_TEXTURE_FLAG_SHADOWMAP)
		{
			F_ASSERT2(pTexture->m_Format & RD_ZFMT_BIT, "Shadow texture must have depth format");
			//glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		}

		if (pTexture->HasMipmapFilter())
			glGenerateMipmap(GL_TEXTURE_2D);
	}

	~FRenderGL_Texture()
	{
		glDeleteTextures(1, &m_hTextureGL);
	}

	void SetGLClamp(ERenderDriverTexClamp Clamp)
	{
		switch (Clamp)
		{
			case RD_TEXTURE_CLAMP_NONE:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_REPEAT);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
				break;
			case RD_TEXTURE_CLAMP_EDGE:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
				break;
			default:
				F_BREAKPOINT;
		}
	}

	void SetGLFilter(ERenderDriverTexFilter Filter)
	{
		switch (Filter)
		{
			case RD_TEXTURE_FILTER_NEAREST:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
				break;
			case RD_TEXTURE_FILTER_BILINEAR:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				break;
			case RD_TEXTURE_FILTER_BILINEAR_MIPMAP:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				break;
			default:
				F_BREAKPOINT;
		}
	}

	int GetGLType(ERenderDriverTexFormat Fmt)
	{
		switch (Fmt)
		{
			case RD_FMT_R16F:
			case RD_FMT_R32F:
				return GL_FLOAT;

			case RD_ZFMT_Z24_S8:
				return GL_UNSIGNED_INT_24_8;

			default:
				return GL_UNSIGNED_BYTE;
		}
	}

	int GetGLFormat(ERenderDriverTexFormat Fmt)
	{
		switch (Fmt)
		{
			case RD_FMT_R8:
			case RD_FMT_R16F:
			case RD_FMT_R32F:
				return GL_RED;

			case RD_FMT_RGB8:
			case RD_FMT_SRGB8:
				return GL_RGB;

			case RD_FMT_RGBA8:
			case RD_FMT_RGB10_A2:
			case RD_FMT_RGBA16F:
			case RD_FMT_RGBA32F:
			case RD_FMT_SRGB8_A8:
				return GL_RGBA;

			case RD_ZFMT_Z16:
			case RD_ZFMT_Z24:
			case RD_ZFMT_Z32:
				return GL_DEPTH_COMPONENT;

			case RD_ZFMT_Z24_S8:
				return GL_DEPTH_STENCIL;
		}

		F_BREAKPOINT;
		return 0;
	}

	GLuint m_hTextureGL;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FRenderGL_FBO
// Description: Framebuffer object resource
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
			if (pTexture->m_Format == RD_ZFMT_Z24_S8)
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

	void Bind(FRenderTargetInfo* pInfo)
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_hFramebufferGL);

		// Reattach textures with correct mip level
		int nColorAttachments = m_pRenderTarget->GetNumColorAttachments();

		for (int i = 0; i < nColorAttachments; i++)
		{
			FTexture* pTexture = m_pRenderTarget->GetColorAttachment(i);
			FRenderGL_Texture* pTextureGL = (FRenderGL_Texture*)pTexture->m_pResource;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0+i, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, pInfo ? pInfo->m_ColorAttachmentMipLevel[i] : 0);
		}
	}

	void CheckStatus()
	{
		RD_CHECKERRORS;
		int Status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		F_ASSERT(Status == GL_FRAMEBUFFER_COMPLETE);
	}

	GLuint m_hFramebufferGL;
	FRenderTarget* m_pRenderTarget;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextResize
// Description: GLFW callback
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static void OnContextResize(int w, int h)
{
	FRenderDriver_OpenGL* pDrv = FRenderDriver_OpenGL::GetInstance();
	pDrv->OnContextResize(ivec2(w, h));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextDestroy
// Description: GLFW callback
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static int OnContextDestroy()
{
	FRenderDriver_OpenGL* pDrv = FRenderDriver_OpenGL::GetInstance();
	pDrv->OnContextDestroy();

	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateZTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateZTest(int ZTest)
{
	switch (ZTest)
	{
		case RD_TEST_LESS:
			glDepthFunc(GL_LESS);
			break;
		case RD_TEST_LESS_EQUAL:
			glDepthFunc(GL_LEQUAL);
			break;
		case RD_TEST_EQUAL:
			glDepthFunc(GL_EQUAL);
			break;
		case RD_TEST_NOT_EQUAL:
			glDepthFunc(GL_NOTEQUAL);
			break;
		case RD_TEST_GREATER:
			glDepthFunc(GL_GREATER);
			break;
		case RD_TEST_GREATER_EQUAL:
			glDepthFunc(GL_GEQUAL);
			break;
		case RD_TEST_ALWAYS:
			glDepthFunc(GL_ALWAYS);
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateCullMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateCullMode(int CullMode)
{
	switch (CullMode)
	{
		case RD_CULL_NEVER:
			glDisable(GL_CULL_FACE);
			break;
		case RD_CULL_BACKFACE:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
			break;
		case RD_CULL_FRONTFACE:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_FRONT);
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateBlendMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateBlendMode(int BlendMode)
{
	switch (BlendMode)
	{
		case RD_BLENDMODE_REPLACE:
			glDisable(GL_BLEND);
			break;
		case RD_BLENDMODE_ADD:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE);
			break;
		case RD_BLENDMODE_SCREEN:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
			break;
		case RD_BLENDMODE_MODULATE:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ZERO, GL_SRC_COLOR);
			break;
		case RD_BLENDMODE_ALPHAADD:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
			break;
		case RD_BLENDMODE_ALPHABLEND:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			break;
		case RD_BLENDMODE_ALPHABLEND_PREMULT:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
			break;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateRasterMode
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
F_FORCEINLINE static void ReplicateRasterMode(int RasterMode)
{
	switch (RasterMode)
	{
		case RD_RASTERMODE_WIRE:
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			break;
		case RD_RASTERMODE_FILL:
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			break;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

FRenderDriver_OpenGL* FRenderDriver_OpenGL::ms_pInstance = 0x0;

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FRenderDriver_OpenGL
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderDriver_OpenGL::FRenderDriver_OpenGL()
{
	m_Stat.Reset();

	m_bAlive = false;
	m_pLastShader = 0x0;
	ms_pInstance = this;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FRenderDriver_OpenGL
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderDriver_OpenGL::~FRenderDriver_OpenGL()
{
	Close();

	ms_pInstance = 0x0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Open
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FRenderDriver_OpenGL::Open(int Width, int Height, int Flags, const char* pName)
{
#ifdef F_CONF_RELEASE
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

	if (Flags & RD_FLAG_MSAA_X1)
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 1);
	else if (Flags & RD_FLAG_MSAA_X2)
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 2);
	else if (Flags & RD_FLAG_MSAA_X4)
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 4);
	else
		glfwOpenWindowHint(GLFW_FSAA_SAMPLES, 0);

	if (!glfwOpenWindow(Width, Height, 8, 8, 8, 8, 16, 8, (Flags & RD_FLAG_FULLSCREEN) ? GLFW_FULLSCREEN : GLFW_WINDOW))
	{
		FTraceMessage("[OpenGLDrv] Context creation failed\n");
		return false;
	}

	m_BackbufferWidth = Width;
	m_BackbufferHeight = Height;
	m_bAlive = true;
	m_pRenderTarget = 0x0;

	glfwSetWindowTitle(pName);
	glfwSetWindowSizeCallback(::OnContextResize);
	glfwSetWindowCloseCallback(::OnContextDestroy);

	if (glewInit() != GLEW_OK)
	{
		FTraceMessage("[OpenGLDrv] GLEW initialization failed\n");
		return false;
	}

	RD_CHECKERRORS;

	// Check vendor
	const char* pVendorString = (const char*)glGetString(GL_VENDOR);

	if (FCStringFind(pVendorString, "NVIDIA") != -1)
		m_Vendor = RD_VENDOR_NVIDIA;
	else if (FCStringFind(pVendorString, "Intel") != -1)
		m_Vendor = RD_VENDOR_INTEL;
	else if (FCStringFind(pVendorString, "ATI") != -1)
		m_Vendor = RD_VENDOR_ATI;
	else
		m_Vendor = RD_VENDOR_UNKNOWN;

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
	ReplicateAttrib(0x0, &m_CachedState, true);
	SetViewport(ivec2(0, 0), ivec2(Width, Height));

	// Get capabilities
	glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &m_UniformBufferAlignment);

	// Enable debug output
	if (bDebugContext && GLEW_ARB_debug_output)
	{
		glDebugMessageCallbackARB(GL_DebugMessage, 0x0);
		glDebugMessageControlARB(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_LOW_ARB, 0, 0x0, GL_TRUE);
	}

	// Check errros
	RD_CHECKERRORS;

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Close
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::Close()
{
	ProcessDeleteQueue();

	m_ShaderContext.UnloadShaders();

	glfwCloseWindow();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PageFlip
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::PageFlip()
{
	F_SCOPE(FRenderDriver_OpenGL::PageFlip);

	RD_CHECKERRORS;

	glfwSwapBuffers();

	m_Stat.Reset();

	ProcessDeleteQueue();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	LoadPrograms
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::LoadPrograms(const FString& Path)
{
	m_ShaderContext.LoadShaders(Path);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReloadPrograms
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::ReloadPrograms()
{
	m_ShaderContext.ReloadShaders();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetInstance
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FRenderDriver_OpenGL* FRenderDriver_OpenGL::GetInstance()
{
	return ms_pInstance;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetColorClear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::SetColorClear(const vec4& ClearColor)
{
	glClearColor(ClearColor[0], ClearColor[1], ClearColor[2], ClearColor[3]);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetStencilClear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::SetStencilClear(int Value)
{
	glClearStencil(Value);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Clear
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::Clear(int ClearFlags)
{
	int glClearFlags = TranslateClearFlags(ClearFlags);

	bool bScissorSet = m_CachedState.m_ClipRect != 0;
	bool bSetDepthMask = (ClearFlags & RD_CLEARFLAG_DEPTH) && !m_CachedState.m_bWriteZ;
	bool bSetColorMask = (ClearFlags & RD_CLEARFLAG_COLOR) && !m_CachedState.m_bWriteColor;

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Render
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::Submit(const FRenderCommand* const* ppCommands, int nCommands, int Flags)
{
	uint64 Viewport = 0;	

	for (int i = 0; i < nCommands; i++)
	{
		F_ASSERT(ppCommands[i]);
	}


	if (!(Flags & RD_SUBMIT_FLAG_NOSORT))
		qsort((void*)ppCommands, nCommands, sizeof(FRenderCommand*), Compare);

	for (int i = 0; i < nCommands; i++)
	{
		const FRenderCommand* pCommand = *ppCommands++;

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
		case RD_COMMAND_CHAIN:
			{
				FRenderCommand_Chain* pCommandData = (FRenderCommand_Chain*)pCommand;
				Submit(pCommandData->m_ppCommands, pCommandData->m_nCommands, RD_SUBMIT_FLAG_NOSORT);
				break;
			}
		case RD_COMMAND_CLEAR:
			{
				FRenderCommand_Clear* pCommandData = (FRenderCommand_Clear*)pCommand;
				uint8 ClearFlags = pCommandData->m_ClearFlags;
				if (ClearFlags & RD_CLEARFLAG_COLOR)
					glClearColor(pCommandData->m_Color.GetRf(), pCommandData->m_Color.GetGf(), pCommandData->m_Color.GetBf(), pCommandData->m_Color.GetAf());
				if (ClearFlags & RD_CLEARFLAG_DEPTH)
					glClearDepth(pCommandData->m_Depth);
				if (ClearFlags & RD_CLEARFLAG_STENCIL)
					glClearStencil(pCommandData->m_Stencil);
				Clear(ClearFlags);
				break;
			}
		case RD_COMMAND_TARGET:
			{
				FRenderCommand_Target* pCommandData = (FRenderCommand_Target*)pCommand;
				SetRenderTarget(pCommandData->m_pTarget, 0x0);
				break;
			}
		case RD_COMMAND_GEOMETRY:
			{
				FRenderCommand_Geometry* pCommandData = (FRenderCommand_Geometry*)pCommand;
				Render(pCommandData->m_pGeometry, pCommandData->m_pAttrib);
				break;
			}
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Render
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::Render(const FRenderGeometry* pGeometry, const FRenderAttrib* pAttrib)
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
		m_Stat.m_nBatches++;
		if (pGeometry->m_Primitive == RD_PRIMITIVE_TRIANGLE_LIST)
			m_Stat.m_nTriangles += pGeometry->m_nCount / 3;
		else if (pGeometry->m_Primitive == RD_PRIMITIVE_TRIANGLE_STRIP)
			m_Stat.m_nTriangles += pGeometry->m_nCount - 2;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ReplicateAttrib
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::ReplicateAttrib(const FRenderGeometry* pGeometry, const FRenderAttrib* pAttrib, bool bForce)
{
	FShaderContext_OpenGL::LShader* pShader = m_pLastShader;

	bool bNewShader = false;

	// Shader
	if (pShader == 0x0 || m_CachedState.m_Program != pAttrib->m_Program || m_CachedState.m_ProgramVariation != pAttrib->m_ProgramVariation)
	{
		m_CachedState.m_Program = pAttrib->m_Program;
		m_CachedState.m_ProgramVariation = pAttrib->m_ProgramVariation;

		pShader = m_ShaderContext.GetShader(pAttrib->m_Program, pAttrib->m_ProgramVariation);
		m_pLastShader = pShader;
		bNewShader = true;

#ifdef F_CONF_DEBUG
		if (!bForce && !pShader)
		{
			FTraceMessage("[OpenGLDrv] Shader '%s' not found\n", pAttrib->m_pShaderName);
			F_BREAKPOINT;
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
	if (m_CachedState.m_ClipRect != pAttrib->m_ClipRect || bForce)
	{
		m_CachedState.m_ClipRect = pAttrib->m_ClipRect;
		if (m_CachedState.m_ClipRect)
		{
			int MinX = (m_CachedState.m_ClipRect      ) & 0xFFF;
			int MinY = (m_CachedState.m_ClipRect >> 12) & 0xFFF;
			int MaxX = (m_CachedState.m_ClipRect >> 24) & 0xFFF;
			int MaxY = (m_CachedState.m_ClipRect >> 36) & 0xFFF;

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

			Test = TranslateStencilTest(ERenderDriverTest(Test));

			glStencilFuncSeparate(GL_BACK, Test, Ref, Mask);
		}
		// Stencil test front
		if (m_CachedState.m_StencilTestFront != pAttrib->m_StencilTestFront || bForce)
		{
			m_CachedState.m_StencilTestFront = pAttrib->m_StencilTestFront;

			int Test = (m_CachedState.m_StencilTestFront) & 0x0F;
			int Ref = (m_CachedState.m_StencilTestFront >> 4) & 0xFF;
			int Mask = (m_CachedState.m_StencilTestFront >> 12) & 0xFF;

			Test = TranslateStencilTest(ERenderDriverTest(Test));

			glStencilFuncSeparate(GL_FRONT, Test, Ref, Mask);
		}
		// Stencil operation back
		if (m_CachedState.m_StencilOpBack != pAttrib->m_StencilOpBack || bForce)
		{
			m_CachedState.m_StencilOpBack = pAttrib->m_StencilOpBack;

			int StencilFail	= (m_CachedState.m_StencilOpBack) & 0xF;
			int ZFail = (m_CachedState.m_StencilOpBack >> 4)  & 0xF;
			int ZPass = (m_CachedState.m_StencilOpBack >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(ERenderDriverStencilOp(StencilFail));
			ZFail = TranslateStencilOp(ERenderDriverStencilOp(ZFail));
			ZPass = TranslateStencilOp(ERenderDriverStencilOp(ZPass));

			glStencilOpSeparate(GL_BACK, StencilFail, ZFail, ZPass);
		}
		// Stencil operation front
		if (m_CachedState.m_StencilOpFront != pAttrib->m_StencilOpFront || bForce)
		{
			m_CachedState.m_StencilOpFront = pAttrib->m_StencilOpFront;

			int StencilFail	= (m_CachedState.m_StencilOpFront) & 0xF;
			int ZFail = (m_CachedState.m_StencilOpFront >> 4)  & 0xF;
			int ZPass = (m_CachedState.m_StencilOpFront >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(ERenderDriverStencilOp(StencilFail));
			ZFail = TranslateStencilOp(ERenderDriverStencilOp(ZFail));
			ZPass = TranslateStencilOp(ERenderDriverStencilOp(ZPass));

			glStencilOpSeparate(GL_FRONT, StencilFail, ZFail, ZPass);
		}
	}
	// Shader
	if (pShader)
	{
		if (bNewShader)
			glUseProgram(pShader->m_hProgram);

		for (int i = 0; i < RD_MAX_CONSTANTBINDINGS; i++)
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
		uint32 VertexAttribBitMask = pAttrib->m_VertexAttribBitMask;

		for (int i = 0; i < RD_MAX_VATTRIB; i++)
		{
			uint32 VertexAttrib = pGeometry->m_VertexAttribs[i];

			if (VertexAttrib > 0 && (VertexAttribBitMask & (1<<i)))
			{
				int Offset = (VertexAttrib) & 0xFFFFFF;
				int nComp = (VertexAttrib >> 24) & 0xF;
				int Type = (VertexAttrib >> 28) & 0xF;

				Type = TranslateDataType((ERenderDriverDataType)Type);
				Offset += pGeometry->GetVertexBuffer()->m_ByteOffset;

				glEnableVertexAttribArray(i);
				glVertexAttribPointer(i, nComp, Type, GL_FALSE, pGeometry->m_Stride, (void*)Offset);
			}
			else
				glDisableVertexAttribArray(i);
		}
	}
	// Textures
	for (int i = 0; i < RD_MAX_TEXTUREBINDINGS; i++)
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

	RD_CHECKERRORS;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetViewport
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::SetViewport(const ivec2& Position, const ivec2& Dimensions)
{
	int RenderTargetHeight = m_pRenderTarget ? m_pRenderTarget->GetHeight() : m_BackbufferHeight;

	glViewport(Position.x, RenderTargetHeight-Position.y-Dimensions.y, Dimensions.x, Dimensions.y);

	m_ViewportPos = Position;
	m_ViewportDim = Dimensions;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::SetRenderTarget(FRenderTarget* pRenderTarget, FRenderTargetInfo* pInfo)
{
	F_SCOPE(FRenderDriver_OpenGL::SetRenderTarget);

	m_pRenderTarget = pRenderTarget;

	if (pRenderTarget)
	{
		RefreshRenderTarget(pRenderTarget);

		FRenderGL_FBO* pFBO = static_cast<FRenderGL_FBO*>(pRenderTarget->m_pResource);
		pFBO->Bind(pInfo);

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
	}
	else
	{
		// Set backbuffer
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		glDrawBuffer(GL_BACK);
		glReadBuffer(GL_BACK);
	}

	// Update viewport
	SetViewport(m_ViewportPos, m_ViewportDim);

	// ATI workaround (legacy?)
	glStencilMask(m_CachedState.m_StencilMask);

	RD_CHECKERRORS;
}

#ifndef F_CONF_RELEASE
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RD_CheckErrors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void RD_CheckErrors(const char* pFile, int Line)
{
#ifndef F_CONF_RELEASE
	int Error;

	while ((Error = glGetError()) != GL_NO_ERROR)
	{
		FTraceMessage("[OpenGLDrv] %s (%i) : OpenGL error ", pFile, Line);

		switch (Error)
		{
			case GL_INVALID_ENUM:							FTraceMessage("'GL_INVALID_ENUM'"); break;
			case GL_INVALID_VALUE:							FTraceMessage("'GL_INVALID_VALUE'"); break;
			case GL_INVALID_OPERATION:						FTraceMessage("'GL_INVALID_OPERATION'"); break;
			case GL_OUT_OF_MEMORY:							FTraceMessage("'GL_OUT_OF_MEMORY'"); break;
			case GL_INVALID_FRAMEBUFFER_OPERATION:			FTraceMessage("'GL_INVALID_FRAMEBUFFER_OPERATION'"); break;
			default:										FTraceMessage("UNKNOWN ERROR (FIXME)"); break;
		};

		FTraceMessage(" catched\n");
		F_BREAKPOINT;
	}
#endif
}
#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateUsage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateUsage(ERenderDriverUsage VBType)
{
	switch (VBType)
	{
		case RD_USAGE_STATIC: return GL_STATIC_DRAW;
		case RD_USAGE_DYNAMIC: return GL_DYNAMIC_DRAW;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateDataType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateDataType(ERenderDriverDataType DataType)
{
	switch (DataType)
	{
		case RD_DATATYPE_INT8:		return GL_BYTE;
		case RD_DATATYPE_INT16:		return GL_SHORT;
		case RD_DATATYPE_INT32:		return GL_INT;
		case RD_DATATYPE_UINT8:		return GL_UNSIGNED_BYTE;
		case RD_DATATYPE_UINT16:	return GL_UNSIGNED_SHORT;
		case RD_DATATYPE_UINT32:	return GL_UNSIGNED_INT;
		case RD_DATATYPE_FLOAT32:	return GL_FLOAT;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateClearFlags
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateClearFlags(int ClearFlags)
{
	int glClearFlags = 0;

	if (ClearFlags & RD_CLEARFLAG_COLOR)
		glClearFlags |= GL_COLOR_BUFFER_BIT;
	if (ClearFlags & RD_CLEARFLAG_DEPTH)
		glClearFlags |= GL_DEPTH_BUFFER_BIT;
	if (ClearFlags & RD_CLEARFLAG_STENCIL)
		glClearFlags |= GL_STENCIL_BUFFER_BIT;

	return glClearFlags;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateStencilOp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateStencilOp(ERenderDriverStencilOp StencilOp)
{
	switch (StencilOp)
	{
		case RD_STENCILOP_ZERO:			return GL_ZERO;
		case RD_STENCILOP_KEEP:			return GL_KEEP;
		case RD_STENCILOP_REPLACE:		return GL_REPLACE;
		case RD_STENCILOP_INCR:			return GL_INCR;
		case RD_STENCILOP_DECR:			return GL_DECR;
		case RD_STENCILOP_INCR_WRAP:	return GL_INCR_WRAP;
		case RD_STENCILOP_DECR_WRAP:	return GL_DECR_WRAP;
		case RD_STENCILOP_INVERT:		return GL_INVERT;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateStencilTest
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateStencilTest(ERenderDriverTest StencilTest)
{
	switch (StencilTest)
	{
		case RD_TEST_LESS:			return GL_LESS;
		case RD_TEST_LESS_EQUAL:	return GL_LEQUAL;
		case RD_TEST_EQUAL:			return GL_EQUAL;
		case RD_TEST_NOT_EQUAL:		return GL_NOTEQUAL;
		case RD_TEST_GREATER:		return GL_GREATER;
		case RD_TEST_GREATER_EQUAL:	return GL_GEQUAL;
		case RD_TEST_ALWAYS:		return GL_ALWAYS;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateTexFormat
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateTexFormat(ERenderDriverTexFormat FmtColor)
{
	switch (FmtColor)
	{
		case RD_FMT_R8:				return GL_R8;
		case RD_FMT_RGB8:			return GL_RGB8;
		case RD_FMT_RGBA8:			return GL_RGBA8;
		case RD_FMT_RGB10_A2:		return GL_RGB10_A2;
		case RD_FMT_SRGB8:			return GL_SRGB8;
		case RD_FMT_SRGB8_A8:		return GL_SRGB8_ALPHA8;
		case RD_FMT_R16F:			return GL_R16F;
		case RD_FMT_R32F:			return GL_R32F;
		case RD_FMT_RGBA16F:		return GL_RGBA16F;
		case RD_FMT_RGBA32F:		return GL_RGBA32F;

		case RD_ZFMT_Z16:			return GL_DEPTH_COMPONENT16;
		case RD_ZFMT_Z24:			return GL_DEPTH_COMPONENT24;
		case RD_ZFMT_Z32:			return GL_DEPTH_COMPONENT32;
		case RD_ZFMT_Z24_S8:		return GL_DEPTH24_STENCIL8;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateTexClamp
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateTexClamp(ERenderDriverTexClamp TexClamp)
{
	switch (TexClamp)
	{
		case RD_TEXTURE_CLAMP_NONE:			return GL_REPEAT;
		case RD_TEXTURE_CLAMP_EDGE:			return GL_CLAMP_TO_EDGE;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateTexture(ERenderDriverTexType Tex)
{
	switch (Tex)
	{
		case RD_TEXTURE_2D:			return GL_TEXTURE_2D;
		case RD_TEXTURE_3D:			return GL_TEXTURE_3D;
		case RD_TEXTURE_CUBEMAP:	return GL_TEXTURE_CUBE_MAP;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslatePrimitive
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslatePrimitive(ERenderDriverPrimitive Prim)
{
	switch (Prim)
	{
		case RD_PRIMITIVE_LINE_LIST:		return GL_LINES;
		case RD_PRIMITIVE_POINT_LIST:		return GL_POINTS;
		case RD_PRIMITIVE_TRIANGLE_LIST:	return GL_TRIANGLES;
		case RD_PRIMITIVE_TRIANGLE_STRIP:	return GL_TRIANGLE_STRIP;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	TranslateBufferType
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::TranslateBufferType(FRD_BufferType Type)
{
	switch (Type)
	{
		case RD_BUFFER_INDEX:		return GL_ELEMENT_ARRAY_BUFFER;
		case RD_BUFFER_VERTEX:		return GL_ARRAY_BUFFER;
		case RD_BUFFER_CONSTANT:	return GL_UNIFORM_BUFFER;
	}

	F_BREAKPOINT;
	return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextResize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::OnContextResize(const ivec2& Size)
{
	m_BackbufferWidth = Size.x;
	m_BackbufferHeight = Size.y;

	Signal_OnResize(this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnContextDestroy
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::OnContextDestroy()
{
	m_bAlive = false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RefreshBuffer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::RefreshBuffer(FRenderBuffer* pBuffer)
{
	void* pData = FAtomicExchange(pBuffer->m_BufferData.m_pSysMem, 0x0);

	if (!pBuffer->m_pSuperSet && !pBuffer->m_pResource)
	{
		pBuffer->m_pResource = FNew FRenderGL_Buffer(pBuffer, pData);
	}
	else if (pData)
	{
		int RealByteOffset = pBuffer->m_ByteOffset;;

		if (pBuffer->m_pSuperSet)
		{
			RefreshBuffer(pBuffer->m_pSuperSet);
			RealByteOffset += pBuffer->m_pSuperSet->m_ByteOffset;
		}

		FRenderGL_Buffer* pBufferGL = FRenderGL_Buffer::Get(pBuffer);
		pBufferGL->Update(pData, RealByteOffset + pBuffer->m_BufferData.m_ByteOffset, pBuffer->m_BufferData.m_ByteWidth);
	}

	if (pData && (pBuffer->m_Flags & RD_BUFFER_FLAG_FREESYSMEM))
		FDelete [] pData;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RefreshTexture
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::RefreshTexture(FTexture* pTexture)
{
	void* pData = FAtomicExchange(pTexture->m_pData, 0x0);

	if ((pData || !pTexture->m_pResource) && pTexture->m_Width > 0 && pTexture->m_Height > 0)
	{
		FDelete pTexture->m_pResource;
		pTexture->m_pResource = FNew FRenderGL_Texture(pTexture, pData);
		FDelete [] pData;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RefreshRenderTarget
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddToDeleteQueue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::AddToDeleteQueue(FRenderResource* pResource)
{
	F_ASSERT2(this != 0x0, "Please free resources before destroying the render driver");

	// FIXME: Needs lock
	m_DeleteQueue.PushBack(pResource);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ProcessDeleteQueue
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FRenderDriver_OpenGL::ProcessDeleteQueue()
{
	// FIXME: Needs lock
	for (int i = m_DeleteQueue.GetSize(); i--;)
		FDelete m_DeleteQueue[i];

	m_DeleteQueue.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetCapability
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FRenderDriver_OpenGL::GetCapability(ERenderDriverCapability Cap)
{
	switch (Cap)
	{
#if defined RS_OPENGL_ES2
		case RD_CAPABILITY_PROGRAM_GEOMETRY:
		case RD_CAPABILITY_PROGRAM_TESSELLATION:
			return 0;
#else
		case RD_CAPABILITY_PROGRAM_GEOMETRY:
			return GLEW_ARB_geometry_shader4;
		case RD_CAPABILITY_PROGRAM_TESSELLATION:
			return GLEW_ARB_tessellation_shader;
#endif
		case RD_CAPABILITY_ALIGNMENT_INDEXBUFFER:
			return 32;
		case RD_CAPABILITY_ALIGNMENT_VERTEXBUFFER:
			return 32;
		case RD_CAPABILITY_ALIGNMENT_CONSTANTBUFFER:
			return m_UniformBufferAlignment;
		default:
			F_BREAKPOINT;
	}

	return 0;
}
