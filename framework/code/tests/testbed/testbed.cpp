#include <atomic>
#include <framework/base/base.h>
#include <framework/base/random/random.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/container/path.h>
#include <framework/base/container/string.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/math/math.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vectormath.h>
#include <framework/base/cpu/cpu.h>
#include <framework/base/system/system.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/app/application.h>
#include <framework/app/window.h>
#include <framework/graphics/gpu/gpu_attribute.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_geometry.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/gpu/gpu_thread.h>
#include <framework/graphics/gputools/gpu_shadercompiler.h>
#include <framework/graphics/text/font.h>
#include <framework/graphics/renderer/canvas.h>
#include <framework/graphics/renderer/rendercontext.h>
#include <framework/graphics/gpu/gpu_framebuffer.h>
#include <framework/graphics/renderer/renderutil.h>

#ifdef F_WITH_GPUDRV_SDL
	F_CLASS_LINK(FGpuContext_SDL);
#endif
#ifdef F_WITH_GPUDRV_BGFX
	F_CLASS_LINK(FGpuContext_BGFX);
#endif
#ifdef F_WITH_GPUDRV_OPENGL
	F_CLASS_LINK(FGpuContext_OpenGL3_SDL);
#endif
#ifdef F_WITH_GPUDRV_VULKAN
	F_CLASS_LINK(FGpuContext_Vulkan);
#endif

// ----------------------------------------------------------------
// Cube mesh data
// ----------------------------------------------------------------

struct LCubeVertex
{
	vec3 Position;
	vec3 Normal;
	vec2 TexCoord;
};

static const LCubeVertex g_aCubeVertices[24] =
{
	// Front face (+Z)
	{ vec3(-0.5f, -0.5f,  0.5f), vec3( 0,  0,  1), vec2(0, 0) },
	{ vec3( 0.5f, -0.5f,  0.5f), vec3( 0,  0,  1), vec2(1, 0) },
	{ vec3( 0.5f,  0.5f,  0.5f), vec3( 0,  0,  1), vec2(1, 1) },
	{ vec3(-0.5f,  0.5f,  0.5f), vec3( 0,  0,  1), vec2(0, 1) },
	// Back face (-Z)
	{ vec3( 0.5f, -0.5f, -0.5f), vec3( 0,  0, -1), vec2(0, 0) },
	{ vec3(-0.5f, -0.5f, -0.5f), vec3( 0,  0, -1), vec2(1, 0) },
	{ vec3(-0.5f,  0.5f, -0.5f), vec3( 0,  0, -1), vec2(1, 1) },
	{ vec3( 0.5f,  0.5f, -0.5f), vec3( 0,  0, -1), vec2(0, 1) },
	// Right face (+X)
	{ vec3( 0.5f, -0.5f,  0.5f), vec3( 1,  0,  0), vec2(0, 0) },
	{ vec3( 0.5f, -0.5f, -0.5f), vec3( 1,  0,  0), vec2(1, 0) },
	{ vec3( 0.5f,  0.5f, -0.5f), vec3( 1,  0,  0), vec2(1, 1) },
	{ vec3( 0.5f,  0.5f,  0.5f), vec3( 1,  0,  0), vec2(0, 1) },
	// Left face (-X)
	{ vec3(-0.5f, -0.5f, -0.5f), vec3(-1,  0,  0), vec2(0, 0) },
	{ vec3(-0.5f, -0.5f,  0.5f), vec3(-1,  0,  0), vec2(1, 0) },
	{ vec3(-0.5f,  0.5f,  0.5f), vec3(-1,  0,  0), vec2(1, 1) },
	{ vec3(-0.5f,  0.5f, -0.5f), vec3(-1,  0,  0), vec2(0, 1) },
	// Top face (+Y)
	{ vec3(-0.5f,  0.5f,  0.5f), vec3( 0,  1,  0), vec2(0, 0) },
	{ vec3( 0.5f,  0.5f,  0.5f), vec3( 0,  1,  0), vec2(1, 0) },
	{ vec3( 0.5f,  0.5f, -0.5f), vec3( 0,  1,  0), vec2(1, 1) },
	{ vec3(-0.5f,  0.5f, -0.5f), vec3( 0,  1,  0), vec2(0, 1) },
	// Bottom face (-Y)
	{ vec3(-0.5f, -0.5f, -0.5f), vec3( 0, -1,  0), vec2(0, 0) },
	{ vec3( 0.5f, -0.5f, -0.5f), vec3( 0, -1,  0), vec2(1, 0) },
	{ vec3( 0.5f, -0.5f,  0.5f), vec3( 0, -1,  0), vec2(1, 1) },
	{ vec3(-0.5f, -0.5f,  0.5f), vec3( 0, -1,  0), vec2(0, 1) },
};

static const uint16 g_aCubeIndices[36] =
{
	 0,  1,  2,  0,  2,  3,
	 4,  5,  6,  4,  6,  7,
	 8,  9, 10,  8, 10, 11,
	12, 13, 14, 12, 14, 15,
	16, 17, 18, 16, 18, 19,
	20, 21, 22, 20, 22, 23,
};

// ----------------------------------------------------------------
// Class:		FTestApplication
// Description:	N/A
// ----------------------------------------------------------------
class FTestApplication : public FApplication, public FWindowCallbacks
{
	F_CLASS_DECLARE(FTestApplication, FApplication);

	struct LConstants
	{
		mat4 m_ViewProjectionTransform;
		mat4 m_ModelTransform;
		vec4 m_LightDir;
	};

	struct LWindowInstance
	{
		LWindowInstance() = default;
		~LWindowInstance()
		{
			m_InstanceDataBuffer.Reset();
			m_IndirectBuffer.Reset();
			m_DummyVB.Reset();
			m_SceneFramebuffer.Reset();
			m_CubemapTexture.Reset();
			m_BrickTexture.Reset();
			m_PlasmaTexture.Reset();
			m_RenderUtil.Reset();
			m_RenderContext.Reset();
			m_Canvas.Reset();
		}

		FSharedPtr<FWindow> m_Window;
		FUniquePtr<FCanvas> m_Canvas;
		FUniquePtr<FRenderContext> m_RenderContext;
		FUniquePtr<FRenderUtil> m_RenderUtil;
		FUniquePtr<FGpuTexture> m_BrickTexture;
		FUniquePtr<FGpuTexture> m_PlasmaTexture;
		FUniquePtr<FGpuTexture> m_CubemapTexture;
		FUniquePtr<FGpuFramebuffer> m_SceneFramebuffer;
		FUniquePtr<FGpuBuffer> m_IndirectBuffer;
		FUniquePtr<FGpuBuffer> m_DummyVB;
		FUniquePtr<FGpuBuffer> m_InstanceDataBuffer;
	};

public:
	virtual int Initialize(int nArgs, const char** ppArgs, LOptions Options) override
	{
		if (const int ReturnCode = LSuperClass::Initialize(nArgs, ppArgs, Options))
			return ReturnCode;

		FVirtualFileSystem::MountCWD(true);

		// Compile shader
		FGpuShaderCompiler ShaderCompiler;
		FArray<FGpuShaderBinary> ShaderBinaries;
		F_VERIFY(ShaderCompiler.CompileDirectory("shaders/", "*.fshader", { FGpuShaderFormat::OPENGL, FGpuShaderFormat::SPIR_V }, ShaderBinaries));

		// Create multiple windows with different GPU contexts
		const int nWindows = 5;
		const char* aGpuContextClassNames[] = { "OpenGL3Drv", "OpenGLDrv", "Share", "SDLGpuDrv", "VulkanDrv" };
		const LDisplayProperties& DisplayProperties = FApplication::GetDisplayProperties(0);

		m_WindowInstances.SetNum(nWindows);

		for (int iWindow = 0; iWindow < nWindows; iWindow++)
		{
			constexpr int nWindowColumns = 3;
			constexpr int nWindowRows = 2;
			constexpr int WindowMargin = 50;
			const ivec2 WindowSize(DisplayProperties.m_Resolution.x / nWindowColumns - 100, DisplayProperties.m_Resolution.y / nWindowRows - 100);
			const ivec2 WindowGridOrigin(
				(DisplayProperties.m_Resolution.x - WindowSize.x * nWindowColumns - WindowMargin * (nWindowColumns - 1)) / 2,
				(DisplayProperties.m_Resolution.y - WindowSize.y * nWindowRows - WindowMargin * (nWindowRows - 1)) / 2);
			const int iWindowColumn = iWindow % nWindowColumns;
			const int iWindowRow = iWindow / nWindowColumns;
			const bool bShareContext = FStringTools::CompareCaseInsensitive(aGpuContextClassNames[iWindow], "share") == 0;
			F_ASSERT(bShareContext && iWindow > 0 || !bShareContext);

			FWindowInfo WindowInfo;
			WindowInfo.m_GpuContextInfo.m_ClassName = aGpuContextClassNames[iWindow];
			WindowInfo.m_GpuContextInfo.m_bDebug = true;
			WindowInfo.m_Caption = aGpuContextClassNames[iWindow];
			WindowInfo.m_bResizeable = true;
			WindowInfo.m_bCentered = false;
			WindowInfo.m_Size = WindowSize;
			WindowInfo.m_Position = ivec2(
				WindowGridOrigin.x + iWindowColumn * (WindowSize.x + WindowMargin),
				WindowGridOrigin.y + iWindowRow * (WindowSize.y + WindowMargin));

			if (bShareContext)
			{
				WindowInfo.m_GpuContextInfo.m_pShareContext = bShareContext ? m_WindowInstances[iWindow - 1].m_Window->GetGpuContext() : nullptr;
				WindowInfo.m_Caption = aGpuContextClassNames[iWindow - 1];
				WindowInfo.m_Caption += " (Shared)";
			}
			
			// Create window
			m_WindowInstances[iWindow].m_Window = CreateWindow(WindowInfo);

			// Create canvas
			m_WindowInstances[iWindow].m_Canvas.Reset(new FCanvas(m_WindowInstances[iWindow].m_Window->GetGpuContext(), 256));

			// Create render context
			m_WindowInstances[iWindow].m_RenderContext.Reset(new FRenderContext);
			m_WindowInstances[iWindow].m_RenderContext->Create(m_WindowInstances[iWindow].m_Window->GetGpuContext(), F_KIBIBYTES(64), F_KIBIBYTES(64), F_KIBIBYTES(16), nullptr);
			m_WindowInstances[iWindow].m_RenderContext->DeclarePass(0, "main", 512, true);

			// Create textures
			FGpuContext* pContext = m_WindowInstances[iWindow].m_Window->GetGpuContext();
			m_WindowInstances[iWindow].m_BrickTexture = CreateBrickTexture(pContext);
			m_WindowInstances[iWindow].m_PlasmaTexture = CreatePlasmaTexture(pContext, 0.0f);
			m_WindowInstances[iWindow].m_CubemapTexture = CreateCubemapTexture(pContext);

			// Create render utilities
			m_WindowInstances[iWindow].m_RenderUtil.Reset(new FRenderUtil(m_WindowInstances[iWindow].m_Window->GetGpuContext()));

			// Load shaders
			F_VERIFY(m_WindowInstances[iWindow].m_Window->GetGpuContext()->LoadShaders(ShaderBinaries));

			// Create compute + indirect draw resources if compute is supported
			if (pContext->GetCapabilities().m_bSupportsComputeShader)
			{
				constexpr int nTriangles = 16;
				constexpr fp32 Dummy = 0.0f;
				m_WindowInstances[iWindow].m_IndirectBuffer.Reset(pContext->CreateBuffer(
					{F_GPU_BUFFER_USAGE_STORAGE_WRITE | F_GPU_BUFFER_USAGE_INDIRECT, F_GPU_USAGE_STATIC, nTriangles * sizeof(FGpuIndirectDrawArgs)}));
				m_WindowInstances[iWindow].m_DummyVB.Reset(pContext->CreateBuffer(
					{F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_STATIC, sizeof(Dummy), &Dummy}));

				// Feature C: SSBO with 16 per-instance positions (NDC x, y) and hue
				struct LInstanceEntry { fp32 x, y, hue, pad; };
				constexpr int nInstances = 16;
				LInstanceEntry aInstanceData[nInstances];
				for (int i = 0; i < nInstances; i++)
				{
					aInstanceData[i].x   = -0.70f + fp32(i % 4) * 0.47f;
					aInstanceData[i].y   = -0.45f - fp32(i / 4) * 0.12f;
					aInstanceData[i].hue = fp32(i) / fp32(nInstances);
					aInstanceData[i].pad = 0.0f;
				}
				m_WindowInstances[iWindow].m_InstanceDataBuffer.Reset(pContext->CreateBuffer(
					{F_GPU_BUFFER_USAGE_STORAGE_READ, F_GPU_USAGE_STATIC, sizeof(aInstanceData), aInstanceData}));
			}
			else
			{
				// Feature A works on all drivers: still need a dummy VB
				constexpr fp32 Dummy = 0.0f;
				m_WindowInstances[iWindow].m_DummyVB.Reset(pContext->CreateBuffer(
					{F_GPU_BUFFER_USAGE_VERTEX, F_GPU_USAGE_STATIC, sizeof(Dummy), &Dummy}));
			}

			// Finalize
			m_WindowInstances[iWindow].m_Window->SetCallbacks(this);
			m_WindowInstances[iWindow].m_Window->GetGpuContext()->Deactivate();
		}

		// Start GPU thread
		m_GpuThread.Create();

		// Load font
		FSharedPtr<FTypeFace> TypeFace = FClassFactory::Create<FTypeFace>();
		if (!TypeFace->Load(FVirtualFileSystem::OpenRead("font.ttf")))
			return 1;

		m_Font = TypeFace->GetFont(25);

		return 0;
	}

	virtual void Finalize() override
	{
		LSuperClass::Finalize();

		m_GpuThread.Terminate();
		m_WindowInstances.ClearAndDeallocate();
	}

	virtual void Update(const FStepInfo& StepInfo) override
	{
		LSuperClass::Update(StepInfo);

		m_Time = float32(StepInfo.GetElapsed().ToSeconds());

		// Update dynamic plasma textures
		UpdatePlasmaTextures();

		while (m_CloseWindowBitmask != 0)
		{
			m_GpuThread.Wait();

			const int iWindow = FCpu::BitScanReverse32(m_CloseWindowBitmask);
			FDestruct(m_WindowInstances[iWindow]);
			FPlacementNew<LWindowInstance>(&m_WindowInstances[iWindow]);
			m_CloseWindowBitmask &= ~(F_BIT(iWindow));

			if (iWindow == 0)
				Terminate(0);
		}

		if (GetInputState().IsPressed(F_INPUT_KEY_ESC))
			Terminate(0);
	}

	virtual void BeginRender() override
	{
		m_GpuThread.Wait();
	}

	void RenderCube(FRenderContext* pRC, int32 Priority, const mat4& ModelTransform, const FGpuTexture* pTexture, FGpuBuiltinSampler Sampler, const vec3& LightDir)
	{
		LConstants* pConstants = pRC->Alloc<LConstants>();
		pConstants->m_ViewProjectionTransform = pRC->GetViewProjectionTransform();
		pConstants->m_ModelTransform = ModelTransform;
		pConstants->m_LightDir = vec4(LightDir, 0.0f);

		FGpuBuffer* pVB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_VERTEX, sizeof(g_aCubeVertices), g_aCubeVertices);
		FGpuBuffer* pIB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_INDEX, sizeof(g_aCubeIndices), g_aCubeIndices);

		FGpuGeometry* pGeometry = pRC->AllocGeometry();
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, false, sizeof(LCubeVertex), 0, 36);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_NORMAL, 12, 3);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 24, 2);

		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetShader("testbed");
		pAttrib->SetVertexAttribUsageMask(F_GPU_VATTRIB_BIT_POSITION | F_GPU_VATTRIB_BIT_NORMAL | F_GPU_VATTRIB_BIT_TEXCOORD0);
		pAttrib->SetShaderConstants(0, pConstants, sizeof(LConstants));
		pAttrib->SetFaceCull(F_GPU_CULL_BACK);
		pAttrib->SetZTest(F_GPU_TEST_LESS);
		pAttrib->SetTexture(0, pTexture, Sampler);

		pRC->RenderGeometry(0, Priority, pAttrib, pGeometry);
	}

	void RenderScene(LWindowInstance& rInstance)
	{
		FWindow* pWindow = rInstance.m_Window;
		FRenderContext* pRC = rInstance.m_RenderContext;

		FViewport Viewport(ivec2(0, 0), pWindow->GetDrawableSize());
		Viewport.SetPerspectiveProjection(FMath::DegToRad(60.0f), 0.001f, 100.0f);

		// Camera orbits around the scene
		const fp32 OrbitRadius = 4.0f;
		const vec3 CameraPos(FMath::Sin(m_Time * 0.5f) * OrbitRadius, 1.5f, FMath::Cos(m_Time * 0.5f) * OrbitRadius);
		const vec3 CameraForward = vec3::Normalize(vec3(0.0f, 0.0f, 0.0f) - CameraPos);

		pRC->PushViewport(Viewport);
		pRC->PushViewTransform(FVectorMath::ConstructLookAtMatrix(CameraPos, CameraForward, vec3(0.0f, 1.0f, 0.0f)));

		const vec3 LightDir = vec3::Normalize(vec3(0.5f, 0.8f, 0.3f));

		// Static brick cube with cubemap reflections
		{
			const mat4 ModelTransform = mat4::ConstructTranslation(vec3(-1.0f, 0.0f, 0.0f));
			RenderCubeWithReflection(pRC, 1, ModelTransform, rInstance.m_BrickTexture, rInstance.m_CubemapTexture, LightDir, CameraPos);
		}

		// Smaller static plasma cube
		{
			mat4 ModelTransform = mat4::ConstructScaling(vec3(0.6f, 0.6f, 0.6f));
			ModelTransform = mat4::ConstructTranslation(vec3(1.5f, 0.0f, 0.0f)) * ModelTransform;
			RenderCube(pRC, 2, ModelTransform, rInstance.m_PlasmaTexture, F_GPU_SAMPLER_NEAREST, LightDir);
		}

		pRC->PopViewTransform();
		pRC->PopViewport();
	}

	void RenderCanvas(LWindowInstance& rInstance)
	{
		FWindow* pWindow = rInstance.m_Window;
		FRenderContext* pRC = rInstance.m_RenderContext;
		FCanvas* pCanvas = rInstance.m_Canvas;

		FViewport Viewport(ivec2(0, 0), pWindow->GetDrawableSize());
		Viewport.SetOrthographicProjection();

		FCanvasRect TextRect = Viewport.GetRect();
		TextRect.Resize(-20);

		FString Text;
		Text.Format("Driver: %s\nTime: %f", pWindow->GetGpuContext()->GetClassName(), m_Time);

		pCanvas->PushViewport(FCanvasRect(0, 0, pWindow->GetDrawableSize().x, pWindow->GetDrawableSize().y));
		pCanvas->PaintText(TextRect, Text, m_Font, F_COLOR_WHITE, 0);
		pCanvas->PopViewport();

		pRC->PushViewport(Viewport);
		pCanvas->Render(pRC, 0, 1000);
		pRC->PopViewport();
	}

	void DispatchIndirectGen(LWindowInstance& rInstance, FRenderContext* pRC)
	{
		struct LParams { fp32 Time; fp32 _Pad[3]; };
		LParams* pParams = pRC->Alloc<LParams>();
		pParams->Time = m_Time;
		pParams->_Pad[0] = pParams->_Pad[1] = pParams->_Pad[2] = 0.0f;

		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetShader("compute_indirect_gen");
		pAttrib->SetShaderConstants(0, pParams, sizeof(LParams));

		FGpuBuffer* pBufs[] = { rInstance.m_IndirectBuffer.GetPtr() };
		pRC->DispatchCompute(0, pAttrib, pBufs, 1, 1, 1, 1);
	}

	void DrawIndirectTriangles(LWindowInstance& rInstance, FRenderContext* pRC)
	{
		FGpuGeometry* pGeometry = pRC->AllocGeometry();
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, rInstance.m_DummyVB, false, 4, 0, 48);

		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetShader("compute_indirect_tri");
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetFaceCull(F_GPU_CULL_NONE);

		pRC->RenderGeometryIndirect(0, 5, pAttrib, pGeometry, rInstance.m_IndirectBuffer, 1, 0);
	}

	// Feature A: draw 25 instances of a small triangle using F_INSTANCE_ID for grid layout
	void RenderInstancedTriangles(LWindowInstance& rInstance, FRenderContext* pRC)
	{
		FGpuGeometry* pGeometry = pRC->AllocGeometry();
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, rInstance.m_DummyVB, false, 4, 0, 3);

		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetShader("instanced_tri");
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetFaceCull(F_GPU_CULL_NONE);

		pRC->RenderGeometryInstanced(0, 6, pAttrib, pGeometry, 25, 0);
	}

	// Feature C: draw 16 instances driven by per-instance data in a storage buffer
	void RenderSSBOInstances(LWindowInstance& rInstance, FRenderContext* pRC)
	{
		if (!rInstance.m_InstanceDataBuffer)
			return;

		FGpuGeometry* pGeometry = pRC->AllocGeometry();
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, rInstance.m_DummyVB, false, 4, 0, 3);

		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetShader("ssbo_instance");
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetFaceCull(F_GPU_CULL_NONE);
		pAttrib->SetStorageBuffer(0, rInstance.m_InstanceDataBuffer);

		pRC->RenderGeometryInstanced(0, 7, pAttrib, pGeometry, 16, 0);
	}

	void RenderBlit(LWindowInstance& rInstance)
	{
		FRenderContext* pRC = rInstance.m_RenderContext;

		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetShader("testbed_blit");
		pAttrib->SetVertexAttribUsageMask(F_GPU_VATTRIB_BIT_POSITION);
		pAttrib->SetTexture(0, rInstance.m_SceneFramebuffer->GetColorAttachment(0), F_GPU_SAMPLER_NEAREST_CLAMP);
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetFaceCull(F_GPU_CULL_NONE);

		pRC->RenderGeometry(0, 200, pAttrib, rInstance.m_RenderUtil->GetUnitQuadGeometry());
	}

	virtual void Render(FWindow* pWindow, const FStepInfo& /*StepInfo*/) override
	{
		const int iWindow = FindWindowIndex(pWindow);
		auto& rInstance = m_WindowInstances[iWindow];
		FRenderContext* pRC = rInstance.m_RenderContext;

		// Lazily create or recreate framebuffer when window size changes
		const ivec2 DrawableSize = pWindow->GetDrawableSize();
		if (!rInstance.m_SceneFramebuffer || rInstance.m_SceneFramebuffer->GetDimensions() != DrawableSize)
		{
			rInstance.m_SceneFramebuffer = FUniquePtr<FGpuFramebuffer>(new FGpuFramebuffer);
			rInstance.m_SceneFramebuffer->Create(pWindow->GetGpuContext(), DrawableSize.x, DrawableSize.y);
			rInstance.m_SceneFramebuffer->AttachTexture(F_GPU_TEXTURE_FORMAT_RGBA8);
			rInstance.m_SceneFramebuffer->AttachTexture(F_GPU_TEXTURE_FORMAT_Z24);
		}

		pRC->Clear();

		// Dispatch compute to generate indirect draw arguments
		if (rInstance.m_IndirectBuffer)
			DispatchIndirectGen(rInstance, pRC);

		// Render scene to offscreen framebuffer with depth buffer
		pRC->BeginRender(0, rInstance.m_SceneFramebuffer, 0, F_GPU_CLEAR_COLOR | F_GPU_CLEAR_DEPTH, FColor128f(0x1D344AFFu));
		RenderScene(rInstance);
		if (rInstance.m_IndirectBuffer)
			DrawIndirectTriangles(rInstance, pRC);
		RenderInstancedTriangles(rInstance, pRC);
		RenderSSBOInstances(rInstance, pRC);
		pRC->EndRender(0);

		// Blit framebuffer color to backbuffer, then draw UI canvas on top
		pRC->BeginRender(0, nullptr, 0, F_GPU_CLEAR_COLOR, FColor128f(0x000000FFu));
		RenderBlit(rInstance);
		RenderCanvas(rInstance);
		pRC->EndRender(0);

		pRC->SubmitPass(0, m_GpuThread);
	}

	virtual void OnWindowClose(FWindow* pWindow) override
	{
		const int iWindow = FindWindowIndex(pWindow);
		m_CloseWindowBitmask |= F_BIT(iWindow);
	}

	virtual void OnWindowExposed(FWindow*) override { }
	virtual void OnWindowFocusChanged(FWindow*, bool /*bFocus*/) override { }
	virtual void OnWindowResize(FWindow*, const ivec2& /*NewSize*/) override { }
	virtual void OnDropFile(FWindow*, const FPath& /*File*/) override { }
	virtual void OnDropText(FWindow*, const FString& /*Text*/) override { }

	int FindWindowIndex(const FWindow* pWindow) const
	{
		int iWindow = -1;
		for (int i = 0; i < m_WindowInstances.GetNum(); i++)
		{
			if (m_WindowInstances[i].m_Window == pWindow)
			{
				iWindow = i;
				break;
			}
		}
		F_ASSERT(iWindow != -1);
		return iWindow;
	}

	struct LCubemapConstants
	{
		mat4 m_ViewProjectionTransform;
		mat4 m_ModelTransform;
		vec4 m_LightDir;
		vec4 m_CameraPos;
		vec4 m_TexParams;	// x = texture array frame index
	};

	void RenderCubeWithReflection(FRenderContext* pRC, int32 Priority, const mat4& ModelTransform, const FGpuTexture* pDiffuse, const FGpuTexture* pCubemap, const vec3& LightDir, const vec3& CameraPos)
	{
		LCubemapConstants* pConstants = pRC->Alloc<LCubemapConstants>();
		pConstants->m_ViewProjectionTransform = pRC->GetViewProjectionTransform();
		pConstants->m_ModelTransform = ModelTransform;
		pConstants->m_LightDir = vec4(LightDir, 0.0f);
		pConstants->m_CameraPos = vec4(CameraPos, 0.0f);

		constexpr int NumBrickFrames = 16;
		constexpr fp32 FramesPerSecond = 16.0f;
		pConstants->m_TexParams = vec4(fp32(int(m_Time * FramesPerSecond) % NumBrickFrames), 0.0f, 0.0f, 0.0f);

		FGpuBuffer* pVB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_VERTEX, sizeof(g_aCubeVertices), g_aCubeVertices);
		FGpuBuffer* pIB = pRC->AllocBuffer(F_GPU_BUFFER_USAGE_INDEX, sizeof(g_aCubeIndices), g_aCubeIndices);

		FGpuGeometry* pGeometry = pRC->AllocGeometry();
		pGeometry->Create(F_GPU_PRIMITIVE_TRIANGLE_LIST, pVB, pIB, false, sizeof(LCubeVertex), 0, 36);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_POSITION, 0, 3);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_NORMAL, 12, 3);
		pGeometry->DeclareVertexAttrib(F_GPU_VATTRIB_TEXCOORD0, 24, 2);

		FGpuAttrib* pAttrib = pRC->AllocAttrib();
		pAttrib->SetShader("testbed_cubemap");
		pAttrib->SetVertexAttribUsageMask(F_GPU_VATTRIB_BIT_POSITION | F_GPU_VATTRIB_BIT_NORMAL | F_GPU_VATTRIB_BIT_TEXCOORD0);
		pAttrib->SetShaderConstants(0, pConstants, sizeof(LCubemapConstants));
		pAttrib->SetFaceCull(F_GPU_CULL_BACK);
		pAttrib->SetZTest(F_GPU_TEST_LESS);
		pAttrib->SetTexture(0, pDiffuse, F_GPU_SAMPLER_BILINEAR_CLAMP);
		pAttrib->SetTexture(1, pCubemap, F_GPU_SAMPLER_BILINEAR_CLAMP);

		pRC->RenderGeometry(0, Priority, pAttrib, pGeometry);
	}

	FUniquePtr<FGpuTexture> CreateCubemapTexture(FGpuContext* pContext)
	{
		constexpr int Size = 64;
		constexpr int BytesPerPixel = 4;
		constexpr int FaceBytes = Size * Size * BytesPerPixel;

		// One solid color per face: +X=red, -X=cyan, +Y=green, -Y=magenta, +Z=blue, -Z=yellow
		const FColor32 aFaceColors[F_GPU_CUBE_FACE_COUNT] =
		{
			FColor32(255,   0,   0, 255),  // +X  red
			FColor32(  0, 255, 255, 255),  // -X  cyan
			FColor32(  0, 255,   0, 255),  // +Y  green
			FColor32(255,   0, 255, 255),  // -Y  magenta
			FColor32(  0,   0, 255, 255),  // +Z  blue
			FColor32(255, 255,   0, 255),  // -Z  yellow
		};

		FArray<uint8> Data;
		Data.SetNum(FaceBytes * F_GPU_CUBE_FACE_COUNT);
		for (int iFace = 0; iFace < F_GPU_CUBE_FACE_COUNT; iFace++)
		{
			uint32* pFace = reinterpret_cast<uint32*>(Data.GetPtr() + iFace * FaceBytes);
			const uint32 PackedColor = aFaceColors[iFace].GetABGR32();
			for (int i = 0; i < Size * Size; i++)
				pFace[i] = PackedColor;
		}

		FGpuTextureDesc Desc;
		Desc.m_Type = F_GPU_TEXTURE_CUBE;
		Desc.m_Width = Size;
		Desc.m_Height = Size;
		Desc.m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
		Desc.m_aData[0] = Data.GetPtr();
		return FUniquePtr<FGpuTexture>(pContext->CreateTexture(Desc));
	}

	FUniquePtr<FGpuTexture> CreateBrickTexture(FGpuContext* pContext)
	{
		constexpr int Size = 256;
		constexpr int NumFrames = 16;
		constexpr int BytesPerPixel = 4;
		constexpr int FramePixels = Size * Size;
		constexpr int ShiftPerFrame = 2;	// 2 px per frame; 16×2=32 = 2×BrickHeight = full visual period → seamless loop

		const int BrickHeight = 16;
		const int BrickWidth = 32;
		const FColor32 BrickColor(0xA6342DFFu);
		const FColor32 MortarColor(220, 220, 220, 255);

		// Base brick tile (unrepeated, Size×Size)
		FArray<uint32> BaseTile;
		BaseTile.SetNum(Size * Size);
		for (int y = 0; y < Size; y++)
		{
			const int BrickRow = y / BrickHeight;
			for (int x = 0; x < Size; x++)
			{
				const bool bIsMortar = (y % BrickHeight == 0) || (((x + (BrickRow % 2) * (BrickWidth / 2)) % BrickWidth) == 0);
				BaseTile[y * Size + x] = (bIsMortar ? MortarColor : BrickColor).GetABGR32();
			}
		}

		// Each frame shifts the tile upward by iFrame * ShiftPerFrame pixels (wraps around)
		FArray<uint8> AllFrameData;
		AllFrameData.SetNum(FramePixels * NumFrames * BytesPerPixel);

		for (int iFrame = 0; iFrame < NumFrames; iFrame++)
		{
			uint32* pFrame = reinterpret_cast<uint32*>(AllFrameData.GetPtr() + iFrame * FramePixels * BytesPerPixel);
			const int YOffset = iFrame * ShiftPerFrame;
			for (int y = 0; y < Size; y++)
			{
				const int SrcY = (y + YOffset) % Size;
				FMemory::Copy(pFrame + y * Size, BaseTile.GetPtr() + SrcY * Size, Size * BytesPerPixel);
			}
		}

		FGpuTextureDesc Desc;
		Desc.m_Type = F_GPU_TEXTURE_2D_ARRAY;
		Desc.m_Width = Size;
		Desc.m_Height = Size;
		Desc.m_Depth = NumFrames;
		Desc.m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
		Desc.m_aData[0] = AllFrameData.GetPtr();
		return FUniquePtr<FGpuTexture>(pContext->CreateTexture(Desc));
	}

	FUniquePtr<FGpuTexture> CreatePlasmaTexture(FGpuContext* pContext, fp32 Time)
	{
		constexpr int Size = 64;

		FArray<uint32> Data;
		Data.SetNum(Size * Size);
		GeneratePlasmaPixels(Data.GetPtr(), Size, Time);

		FGpuTextureDesc Desc;
		Desc.m_Width = Size;
		Desc.m_Height = Size;
		Desc.m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
		Desc.m_aData[0] = Data.GetPtr();
		return FUniquePtr<FGpuTexture>(pContext->CreateTexture(Desc));
	}

	void UpdatePlasmaTextures()
	{
		constexpr int Size = 64;
		constexpr int nBytes = Size * Size * 4;

		for (int i = 0; i < m_WindowInstances.GetNum(); i++)
		{
			if (!m_WindowInstances[i].m_PlasmaTexture)
				continue;

			uint8* pNewData = new uint8[nBytes];
			GeneratePlasmaPixels(reinterpret_cast<uint32*>(pNewData), Size, m_Time);

			FGpuContext* pContext = m_WindowInstances[i].m_Window->GetGpuContext();
			FGpuTextureDesc Desc;
			Desc.m_Width = Size;
			Desc.m_Height = Size;
			Desc.m_Format = F_GPU_TEXTURE_FORMAT_RGBA8;
			Desc.m_aData[0] = pNewData;
			m_WindowInstances[i].m_PlasmaTexture.Reset(pContext->CreateTexture(Desc));

			delete[] pNewData;
		}
	}

	static void GeneratePlasmaPixels(uint32* pPixels, int Size, fp32 Time)
	{
		const fp32 InvSize = 1.0f / fp32(Size);
		for (int y = 0; y < Size; y++)
		{
			for (int x = 0; x < Size; x++)
			{
				const fp32 fx = fp32(x) * InvSize;
				const fp32 fy = fp32(y) * InvSize;

				fp32 v = 0.0f;
				v += FMath::Sin(fx * 10.0f + Time * 1.0f);
				v += FMath::Sin(fy * 8.0f + Time * 1.3f);
				v += FMath::Sin((fx + fy) * 6.0f + Time * 0.7f);
				v += FMath::Sin(FMath::Sqrt(fx * fx + fy * fy) * 12.0f - Time * 2.0f);
				v = v * 0.25f + 0.5f;

				const uint8 r = uint8(FClamp(FMath::Sin(v * FMath::Numbers<fp32>::PI) * 255.0f, 0.0f, 255.0f));
				const uint8 g = uint8(FClamp(FMath::Sin(v * FMath::Numbers<fp32>::PI + 2.094f) * 255.0f, 0.0f, 255.0f));
				const uint8 b = uint8(FClamp(FMath::Sin(v * FMath::Numbers<fp32>::PI + 4.189f) * 255.0f, 0.0f, 255.0f));
				pPixels[y * Size + x] = FColor32(r, g, b, uint8(255)).GetABGR32();
			}
		}
	}

private:
	FArray<LWindowInstance> m_WindowInstances;
	FSharedPtr<FFont> m_Font;
	FGpuThread m_GpuThread;
	uint32 m_CloseWindowBitmask = 0;
	float32 m_Time = 0.0f;
};

int FMain(int nArgs, const char** ppArgs)
{
	FSharedPtr<FApplication> App(new FTestApplication);
	App->ClassConstruct(App);
	return App->Main(nArgs, ppArgs);
}
