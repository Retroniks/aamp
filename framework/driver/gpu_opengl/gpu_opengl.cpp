// ----------------------------------------------------------------
// File: gpu_opengl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#if defined F_PLATFORM_IPHONE
#	define F_RENDER_OPENGL_ES2 // OpenGL ES 2.0
#endif

#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include "gl_core_4_4.h"
#undef CreateWindow

#include <stdlib.h>
#include <framework/base/system/system.h>
#include <framework/app/window.h>
#include "gpu_opengl_shadercontext_impl.h"
#include "gpu_opengl.h"

// ----------------------------------------------------------------
// Class:		FOpengGL_Resource
// Description: N/A
// ----------------------------------------------------------------
class FOpengGL_Resource : public FGpuResource
{
public:
	FOpengGL_Resource(FGpuContext* pContext) : FGpuResource(pContext) { }

	void OnDestroy()
	{
		FSafeCast<FGpuContext_OpenGL>(m_pContext)->AddToDeleteQueue(this);
	}
};

// ----------------------------------------------------------------
// Class:		FOpenGL_Buffer
// Description: Buffer resource (index, vertex, uniform buffers)
// ----------------------------------------------------------------
class FOpenGL_Buffer : public FOpengGL_Resource
{
public:
	FOpenGL_Buffer(FGpuContext* pContext, FGpuBuffer* pBuffer, const void* pBufferData) : FOpengGL_Resource(pContext)
	{
		F_ASSERT(!pBuffer->m_pReferenceBuffer);

		GLenum UsageGL = FGpuContext_OpenGL::TranslateUsage(pBuffer->m_Usage);
		m_TargetGL = FGpuContext_OpenGL::TranslateBufferType(pBuffer->m_Type);

		glGenBuffers(1, &m_hBufferGL);
		glBindBuffer(m_TargetGL, m_hBufferGL);
		glBufferData(m_TargetGL, pBuffer->m_ByteWidth, pBufferData, UsageGL);
	}

	~FOpenGL_Buffer()
	{
		glDeleteBuffers(1, &m_hBufferGL);
	}

	void Update(void* pData, int ByteOffset, int ByteWidth)
	{
		glBindBuffer(m_TargetGL, m_hBufferGL);
		glBufferSubData(m_TargetGL, ByteOffset, ByteWidth, nullptr);
		glBufferSubData(m_TargetGL, ByteOffset, ByteWidth, pData);
	}

	static FOpenGL_Buffer* Get(FGpuBuffer* pBuffer)
	{
		FGpuResource* pResource;

		if (pBuffer->m_pReferenceBuffer)
			pResource = pBuffer->m_pReferenceBuffer->m_pResource;
		else
			pResource = pBuffer->m_pResource;

		return static_cast<FOpenGL_Buffer*>(pResource);
	}

	GLuint m_TargetGL;
	GLuint m_hBufferGL;
};

// ----------------------------------------------------------------
// Class:		FOpenGL_Texture
// Description: Texture resource
// ----------------------------------------------------------------
class FOpenGL_Texture : public FOpengGL_Resource
{
public:
	FOpenGL_Texture(FGpuContext* pContext, FGpuTexture* pTexture, const void* pTextureData) : FOpengGL_Resource(pContext)
	{
		F_ASSERT(pTexture != nullptr);

		glGenTextures(1, &m_hTextureGL);
		glBindTexture(GL_TEXTURE_2D, m_hTextureGL);

		SetGLClamp(pTexture->m_Wrap);
		SetGLFilter(pTexture->m_Filter);

		const int TexFlags = pTexture->m_Flags;
		const GLenum TypeGL = GetGLType(pTexture->m_Format);
		const GLenum FormatGL = GetGLFormat(pTexture->m_Format);
		const GLint InternalFormatGL = FGpuContext_OpenGL::TranslateTextureFormat(pTexture->m_Format);

		glTexImage2D(GL_TEXTURE_2D, 0, InternalFormatGL, pTexture->m_Width, pTexture->m_Height, 0, FormatGL, TypeGL, pTextureData);

		if (TexFlags & F_GPU_TEXTURE_FLAG_SHADOWMAP)
		{
			F_ASSERT2(pTexture->m_Format & F_GPU_TEXTURE_BIT_ZFMT, "Shadow texture must have depth format");
			//glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		}

		if (pTexture->HasMipmapFilter())
			glGenerateMipmap(GL_TEXTURE_2D);
	}

	~FOpenGL_Texture()
	{
		glDeleteTextures(1, &m_hTextureGL);
	}

	void SetGLClamp(FGpuTextureWrap Clamp)
	{
		switch (Clamp)
		{
			case F_GPU_TEXTURE_WRAP_REPEAT:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_REPEAT);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
				break;
			case F_GPU_TEXTURE_WRAP_CLAMP:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
				break;
			default:
				F_BREAKPOINT;
		}
	}

	void SetGLFilter(FGpuTextureFilter Filter)
	{
		switch (Filter)
		{
			case F_GPU_TEXTURE_FILTER_NEAREST:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
				break;
			case F_GPU_TEXTURE_FILTER_NEAREST_MIPMAP:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
				break;
			case F_GPU_TEXTURE_FILTER_BILINEAR:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				break;
			case F_GPU_TEXTURE_FILTER_BILINEAR_MIPMAP:
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				break;
			case F_GPU_TEXTURE_FILTER_SHADOW:
				if (m_pContext->GetFeature(F_GPU_FEATURE_HARDWARE_PCF))
					SetGLFilter(F_GPU_TEXTURE_FILTER_BILINEAR); // Supports hardware PCF
				else
					SetGLFilter(F_GPU_TEXTURE_FILTER_NEAREST);
				break;
			default:
				F_BREAKPOINT;
		}
	}

	int GetGLType(FGpuTextureFormat Fmt)
	{
		switch (Fmt)
		{
			case F_GPU_TEXTURE_FORMAT_R16F:
			case F_GPU_TEXTURE_FORMAT_R32F:
			case F_GPU_TEXTURE_FORMAT_RGB16F:
			case F_GPU_TEXTURE_FORMAT_RGBA16F:
			case F_GPU_TEXTURE_FORMAT_R11F_G11F_B10F:
				return GL_FLOAT;

			case F_GPU_TEXTURE_FORMAT_Z24_S8:
				return GL_UNSIGNED_INT_24_8;

			default:
				return GL_UNSIGNED_BYTE;
		}
	}

	int GetGLFormat(FGpuTextureFormat Fmt)
	{
		switch (Fmt)
		{
			case F_GPU_TEXTURE_FORMAT_R8:
			case F_GPU_TEXTURE_FORMAT_R16F:
			case F_GPU_TEXTURE_FORMAT_R32F:
				return GL_RED;

			case F_GPU_TEXTURE_FORMAT_RGB8:
			case F_GPU_TEXTURE_FORMAT_SRGB8:
			case F_GPU_TEXTURE_FORMAT_RGB16F:
			case F_GPU_TEXTURE_FORMAT_R11F_G11F_B10F:
				return GL_RGB;

			case F_GPU_TEXTURE_FORMAT_RGBA8:
			case F_GPU_TEXTURE_FORMAT_RGB10_A2:
			case F_GPU_TEXTURE_FORMAT_RGBA16F:
			case F_GPU_TEXTURE_FORMAT_SRGB8_A8:
				return GL_RGBA;

			case F_GPU_TEXTURE_FORMAT_Z16:
			case F_GPU_TEXTURE_FORMAT_Z24:
			case F_GPU_TEXTURE_FORMAT_Z32:
				return GL_DEPTH_COMPONENT;

			case F_GPU_TEXTURE_FORMAT_Z24_S8:
				return GL_DEPTH_STENCIL;
		}

		F_BREAKPOINT;
		return 0;
	}

	GLuint m_hTextureGL;
};

// ----------------------------------------------------------------
// Class:		FOpenGL_FBO
// Description: Framebuffer object resource
// ----------------------------------------------------------------
class FOpenGL_FBO : public FOpengGL_Resource
{
public:
	FOpenGL_FBO(FGpuContext* pContext, FGpuFramebuffer* pFramebuffer) : FOpengGL_Resource(pContext), m_pFramebuffer(pFramebuffer)
	{
		glGenFramebuffers(1, &m_hFramebufferGL);
		glBindFramebuffer(GL_FRAMEBUFFER, m_hFramebufferGL);

		const int nColorAttachments = pFramebuffer->GetNumColorAttachments();

		// Attach color textures
		for (int i = 0; i < nColorAttachments; i++)
		{
			FGpuTexture* pTexture = pFramebuffer->GetColorAttachment(i);
			FOpenGL_Texture* pTextureGL = (FOpenGL_Texture*)pTexture->m_pResource;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0+i, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, 0);
		}

		// Attach depth texture
		if (pFramebuffer->GetDepthAttachment())
		{
			FGpuTexture* pTexture = pFramebuffer->GetDepthAttachment();
			FOpenGL_Texture* pTextureGL = (FOpenGL_Texture*)pTexture->m_pResource;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, 0);
			if (pTexture->m_Format == F_GPU_TEXTURE_FORMAT_Z24_S8)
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

	~FOpenGL_FBO()
	{
		glDeleteFramebuffers(1, &m_hFramebufferGL);
	}

	void Bind(int ColorAttachmentMipLevel)
	{
		glBindFramebuffer(GL_FRAMEBUFFER, m_hFramebufferGL);

		// Reattach textures with correct mip level
		const int nColorAttachments = m_pFramebuffer->GetNumColorAttachments();

		for (int i = 0; i < nColorAttachments; i++)
		{
			FGpuTexture* pTexture = m_pFramebuffer->GetColorAttachment(i);
			FOpenGL_Texture* pTextureGL = (FOpenGL_Texture*)pTexture->m_pResource;

			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0+i, GL_TEXTURE_2D, pTextureGL->m_hTextureGL, ColorAttachmentMipLevel);
		}
	}

	void CheckStatus()
	{
		F_VERIFY( glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE );
	}

	GLuint m_hFramebufferGL;
	FGpuFramebuffer* m_pFramebuffer;
};

// ----------------------------------------------------------------
// Function:	ReplicateZTest
// Description: N/A
// ----------------------------------------------------------------
F_FORCEINLINE static void ReplicateZTest(int ZTest)
{
	switch (ZTest)
	{
		case F_GPU_TEST_LESS:
			glDepthFunc(GL_LESS);
			break;
		case F_GPU_TEST_LESS_EQUAL:
			glDepthFunc(GL_LEQUAL);
			break;
		case F_GPU_TEST_EQUAL:
			glDepthFunc(GL_EQUAL);
			break;
		case F_GPU_TEST_NOT_EQUAL:
			glDepthFunc(GL_NOTEQUAL);
			break;
		case F_GPU_TEST_GREATER:
			glDepthFunc(GL_GREATER);
			break;
		case F_GPU_TEST_GREATER_EQUAL:
			glDepthFunc(GL_GEQUAL);
			break;
		case F_GPU_TEST_ALWAYS:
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
		case F_GPU_CULL_NONE:
			glDisable(GL_CULL_FACE);
			break;
		case F_GPU_CULL_BACK:
			glEnable(GL_CULL_FACE);
			glCullFace(GL_BACK);
			break;
		case F_GPU_CULL_FRONT:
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
		case F_GPU_BLENDMODE_REPLACE:
			glDisable(GL_BLEND);
			break;
		case F_GPU_BLENDMODE_ADD:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE);
			break;
		case F_GPU_BLENDMODE_SCREEN:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
			break;
		case F_GPU_BLENDMODE_MODULATE:
			glEnable(GL_BLEND);
			glBlendFunc(GL_ZERO, GL_SRC_COLOR);
			break;
		case F_GPU_BLENDMODE_ALPHAADD:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
			break;
		case F_GPU_BLENDMODE_ALPHABLEND:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			break;
		case F_GPU_BLENDMODE_ALPHABLEND_PREMULT:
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
		case F_GPU_RASTERMODE_WIRE:
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			break;
		case F_GPU_RASTERMODE_FILL:
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			break;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	GL_DebugMessage
// Description: N/A
// ----------------------------------------------------------------
static void APIENTRY GL_DebugMessage(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar *message, const void *userParam)
{
	const char* pSeverity = "<?>";
	if (severity == GL_DEBUG_SEVERITY_HIGH)
		pSeverity = "HIGH";
	else if (severity == GL_DEBUG_SEVERITY_MEDIUM)
		pSeverity = "MEDIUM";
	else if (severity == GL_DEBUG_SEVERITY_LOW)
		pSeverity = "LOW";

	FLog::Print("[OpenGLDrv] Debug message (%s) '%s'\n", pSeverity, message);
}

// ----------------------------------------------------------------
// Function:	CompareCommand
// Description: N/A
// ----------------------------------------------------------------
static int CompareCommand(const void* pA, const void* pB)
{
	FGpuCommand* pCmdA = *(FGpuCommand**)pA;
	FGpuCommand* pCmdB = *(FGpuCommand**)pB;

	return pCmdA->m_Priority - pCmdB->m_Priority;
}

// ----------------------------------------------------------------
// Function:	FGpuContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FGpuContext_OpenGL::FGpuContext_OpenGL()
{
	m_Stat.Reset();

	m_pLastShader = nullptr;
	m_BackbufferWidth = 0;
	m_BackbufferHeight = 0;
	m_FramebufferHeight = 0;
	m_bDebugContext = false;
}

// ----------------------------------------------------------------
// Function:	~FGpuContext_OpenGL
// Description: N/A
// ----------------------------------------------------------------
FGpuContext_OpenGL::~FGpuContext_OpenGL()
{
	Destroy();
}

// ----------------------------------------------------------------
// Function:	Create
// Description: N/A
// ----------------------------------------------------------------
bool FGpuContext_OpenGL::Create(FWindow* pWindow, bool bShared)
{
	const ivec2 DrawableSize = pWindow->GetDrawableSize();

	m_BackbufferWidth = DrawableSize.x;
	m_BackbufferHeight = DrawableSize.y;
	m_pFramebuffer = nullptr;

	if (ogl_LoadFunctions() == ogl_LOAD_FAILED)
	{
		FLog::Print("[OpenGLDrv] Loading core function pointers failed\n");
		return false;
	}

	// Check vendor
	const char* pVendorString = (const char*)glGetString(GL_VENDOR);

	if (FStringTools::Find(pVendorString, "NVIDIA") != -1)
		m_Vendor = F_GPU_VENDOR_NVIDIA;
	else if (FStringTools::Find(pVendorString, "Intel") != -1)
		m_Vendor = F_GPU_VENDOR_INTEL;
	else if (FStringTools::Find(pVendorString, "ATI") != -1 || FStringTools::Find(pVendorString, "AMD") != -1)
		m_Vendor = F_GPU_VENDOR_ATI;
	else
		m_Vendor = F_GPU_VENDOR_UNKNOWN;

	FLog::Print("[OpenGLDrv] GL_VENDOR: %s\n", pVendorString);
	FLog::Print("[OpenGLDrv] GL_VERSION: %s\n", glGetString(GL_VERSION));
	FLog::Print("[OpenGLDrv] GL_RENDERER: %s\n", glGetString(GL_RENDERER));

	// Enable debug output
	if (m_bDebugContext)
	{
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback(GL_DebugMessage, nullptr);
		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_MEDIUM, 0, nullptr, GL_TRUE);
	}

	// Initialize
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_PROGRAM_POINT_SIZE);
	glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	// Create a global VAO and bind it
	GLuint hGlobalVAO;
	glGenVertexArrays(1, &hGlobalVAO);
	glBindVertexArray(hGlobalVAO);

	// Set default states
	ReplicateAttrib(nullptr, &m_CachedState, true);
	SetViewport(ivec2(0, 0), ivec2(m_BackbufferWidth, m_BackbufferHeight), true);

	// Get capabilities
	glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &m_UniformBufferAlignment);

	m_ShaderContext.Initialize(this);

	return true;
}

// ----------------------------------------------------------------
// Function:	Destroy
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::Destroy()
{
	ProcessDeleteQueue();

	m_ShaderContext.UnloadShaders();
}

// ----------------------------------------------------------------
// Function:	PageFlip
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::PageFlip()
{
	m_Stat.Reset();

	ProcessDeleteQueue();
}

// ----------------------------------------------------------------
// Function:	LoadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::LoadPrograms(const FString& Path)
{
	m_ShaderContext.LoadShaders(Path);
}

// ----------------------------------------------------------------
// Function:	ReloadPrograms
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::ReloadPrograms()
{
	m_ShaderContext.ReloadShaders();
}

// ----------------------------------------------------------------
// Function:	OnWindowResize
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::OnWindowResize(FWindow* pWindow)
{
	const ivec2 DrawableSize = pWindow->GetDrawableSize();

	if (DrawableSize.x > 0 && DrawableSize.y > 0)
	{
		m_BackbufferWidth = DrawableSize.x;
		m_BackbufferHeight = DrawableSize.y;

		FSystemMessage Msg(F_SYSTEM_MSG_DISPLAYCHANGE, m_BackbufferWidth, m_BackbufferHeight);
		GetSystem().BroadcastMessage(Msg);
	}
}

// ----------------------------------------------------------------
// Function:	Clear
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::Clear(int ClearFlags)
{
	int glClearFlags = TranslateClearFlags(ClearFlags);

	bool bScissorSet = m_CachedState.m_ScissorRect != 0;
	bool bSetDepthMask = (ClearFlags & F_GPU_CLEAR_DEPTH) && !m_CachedState.m_bWriteZ;
	bool bSetColorMask = (ClearFlags & F_GPU_CLEAR_COLOR) && !m_CachedState.m_bWriteColor;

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

// ----------------------------------------------------------------
// Function:	Submit
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::Submit(const FGpuCommandBufferDesc& Buffer)
{
	uint64 Viewport = 0;	

	if (Buffer.m_Flags & F_GPU_CMDBUFFERFLAG_SORT)
		qsort((void*)Buffer.m_ppCommands, Buffer.m_nCommands, sizeof(FGpuCommand*), CompareCommand);

	for (int i = 0; i < Buffer.m_nCommands; i++)
	{
		const FGpuCommand* pCommand = Buffer.m_ppCommands[i];

		// Update viewport if necessary
		if (pCommand->m_Viewport && pCommand->m_Viewport != Viewport)
		{
			const ivec2 ViewportPos(pCommand->m_ViewportX, pCommand->m_ViewportY);
			const ivec2 ViewportDim(pCommand->m_ViewportW, pCommand->m_ViewportH);
			SetViewport(ViewportPos, ViewportDim, pCommand->m_ViewportOriginTopLeft != 0);
		}

		switch (pCommand->m_Type)
		{
			case F_GPU_COMMAND_CHAIN:
			{
				FGpuCommand_Chain* pCommandData = (FGpuCommand_Chain*)pCommand;
				Submit(FGpuCommandBufferDesc(pCommandData->m_ppCommands, pCommandData->m_nCommands, 0));
				break;
			}
			case F_GPU_COMMAND_CLEAR:
			{
				FGpuCommand_Clear* pCommandData = (FGpuCommand_Clear*)pCommand;
				uint8 ClearFlags = pCommandData->m_ClearFlags;
				if (ClearFlags & F_GPU_CLEAR_COLOR)
					glClearColor(pCommandData->m_Color.GetRedF32(), pCommandData->m_Color.GetGreenF32(), pCommandData->m_Color.GetBlueF32(), pCommandData->m_Color.GetAlphaF32());
				if (ClearFlags & F_GPU_CLEAR_DEPTH)
					glClearDepth(pCommandData->m_Depth);
				if (ClearFlags & F_GPU_CLEAR_STENCIL)
					glClearStencil(pCommandData->m_Stencil);
				Clear(ClearFlags);
				break;
			}
			case F_GPU_COMMAND_SETFRAMEBUFFER:
			{
				FGpuCommand_SetFramebuffer* pCommandData = (FGpuCommand_SetFramebuffer*)pCommand;
				SetFramebuffer(pCommandData);
				Viewport = 0; // Reset viewport
				break;
			}
			case F_GPU_COMMAND_RENDER:
			{
				FGpuCommand_Render* pCommandData = (FGpuCommand_Render*)pCommand;
				RenderGeometry(pCommandData->m_pGeometry, pCommandData->m_pAttrib);
				break;
			}
			case F_GPU_COMMAND_PAGEFLIP:
			{
				PageFlip();
				break;
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	RenderGeometry
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::RenderGeometry(const FGpuGeometry* pGeometry, const FGpuAttrib* pAttrib)
{
	const GLenum PrimitiveGL = FGpuContext_OpenGL::TranslatePrimitive(pGeometry->m_Primitive);

	if (pGeometry->m_pIB)
	{
		RefreshBuffer(pGeometry->m_pIB);
		RefreshBuffer(pGeometry->m_pVB);

		FOpenGL_Buffer* pIBGL = FOpenGL_Buffer::Get(pGeometry->m_pIB);
		FOpenGL_Buffer* pVBGL = FOpenGL_Buffer::Get(pGeometry->m_pVB);

		glBindBuffer(GL_ARRAY_BUFFER, pVBGL->m_hBufferGL);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pIBGL->m_hBufferGL);

		ReplicateAttrib(pGeometry, pAttrib);

		glDrawElements(PrimitiveGL, pGeometry->m_nCount, GL_UNSIGNED_SHORT, (void*)(pint)(pGeometry->m_pIB->m_ByteOffset + pGeometry->m_iFirst*2));	
	}
	else
	{
		RefreshBuffer(pGeometry->m_pVB);

		FOpenGL_Buffer* pVBGL = FOpenGL_Buffer::Get(pGeometry->m_pVB);

		glBindBuffer(GL_ARRAY_BUFFER, pVBGL->m_hBufferGL);

		ReplicateAttrib(pGeometry, pAttrib);

		glDrawArrays(PrimitiveGL, pGeometry->m_iFirst, pGeometry->m_nCount);
	}

	// Update stats
	{
		m_Stat.m_nGeometryCommands++;
		if (pGeometry->m_Primitive == F_GPU_PRIMITIVE_TRIANGLE_LIST)
			m_Stat.m_nTriangles += pGeometry->m_nCount / 3;
		else if (pGeometry->m_Primitive == F_GPU_PRIMITIVE_TRIANGLE_STRIP)
			m_Stat.m_nTriangles += pGeometry->m_nCount - 2;
	}
}

// ----------------------------------------------------------------
// Function:	ReplicateAttrib
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::ReplicateAttrib(const FGpuGeometry* pGeometry, const FGpuAttrib* pAttrib, bool bForce)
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
			FLog::Print("[OpenGLDrv] Shader '%s' not found\n", pAttrib->m_Program.GetString().GetPtr());
			return;
		}
#endif
	}

	// Attrib flags
	if (m_CachedState.m_Flags != pAttrib->m_Flags || bForce)
	{
		m_CachedState.m_Flags = pAttrib->m_Flags;

		if (pAttrib->m_Flags & F_RENDER_ATTRIBFLAG_CLIPPLANE0)
			glEnable(GL_CLIP_DISTANCE0);
		else
			glDisable(GL_CLIP_DISTANCE0);

		if (pAttrib->m_Flags & F_RENDER_ATTRIBFLAG_CLIPPLANE1)
			glEnable(GL_CLIP_DISTANCE1);
		else
			glDisable(GL_CLIP_DISTANCE1);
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
			glPolygonOffset(fp32(m_CachedState.m_DepthOffset >> 8), fp32(m_CachedState.m_DepthOffset & 0xFF));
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

			Test = TranslateStencilTest(FGpuTest(Test));

			glStencilFuncSeparate(GL_BACK, Test, Ref, Mask);
		}
		// Stencil test front
		if (m_CachedState.m_StencilTestFront != pAttrib->m_StencilTestFront || bForce)
		{
			m_CachedState.m_StencilTestFront = pAttrib->m_StencilTestFront;

			int Test = (m_CachedState.m_StencilTestFront) & 0x0F;
			int Ref = (m_CachedState.m_StencilTestFront >> 4) & 0xFF;
			int Mask = (m_CachedState.m_StencilTestFront >> 12) & 0xFF;

			Test = TranslateStencilTest(FGpuTest(Test));

			glStencilFuncSeparate(GL_FRONT, Test, Ref, Mask);
		}
		// Stencil operation back
		if (m_CachedState.m_StencilOpBack != pAttrib->m_StencilOpBack || bForce)
		{
			m_CachedState.m_StencilOpBack = pAttrib->m_StencilOpBack;

			int StencilFail	= (m_CachedState.m_StencilOpBack) & 0xF;
			int ZFail = (m_CachedState.m_StencilOpBack >> 4)  & 0xF;
			int ZPass = (m_CachedState.m_StencilOpBack >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(FGpuStencilOperation(StencilFail));
			ZFail = TranslateStencilOp(FGpuStencilOperation(ZFail));
			ZPass = TranslateStencilOp(FGpuStencilOperation(ZPass));

			glStencilOpSeparate(GL_BACK, StencilFail, ZFail, ZPass);
		}
		// Stencil operation front
		if (m_CachedState.m_StencilOpFront != pAttrib->m_StencilOpFront || bForce)
		{
			m_CachedState.m_StencilOpFront = pAttrib->m_StencilOpFront;

			int StencilFail	= (m_CachedState.m_StencilOpFront) & 0xF;
			int ZFail = (m_CachedState.m_StencilOpFront >> 4)  & 0xF;
			int ZPass = (m_CachedState.m_StencilOpFront >> 8)  & 0xF;

			StencilFail = TranslateStencilOp(FGpuStencilOperation(StencilFail));
			ZFail = TranslateStencilOp(FGpuStencilOperation(ZFail));
			ZPass = TranslateStencilOp(FGpuStencilOperation(ZPass));

			glStencilOpSeparate(GL_FRONT, StencilFail, ZFail, ZPass);
		}
	}
	// Shader
	if (pShader)
	{
		if (bNewShader)
			glUseProgram(pShader->m_hProgram);

		for (int i = 0; i < F_GPU_MAX_CONSTANTBINDINGS; i++)
		{
			FGpuBuffer* pBuffer = pAttrib->m_pProgramConstants[i];
			if (pBuffer)
			{
				RefreshBuffer(pBuffer);

				FOpenGL_Buffer* pBufferGL = FOpenGL_Buffer::Get(pBuffer);
				glBindBufferRange(GL_UNIFORM_BUFFER, i, pBufferGL->m_hBufferGL, pBuffer->m_ByteOffset, pBuffer->m_ByteWidth);
			}
		}
	}
	// Vertex attributes
	if (pGeometry)
	{
		uint32 VertexAttribUsageMask = pAttrib->m_VertexAttribUsageMask;

		for (int i = 0; i < F_GPU_MAX_VATTRIB; i++)
		{
			uint32 VertexAttrib = pGeometry->m_VertexAttribs[i];

			if (VertexAttrib > 0 && (VertexAttribUsageMask & (1<<i)))
			{
				pint Offset = (VertexAttrib) & 0xFFFFFF;
				int nComp = (VertexAttrib >> 24) & 0xF;
				int Type = (VertexAttrib >> 28) & 0xF;

				Type = TranslateDataType((FGpuDataType)Type);
				Offset += pGeometry->GetVertexBuffer()->m_ByteOffset;

				glEnableVertexAttribArray(i);
				glVertexAttribPointer(i, nComp, Type, GL_FALSE, pGeometry->m_Stride, (void*)Offset);
			}
			else
				glDisableVertexAttribArray(i);
		}
	}
	// Textures
	for (int i = 0; i < F_GPU_MAX_TEXTUREBINDINGS; i++)
	{
		if (m_CachedState.m_pTextures[i] != pAttrib->m_pTextures[i] || bForce)
		{
			FGpuTexture* pTexture = pAttrib->m_pTextures[i];
			m_CachedState.m_pTextures[i] = pTexture;

			glActiveTexture(GL_TEXTURE0 + i);

			if (pTexture)
				RefreshTexture(pTexture);

			if (pTexture && pTexture->m_pResource)
				glBindTexture(GL_TEXTURE_2D, static_cast<FOpenGL_Texture*>(pTexture->m_pResource)->m_hTextureGL);
			else
				glBindTexture(GL_TEXTURE_2D, 0);
		}
	}
}

// ----------------------------------------------------------------
// Function:	SetViewport
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::SetViewport(const ivec2& Position, const ivec2& Dimensions, bool bOriginTopLeft)
{
	const int RenderHeight = m_pFramebuffer ? m_FramebufferHeight : m_BackbufferHeight;

	if (bOriginTopLeft)
		glViewport(Position.x, RenderHeight-Position.y-Dimensions.y, Dimensions.x, Dimensions.y);
	else
		glViewport(Position.x, Position.y, Dimensions.x, Dimensions.y);

	m_ViewportPos = Position;
	m_ViewportDim = Dimensions;
}

// ----------------------------------------------------------------
// Function:	SetFramebuffer
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::SetFramebuffer(FGpuCommand_SetFramebuffer* pCmd)
{
	FGpuFramebuffer* pFramebuffer = pCmd->m_pFramebuffer;

	m_pFramebuffer = pFramebuffer;

	if (pFramebuffer)
	{
		// Set framebuffer
		RefreshFramebuffer(pFramebuffer);

		FOpenGL_FBO* pFBO = static_cast<FOpenGL_FBO*>(pFramebuffer->m_pResource);
		pFBO->Bind(pCmd->m_ColorAttachmentMipLevel);

		const uint DrawBuffersConstants[] =
		{
			GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1,
			GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3,
			GL_COLOR_ATTACHMENT4, GL_COLOR_ATTACHMENT5,
			GL_COLOR_ATTACHMENT6, GL_COLOR_ATTACHMENT7
		};

		int nColorAttachments = pFramebuffer->GetNumColorAttachments();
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

		m_FramebufferHeight = pFramebuffer->GetHeight() >> pCmd->m_ColorAttachmentMipLevel;
	}
	else
	{
		// Set backbuffer
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		glDrawBuffer(GL_BACK);
		glReadBuffer(GL_BACK);
	}
}

// ----------------------------------------------------------------
// Function:	TranslateUsage
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateUsage(FGpuUsage VBType)
{
	switch (VBType)
	{
		case F_GPU_USAGE_STATIC:	return GL_STATIC_DRAW;
		case F_GPU_USAGE_DYNAMIC:	return GL_DYNAMIC_DRAW;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateDataType
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateDataType(FGpuDataType DataType)
{
	switch (DataType)
	{
		case F_GPU_DATATYPE_INT8:		return GL_BYTE;
		case F_GPU_DATATYPE_INT16:		return GL_SHORT;
		case F_GPU_DATATYPE_INT32:		return GL_INT;
		case F_GPU_DATATYPE_UINT8:		return GL_UNSIGNED_BYTE;
		case F_GPU_DATATYPE_UINT16:		return GL_UNSIGNED_SHORT;
		case F_GPU_DATATYPE_UINT32:		return GL_UNSIGNED_INT;
		case F_GPU_DATATYPE_FLOAT32:	return GL_FLOAT;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateClearFlags
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateClearFlags(int ClearFlags)
{
	int glClearFlags = 0;

	if (ClearFlags & F_GPU_CLEAR_COLOR)
		glClearFlags |= GL_COLOR_BUFFER_BIT;
	if (ClearFlags & F_GPU_CLEAR_DEPTH)
		glClearFlags |= GL_DEPTH_BUFFER_BIT;
	if (ClearFlags & F_GPU_CLEAR_STENCIL)
		glClearFlags |= GL_STENCIL_BUFFER_BIT;

	return glClearFlags;
}

// ----------------------------------------------------------------
// Function:	TranslateStencilOp
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateStencilOp(FGpuStencilOperation StencilOp)
{
	switch (StencilOp)
	{
		case F_GPU_STENCILOP_ZERO:		return GL_ZERO;
		case F_GPU_STENCILOP_KEEP:		return GL_KEEP;
		case F_GPU_STENCILOP_REPLACE:	return GL_REPLACE;
		case F_GPU_STENCILOP_INCR:		return GL_INCR;
		case F_GPU_STENCILOP_DECR:		return GL_DECR;
		case F_GPU_STENCILOP_INCR_WRAP:	return GL_INCR_WRAP;
		case F_GPU_STENCILOP_DECR_WRAP:	return GL_DECR_WRAP;
		case F_GPU_STENCILOP_INVERT:	return GL_INVERT;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateStencilTest
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateStencilTest(FGpuTest StencilTest)
{
	switch (StencilTest)
	{
		case F_GPU_TEST_LESS:			return GL_LESS;
		case F_GPU_TEST_LESS_EQUAL:		return GL_LEQUAL;
		case F_GPU_TEST_EQUAL:			return GL_EQUAL;
		case F_GPU_TEST_NOT_EQUAL:		return GL_NOTEQUAL;
		case F_GPU_TEST_GREATER:		return GL_GREATER;
		case F_GPU_TEST_GREATER_EQUAL:	return GL_GEQUAL;
		case F_GPU_TEST_ALWAYS:			return GL_ALWAYS;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateTextureFormat
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateTextureFormat(FGpuTextureFormat FmtColor)
{
	switch (FmtColor)
	{
		case F_GPU_TEXTURE_FORMAT_R8:				return GL_R8;
		case F_GPU_TEXTURE_FORMAT_RGB8:				return GL_RGB8;
		case F_GPU_TEXTURE_FORMAT_RGBA8:			return GL_RGBA8;
		case F_GPU_TEXTURE_FORMAT_RGB10_A2:			return GL_RGB10_A2;
		case F_GPU_TEXTURE_FORMAT_SRGB8:			return GL_SRGB8;
		case F_GPU_TEXTURE_FORMAT_SRGB8_A8:			return GL_SRGB8_ALPHA8;
		case F_GPU_TEXTURE_FORMAT_R16F:				return GL_R16F;
		case F_GPU_TEXTURE_FORMAT_R32F:				return GL_R32F;
		case F_GPU_TEXTURE_FORMAT_RGB16F:			return GL_RGB16F;
		case F_GPU_TEXTURE_FORMAT_RGBA16F:			return GL_RGBA16F;
		case F_GPU_TEXTURE_FORMAT_R11F_G11F_B10F:	return GL_R11F_G11F_B10F;

		case F_GPU_TEXTURE_FORMAT_Z16:				return GL_DEPTH_COMPONENT16;
		case F_GPU_TEXTURE_FORMAT_Z24:				return GL_DEPTH_COMPONENT24;
		case F_GPU_TEXTURE_FORMAT_Z32:				return GL_DEPTH_COMPONENT32;
		case F_GPU_TEXTURE_FORMAT_Z24_S8:			return GL_DEPTH24_STENCIL8;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateTextureClamp
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateTextureClamp(FGpuTextureWrap TexClamp)
{
	switch (TexClamp)
	{
		case F_GPU_TEXTURE_WRAP_REPEAT:	return GL_REPEAT;
		case F_GPU_TEXTURE_WRAP_CLAMP:	return GL_CLAMP_TO_EDGE;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateTextureType
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateTextureType(FGpuTextureType Tex)
{
	switch (Tex)
	{
		case F_GPU_TEXTURE_2D:		return GL_TEXTURE_2D;
		case F_GPU_TEXTURE_3D:		return GL_TEXTURE_3D;
		case F_GPU_TEXTURE_CUBEMAP:	return GL_TEXTURE_CUBE_MAP;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslatePrimitive
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslatePrimitive(FGpuPrimitive Prim)
{
	switch (Prim)
	{
		case F_GPU_PRIMITIVE_LINE_LIST:			return GL_LINES;
		case F_GPU_PRIMITIVE_POINT_LIST:		return GL_POINTS;
		case F_GPU_PRIMITIVE_TRIANGLE_LIST:		return GL_TRIANGLES;
		case F_GPU_PRIMITIVE_TRIANGLE_STRIP:	return GL_TRIANGLE_STRIP;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	TranslateBufferType
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::TranslateBufferType(FGpuBufferType Type)
{
	switch (Type)
	{
		case F_GPU_BUFFER_INDEX:		return GL_ELEMENT_ARRAY_BUFFER;
		case F_GPU_BUFFER_VERTEX:		return GL_ARRAY_BUFFER;
		case F_GPU_BUFFER_CONSTANT:		return GL_UNIFORM_BUFFER;
		case F_GPU_BUFFER_STORAGE:		return GL_SHADER_STORAGE_BUFFER;
		case F_GPU_BUFFER_UNASSIGNED:	break;
	}

	F_BREAKPOINT;
	return 0;
}

// ----------------------------------------------------------------
// Function:	RefreshBuffer
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::RefreshBuffer(FGpuBuffer* pBuffer)
{
	void* pLocalData = pBuffer->m_PendingUpdate.m_pLocalData.Exchange(nullptr);

	if (!pBuffer->m_pReferenceBuffer && !pBuffer->m_pResource)
	{
		pBuffer->m_pResource = new FOpenGL_Buffer(this, pBuffer, pLocalData);
	}
	else if (pLocalData)
	{
		int RealByteOffset = pBuffer->m_ByteOffset;

		if (pBuffer->m_pReferenceBuffer)
		{
			RefreshBuffer(pBuffer->m_pReferenceBuffer);
			RealByteOffset += pBuffer->m_pReferenceBuffer->m_ByteOffset;
		}

		FOpenGL_Buffer* pBufferGL = FOpenGL_Buffer::Get(pBuffer);
		pBufferGL->Update(pLocalData, RealByteOffset + pBuffer->m_PendingUpdate.m_ByteOffset, pBuffer->m_PendingUpdate.m_ByteWidth);
	}

	if (pLocalData && (pBuffer->m_PendingUpdate.m_bNeedFree))
		delete [] (uint8*)pLocalData;
}

// ----------------------------------------------------------------
// Function:	RefreshTexture
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::RefreshTexture(FGpuTexture* pTexture)
{
	void* pData = pTexture->m_pLocalData.Exchange(nullptr);

	if ((pData || !pTexture->m_pResource) && pTexture->m_Width > 0 && pTexture->m_Height > 0)
	{
		delete pTexture->m_pResource;
		pTexture->m_pResource = new FOpenGL_Texture(this, pTexture, pData);
		delete [] (uint8*)pData;
	}
}

// ----------------------------------------------------------------
// Function:	RefreshFramebuffer
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::RefreshFramebuffer(FGpuFramebuffer* pFramebuffer)
{
	if (!pFramebuffer->m_pResource)
	{
		glActiveTexture(GL_TEXTURE0);
		m_CachedState.m_pTextures[0] = nullptr;

		if (pFramebuffer->m_DepthAttachment)
			RefreshTexture(pFramebuffer->m_DepthAttachment);

		for (int i = pFramebuffer->GetNumColorAttachments(); i--;)
			RefreshTexture(pFramebuffer->m_ColorAttachments[i]);

		pFramebuffer->m_pResource = new FOpenGL_FBO(this, pFramebuffer);
	}
}

// ----------------------------------------------------------------
// Function:	AddToDeleteQueue
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::AddToDeleteQueue(FGpuResource* pResource)
{
	LPendingDelete PendingDelete;
	PendingDelete.m_pResource = pResource;
	PendingDelete.m_nKeepAliveFrames = 2;

	m_DeleteQueueMutex.Lock();
	m_DeleteQueue.PushBack(PendingDelete);
	m_DeleteQueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	ProcessDeleteQueue
// Description: N/A
// ----------------------------------------------------------------
void FGpuContext_OpenGL::ProcessDeleteQueue()
{
	m_DeleteQueueMutex.Lock();

	for (int i = m_DeleteQueue.GetNum(); i--;)
	{
		if (--m_DeleteQueue[i].m_nKeepAliveFrames <= 0)
		{
			delete m_DeleteQueue[i].m_pResource;
			m_DeleteQueue.RemoveAtSwap(i);
		}
	}

	m_DeleteQueueMutex.Unlock();
}

// ----------------------------------------------------------------
// Function:	GetFeature
// Description: N/A
// ----------------------------------------------------------------
int FGpuContext_OpenGL::GetFeature(FGpuFeature Cap)
{
	switch (Cap)
	{
#if defined RS_OPENGL_ES2
		case F_GPU_FEATURE_PROGRAM_GEOMETRY:
		case F_GPU_FEATURE_PROGRAM_TESSELLATION:
			return 0;
#else
		case F_GPU_FEATURE_PROGRAM_GEOMETRY:
		case F_GPU_FEATURE_PROGRAM_TESSELLATION:
			return 1;
#endif
		case F_GPU_FEATURE_ALIGNMENT_INDEXBUFFER:
			return 32;
		case F_GPU_FEATURE_ALIGNMENT_VERTEXBUFFER:
			return 32;
		case F_GPU_FEATURE_ALIGNMENT_CONSTANTBUFFER:
			return m_UniformBufferAlignment;
		case F_GPU_FEATURE_HARDWARE_PCF:
			return m_Vendor == F_GPU_VENDOR_NVIDIA || m_Vendor == F_GPU_VENDOR_INTEL;
		default:
			F_BREAKPOINT;
	}

	return 0;
}
