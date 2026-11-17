// ----------------------------------------------------------------
// File: aamp.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/text/commandline.h>
#include <framework/ui/classlink.h>
#include <framework/ui/widget/ui_menu.h>
#include <framework/ui/widget/ui_propertygrid.h>
#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/dsp/dsp_limiter.h>
#include <framework/audio/dsp/dsp_chain.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_pipelinerecord.h>
#include <framework/graphics/gpu/gpu_shader.h>
#include "../common/common.h"
#include "patternview.h"
#include "aamp.h"

#if F_WITH_AUDIODRV_SDL
	F_CLASS_LINK(FAudioDriver_SDL);
#endif
#if F_WITH_AUDIODRV_MINIAUDIO
	F_CLASS_LINK(FAudioDriver_MiniAudio);
#endif
#if F_WITH_AUDIODRV_PORTAUDIO
	F_CLASS_LINK(FAudioDriver_PortAudio);
#endif
#if F_WITH_GPUDRV_STUB
	F_CLASS_LINK(FGpuContext_Stub);
#endif
#if F_WITH_GPUDRV_SDL
	F_CLASS_LINK(FGpuContext_SDL);
#endif
#if F_WITH_GPUDRV_OPENGL
	F_CLASS_LINK(FGpuContext_OpenGL3_SDL);
#endif
#if F_WITH_GPUDRV_VULKAN
	F_CLASS_LINK(FGpuContext_Vulkan);
#endif

#define AAMP_USE_GPU_THREAD

const FPath AAMP_PREFERENCES_FILE = FPath::ConstructFilename("save:/preferences.upf");
const FPath AAMP_UI_SETTINGS_FILE = FPath::ConstructFilename("save:/layout.upf");
constexpr char AAMP_DEFAULT_STYLE_FILENAME[] = "styles/default/style.uistyle";

constexpr int32 AAMP_MAX_WINDOW_SIZE = 16384;
constexpr uint32 AAMP_SMOKE_TEST_MIN_FRAMES = 2;
constexpr float32 AAMP_SMOKE_TEST_DEFAULT_SECONDS = 3.0f;
constexpr float32 AAMP_SMOKE_TEST_MAX_SECONDS = 3600.0f;

// Command-line switches
constexpr FCommandLineSwitchDef AAMP_SWITCH_BASEPATH = { 0, "basepath", "Set base path", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef AAMP_SWITCH_GPU_DRIVER = { 0, "gpu-driver", "Override the GPU driver class name", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef AAMP_SWITCH_GPU_VALIDATION = { 0, "gpu-validation", "GPU validation level, 0 = off, 1 = validation, 2 = extended validation", FCommandLineSwitchDef::REQUIRE_VALUE };
#ifdef A_ENABLE_PIPELINE_RECORD
constexpr FCommandLineSwitchDef AAMP_SWITCH_GPU_RECORD_PIPELINES = { 0, "gpu-record-pipelines", "Write the pipelines used back to the data directory", 0 };
#endif
constexpr FCommandLineSwitchDef AAMP_SWITCH_WIDTH = { 0, "width", "Override the window width", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_DISPLAY_SCALE = { 0, "display-scale", "Override the UI display scale (0.25 to 8)", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef AAMP_SWITCH_HEIGHT = { 0, "height", "Override the window height", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef AAMP_SWITCH_SMOKE_TEST = { 0, "smoke-test", "Run for N seconds (default 3) and exit without saving any state", FCommandLineSwitchDef::OPTIONAL_VALUE };
constexpr FCommandLineSwitchDef AAMP_SWITCH_SMOKE_TEST_SCREENSHOT = { 0, "smoke-test-screenshot", "Write a screenshot to this path before the smoke test exits, implies --smoke-test", FCommandLineSwitchDef::REQUIRE_VALUE };

// Audio drivers
const FStaticString g_aAudioDrivers[] = {
#if F_WITH_AUDIODRV_SDL
	"FAudioDriver_SDL",
#endif
#if F_WITH_AUDIODRV_MINIAUDIO
	"FAudioDriver_MiniAudio",
#endif
#if F_WITH_AUDIODRV_PORTAUDIO
	"FAudioDriver_PortAudio",
#endif
};

// GPU drivers
const FStaticString g_aGpuDrivers[] = {
#if F_WITH_GPUDRV_OPENGL
	"OpenGL3Drv", // Use OpenGL 3 for maximum compatibility
#endif
#if F_WITH_GPUDRV_VULKAN
	"VulkanDrv",
#endif
#if F_WITH_GPUDRV_SDL
	"SDLGpuDrv",
#endif
};

// ----------------------------------------------------------------
// Function:	GetPipelineRecordFile
// Description:	N/A
// ----------------------------------------------------------------
static FString GetPipelineRecordFile(const FGpuContext* pGpuContext)
{
	return FStringFormat("pipelines/%s.upipelines", pGpuContext->GetInfo().m_ShortName.GetPtr());
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
int AModulePlayerGuiApp::Initialize(int nArgs, const char** ppArgs, LOptions Options)
{
	// Allow mouse click events when focus clicking window
	Options.m_InputInstallFlags |= F_INPUT_INSTALL_FLAG_FOCUS_CLICKTHROUGH;

	// Let the screensaver and display sleep work while playing
	Options.m_bAllowScreenSaver = true;

	if (const int ReturnCode = LSuperClass::Initialize(nArgs, ppArgs, Options))
		return ReturnCode;

	if (!ParseTestSwitches())
		return 1;

	MountFileSystem();

	// Read preferences file
	if (!ReadPreferencesFile())
	{
		FLog::Error("Failed to read preferences file");
		return 1;
	}

	if (!CreateMainWindow())
		return 1;

	if (!LoadShaders())
		return 1;

	m_MainWindow->SetCallbacks(this);

	ReplayPipelines();
	StartPipelineRecord();
	CreateRenderResources();

	if (!CreateUserInterface())
		return 1;

	LoadPreferences();

	// Set default path
	m_MainFrame->SetDefaultOpenPath(m_Preferences.ReturnPropertyValue<FString>("DefaultPath", ""));

	// Apply preferences
	ApplyPreferences();

	// Show window
	m_MainWindow->Show();

	return 0;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::Finalize()
{
	LSuperClass::Finalize();

	SaveState();

	if (m_Player)
		m_Player->Stop();
	if (m_AudioDriver)
		m_AudioDriver->Uninstall();

	DestroyGraphics();
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::Update(const FStepInfo& StepInfo)
{
	LSuperClass::Update(StepInfo);

	const bool bFocus = m_MainWindow->HaveMouseFocus() || m_MainWindow->HaveKeyboardFocus();
	SetMaxFPS(bFocus ? m_MaxFPSInFocus : m_MaxFPSNotInFocus);

	if (m_AudioDriver)
		UpdateAutoVolume(StepInfo);

	m_MainFrame->UpdateApp(StepInfo);

	if (m_bSmokeTest)
		UpdateSmokeTest(StepInfo);
}

// ----------------------------------------------------------------
// Function:	Render
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::Render(FWindow* pWindow, const FStepInfo& StepInfo)
{
	FGpuContext* pGpuContext = pWindow->GetGpuContext();
	const ivec2 DrawableSize = pWindow->GetDrawableSize();
	if (DrawableSize.x == 0 || DrawableSize.y == 0)
		return;

	// Replace styles outside widget callbacks and before any layout or paint references are acquired
	if (m_bStyleChangePending)
	{
		m_bStyleChangePending = false;
		m_UserInterface->ReloadStyleSheet();
	}

	// Viewport
	FViewport Viewport(DrawableSize);
	Viewport.SetOrthographicProjection();

	// Update UI
	m_UserInterface->UpdateAndPaint(this, pWindow, m_Canvas.GetPtr(), Viewport.GetRect(), GetInputState(), StepInfo);

	// Grow the off-screen UI framebuffer in coarse steps and never shrink it, recreating it on every resize crashes GPU drivers during a live resize
	const ivec2 OldFramebufferSize = m_UIFramebuffer != nullptr ? m_UIFramebuffer->GetDimensions() : ivec2(0, 0);
	if (DrawableSize.x > OldFramebufferSize.x || DrawableSize.y > OldFramebufferSize.y)
	{
		const ivec2 NewFramebufferSize(FMax(OldFramebufferSize.x, FAlignUp(DrawableSize.x, 256)), FMax(OldFramebufferSize.y, FAlignUp(DrawableSize.y, 256)));
		m_UIFramebuffer.Reset(new FGpuFramebuffer);
		m_UIFramebuffer->Create(pGpuContext, NewFramebufferSize.x, NewFramebufferSize.y);
		m_UIFramebuffer->AttachTexture(F_GPU_TEXTURE_FORMAT_SRGB8_A8);
	}

	// Sync with previous frame
#if defined AAMP_USE_GPU_THREAD
	m_GpuThread.Wait();
#endif

	m_RenderContext->Clear();

	// Off-screen passes the canvas samples from, such as the pixel effect of the visualization
	m_MainFrame->RenderOffscreen(m_RenderContext.GetPtr(), 0, m_RenderUtil->GetUnitQuadGeometry());

	// Render canvas into framebuffer
	m_RenderContext->BeginRender(0, m_UIFramebuffer.GetPtr(), 0, F_GPU_LOAD_COLOR);
	m_RenderContext->PushViewport(&Viewport);
	m_Canvas->Render(m_RenderContext.GetPtr(), 0, 0);
	m_RenderContext->PopViewport();
	m_RenderContext->EndRender(0);

	// Blit framebuffer to swapchain
	const FGpuSwapchainDesc SwapchainDesc{ DrawableSize, FGpuSwapInterval::VSYNC };
	m_RenderContext->BeginRenderSwapchain(0, &SwapchainDesc);
	{
		// The framebuffer can be larger than the drawable, so only the part the canvas rendered to is sampled
		const ivec2 FramebufferSize = m_UIFramebuffer->GetDimensions();
		const float32 Hue = float32(m_Preferences.ReturnPropertyValue<int>("Hue") % 360) / 360.0f;
		const vec4* pUVScaleAndHue = m_RenderContext->Alloc<vec4>(float32(DrawableSize.x) / float32(FramebufferSize.x), float32(DrawableSize.y) / float32(FramebufferSize.y), Hue, 0.0f);

		FGpuGraphicsAttrib* pAttrib = m_RenderContext->AllocGraphicsAttrib();
		pAttrib->SetShader("blit");
		pAttrib->SetShaderConstants(0, pUVScaleAndHue, sizeof(vec4));
		pAttrib->SetVertexAttribUsageMask(F_GPU_VATTRIB_BIT_POSITION);
		pAttrib->SetTexture(0, m_UIFramebuffer->GetColorAttachment(0), pGpuContext->GetBuiltinSampler(F_GPU_SAMPLER_NEAREST));
		pAttrib->SetZTest(F_GPU_TEST_ALWAYS);
		pAttrib->SetZWrite(false);
		pAttrib->SetFaceCull(F_GPU_CULL_NONE);
		m_RenderContext->RenderGeometry(0, 200, pAttrib, m_RenderUtil->GetUnitQuadGeometry());
	}
	m_RenderContext->EndRender(0);
	m_RenderContext->EndFrame(0);

#if	defined AAMP_USE_GPU_THREAD
	m_RenderContext->SubmitPass(0, m_GpuThread);
#else
	m_RenderContext->SubmitPass(0);
#endif
}

// ----------------------------------------------------------------
// Function:	WaitForPresent
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::WaitForPresent()
{
#if defined AAMP_USE_GPU_THREAD
	m_GpuThread.Wait();
#endif
}

// ----------------------------------------------------------------
// Function:	OnInputEvent
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::OnInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	m_UserInterface->HandleInputEvent(InputState, InputEvent);
}

// ----------------------------------------------------------------
// Function:	OnWindowExposed
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::OnWindowExposed(FWindow*)
{
}

// ----------------------------------------------------------------
// Function:	OnWindowFocusChanged
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::OnWindowFocusChanged(FWindow* /*pWindow*/, bool /*bFocus*/)
{
	FSharedPtr<FWidget> FocusedWidget = m_UserInterface->GetFocusedWidget();
	if (FocusedWidget)
	{
		FSharedPtr<FMenu> Menu = FocusedWidget->FindParent<FMenu>();
		if (Menu)
			Menu->Close();
	}
}

// ----------------------------------------------------------------
// Function:	OnDropFile
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::OnDropFile(FWindow*, const FPath& File)
{
	m_UserInterface->HandleSystemDropFile(File);
}

// ----------------------------------------------------------------
// Function:	OnDropText
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::OnDropText(FWindow*, const FString& Text)
{
	m_UserInterface->HandleSystemDropText(Text);
}

// ----------------------------------------------------------------
// Function:	SetVolume
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::SetVolume(float32 Volume)
{
	m_Volume = FClamp01(Volume);

	ApplyVolume();
}

// ----------------------------------------------------------------
// Function:	ApplyInterpolation
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::ApplyInterpolation()
{
	// Currently interpolation can only be set after playback is started
	if (m_Player && m_Player->IsPlaying())
	{
		const FModuleSong* pSong = m_Player->GetSong();
		if (pSong)
			m_Player->SetInterpolation(GetInterpolation(*pSong));
	}
}

// ----------------------------------------------------------------
// Function:	GetInterpolation
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::GetInterpolation(const FModuleSong& Song) const
{
	// Global interpolation setting
	if (m_Preferences.ReturnPropertyValue<bool>("bDisableInterpolation"))
		return false;

	// Protracker specific interpolation setting for authentic Amiga sound
	if (Song.IsTracker(FModuleTracker::PROTRACKER) && m_Preferences.ReturnPropertyValue<bool>("bMOD_DisableInterpolation"))
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	SetPreferences
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::SetPreferences(const FPropertyMapStringKey& Preferences)
{
	const bool bStyleChanged = Preferences.ReturnPropertyValue<int>("Style") != m_Preferences.ReturnPropertyValue<int>("Style");
	m_Preferences = Preferences;
	if (bStyleChanged)
		m_Preferences.SetPropertyValue("Hue", 0);

	ApplyPreferences();
	SavePreferences();
}

// ----------------------------------------------------------------
// Function:	SavePreferences
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::SavePreferences()
{
	if (!m_bSmokeTest)
	{
		if (!FVirtualFileSystem::FileExists(AAMP_PREFERENCES_FILE))
			m_MainFrame->InvokeEvent("MainFrame:OnPreferencesCreated");

		FPropertyMapStringKey Preferences = m_Preferences;
		const int iStyle = Preferences.ReturnPropertyValue<int>("Style", 0);
		Preferences.SetPropertyValue("Style", m_Styles[iStyle >= 0 && iStyle < m_Styles.GetNum() ? iStyle : 0].m_Filename);
		FPropertyUtil::WriteText(A_PREFERENCES_FILE, Preferences);
	}
}

// ----------------------------------------------------------------
// Function:	ApplyPreferences
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::ApplyPreferences()
{
	m_bStyleChangePending = m_Preferences.ReturnPropertyValue<int>("Style") != m_iLoadedStyle;

	// Audio changes
	if (!ApplyAudioDriverChanges())
	{
		FLog::Error("Failed to initialize audio");
		return;
	}

	const auto bMono = m_Preferences.ReturnPropertyValue<bool>("bMono");
	const auto iLoopSong = m_Preferences.ReturnPropertyValue<int>("LoopSong");
	const auto Visualization = m_Preferences.ReturnPropertyValue<int>("Visualization");
	const auto ModFrequency = m_Preferences.ReturnPropertyValue<int>("MOD_Frequency");
	const auto ModStereoSeparation = m_Preferences.ReturnPropertyValue<int>("MOD_StereoSeparation");
	const auto bConvertS3MToIT = m_Preferences.ReturnPropertyValue<bool>("bS3M_ConvertToIT");
	const auto nDirectoryLevels = m_Preferences.ReturnPropertyValue<int>("DirectoryLevels", 1);

	CreateEffectChain();

	// Apply settings
	ApplyVolume();
	ApplyInterpolation();
	ApplyFrameRateLimiter();

	// Player preferences
	m_Player->SetMono(bMono);
	m_Player->SetLoopMode(FModuleLoopMode(iLoopSong));

	m_ModulePreferences.m_bNTSC = ModFrequency == 1;
	m_ModulePreferences.m_StereoSeparation = ModStereoSeparation * 10; // 0-10 in the preferences is 0-100 in the player
	m_ModulePreferences.m_bConvertS3MToIT = bConvertS3MToIT;

	// GUI preferences
	m_MainFrame->SetDisplayDirectoryLevels(nDirectoryLevels);
	m_MainFrame->GetPatternView()->SetHue(m_Preferences.ReturnPropertyValue<int>("Hue"));

	ApplyVisualization(Visualization);
}

// ----------------------------------------------------------------
// Function:	RestorePreferences
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::RestorePreferences()
{
	m_Preferences = m_DefaultPreferences;
}

// ----------------------------------------------------------------
// Function:	PopulateAudioAPIList
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::PopulateAudioAPIList(FArray<FString>& APIList) const
{
	if (m_AudioDriver)
	{
		const auto PlatformAPIs = m_AudioDriver->EnumerateAPI();

		APIList.PushBack("Auto");

		for (const auto& API : PlatformAPIs)
			APIList.PushBack(API.m_Name);
	}
	else
	{
		APIList = { "<error>" };
	}
}

// ----------------------------------------------------------------
// Function:	GetInstance
// Description:	N/A
// ----------------------------------------------------------------
AModulePlayerGuiApp& AModulePlayerGuiApp::GetInstance()
{
	static AModulePlayerGuiApp App;
	return App;
}

// ----------------------------------------------------------------
// Function:	CollectCommandLineDefs
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::CollectCommandLineDefs(FCommandLineDefCollector& rDefCollector) const
{
	return LSuperClass::CollectCommandLineDefs(rDefCollector) &&
		rDefCollector.AddSwitch(AAMP_SWITCH_BASEPATH) &&
		rDefCollector.AddSwitch(AAMP_SWITCH_GPU_DRIVER) &&
		rDefCollector.AddSwitch(AAMP_SWITCH_GPU_VALIDATION) &&
#ifdef A_ENABLE_PIPELINE_RECORD
		rDefCollector.AddSwitch(AAMP_SWITCH_GPU_RECORD_PIPELINES) &&
#endif
		rDefCollector.AddSwitch(AAMP_SWITCH_WIDTH) &&
		rDefCollector.AddSwitch(A_SWITCH_DISPLAY_SCALE) &&
		rDefCollector.AddSwitch(AAMP_SWITCH_HEIGHT) &&
		rDefCollector.AddSwitch(AAMP_SWITCH_SMOKE_TEST) &&
		rDefCollector.AddSwitch(AAMP_SWITCH_SMOKE_TEST_SCREENSHOT);
}

// ----------------------------------------------------------------
// Function:	MountFileSystem
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::MountFileSystem()
{
	const FCommandLine& CommandLine = GetCommandLine();
#ifdef A_ENABLE_PIPELINE_RECORD
	const bool bRecordPipelines = CommandLine.HasSwitch(AAMP_SWITCH_GPU_RECORD_PIPELINES);
#else
	const bool bRecordPipelines = false;
#endif

	FPath BasePath;
	FString BasePathString;
	if (CommandLine.GetSwitchValue(AAMP_SWITCH_BASEPATH, BasePathString))
		BasePath = FPath::ConstructDirectory(BasePathString);

	FVirtualFileSystem::Mount("", BasePath, bRecordPipelines);
	FVirtualFileSystem::MountSave("", "aamp");
	FVirtualFileSystem::MountArchive("", FPath::ConstructFilename("aamp.pk"));
}

// ----------------------------------------------------------------
// Function:	CreateMainWindow
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::CreateMainWindow()
{
	const FCommandLine& CommandLine = GetCommandLine();
	ivec2 WindowSize = m_Preferences.ReturnPropertyValue<ivec2>("WindowSize", ivec2(900, 400));
	if (m_WindowSizeOverride.x > 0)
		WindowSize.x = m_WindowSizeOverride.x;
	if (m_WindowSizeOverride.y > 0)
		WindowSize.y = m_WindowSizeOverride.y;

	const ivec2 WindowPosition = m_Preferences.ReturnPropertyValue<ivec2>("WindowPosition", ivec2(-1, -1));
	const bool bWindowSizeOverridden = m_WindowSizeOverride.x != 0 || m_WindowSizeOverride.y != 0;
	const bool bWindowMaximized = m_Preferences.ReturnPropertyValue<bool>("bWindowMaximized", false) && !bWindowSizeOverridden;

	int iGpuDriver = m_Preferences.ReturnPropertyValue<int>("GpuDriver", 0);
	FString GpuDriverName;
	FString GpuDriverOverride;

	int32 ValidationLevel = 0;
#ifdef F_DEBUG
	ValidationLevel = 1;
#endif
	if (!CommandLine.ParseSwitchValue(AAMP_SWITCH_GPU_VALIDATION, ValidationLevel, 0, 2))
		return false;

	const bool bGpuDriverOverridden = CommandLine.GetSwitchValue(AAMP_SWITCH_GPU_DRIVER, GpuDriverOverride);

	if (bGpuDriverOverridden)
	{
		FLog::Info("Driver overridden to '%s'", GpuDriverOverride.GetPtr());
		GpuDriverName = GpuDriverOverride;
	}
	else
	{
		// Fallback to OpenGL3Drv if invalid index is stored in the preferences, an explicit override is left to fail
		if (iGpuDriver < 0 || iGpuDriver >= F_ARRAY_LENGTH(g_aGpuDrivers))
		{
			iGpuDriver = 0;
			m_Preferences.SetPropertyValue("GpuDriver", iGpuDriver);
			FLog::Warning("Invalid GPU driver selected, reverting to default");
		}

		GpuDriverName = g_aGpuDrivers[iGpuDriver];
	}

	FGpuContextDesc GpuContextDesc;
	GpuContextDesc.m_ApplicationName = "aamp";
	GpuContextDesc.m_SwapInterval = FGpuSwapInterval::VSYNC;
	GpuContextDesc.m_ValidationLevel = ValidationLevel;
	GpuContextDesc.m_nExpectedDrawsPerFrame = 256;
	GpuContextDesc.m_bFavorDiscreteGPU = false;

	FWindowDesc WindowDesc;
	WindowDesc.m_Size = WindowSize;
	WindowDesc.m_Position = WindowPosition;
	WindowDesc.m_Caption = "aamp " AAMP_VERSION;
	WindowDesc.m_bHidden = true;
	WindowDesc.m_bCentered = WindowPosition.x < 0 || WindowPosition.y < 0;
	WindowDesc.m_bMaximized = bWindowMaximized;
	WindowDesc.m_bResizeable = true;
	WindowDesc.m_bResizeContent = true;
	WindowDesc.m_Icon.Read("app/icon.png");

	if (TryCreateMainWindow(GpuDriverName, WindowDesc, GpuContextDesc))
		return true;

	// Fallback to OpenGL3Drv if the preferred driver failed to initialize
	if (bGpuDriverOverridden || iGpuDriver == 0)
		return false;

	iGpuDriver = 0;
	m_Preferences.SetPropertyValue("GpuDriver", iGpuDriver);
	FLog::Warning("Failed to initialize %s, falling back to OpenGL3Drv", GpuDriverName.GetPtr());

	return TryCreateMainWindow(g_aGpuDrivers[iGpuDriver].GetPtr(), WindowDesc, GpuContextDesc);
}

// ----------------------------------------------------------------
// Function:	TryCreateMainWindow
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::TryCreateMainWindow(const FString& ClassName, FWindowDesc& rWindowDesc, FGpuContextDesc& rGpuContextDesc)
{
	rGpuContextDesc.m_ClassName = ClassName;

	m_GpuContext.Reset(FSafeCast<FGpuContext>(FClassFactory::CreateRaw(ClassName)));
	if (m_GpuContext == nullptr)
		return false;

	rWindowDesc.m_pGpuContext = m_GpuContext.GetPtr();
	m_MainWindow = CreateWindow(rWindowDesc);
	if (m_MainWindow == nullptr)
	{
		m_GpuContext.Reset();
		return false;
	}

	if (!m_GpuContext->Create(m_MainWindow.GetPtr(), rGpuContextDesc))
	{
		m_MainWindow.Reset();
		m_GpuContext.Reset();
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadShaders
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::LoadShaders()
{
	FArray<FGpuShaderBinary> Shaders;
	for (const FPath& ShaderFile : FVirtualFileSystem::CollectFiles("shaders/*.fshaderbin"))
	{
		FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(ShaderFile);
		FGpuShaderBinary Shader;
		if (Reader != nullptr)
			*Reader >> Shader;

		if (Reader == nullptr || !Reader->IsReady())
		{
			FLog::Error("Failed to load precompiled shader '%s'", ShaderFile.GetPtr());
			return false;
		}

		Shaders.PushBack(FMove(Shader));
	}

	if (Shaders.GetNum() == 0)
	{
		FLog::Error("No precompiled shaders found");
		return false;
	}

	// Commit the shaders while the main thread still holds the context, the pipeline record resolves its descriptors through them
	for (FGpuShaderBinary& Shader : Shaders)
		m_MainWindow->GetGpuContext()->StageShaderBinary(FMove(Shader));

	m_MainWindow->GetGpuContext()->CommitShaderBinaries();

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateRenderResources
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::CreateRenderResources()
{
	// Create render context
	m_RenderContext.Reset(new FRenderContext);
	m_RenderContext->Create(m_MainWindow->GetGpuContext(), F_KIBIBYTES(512), F_KIBIBYTES(512), F_KIBIBYTES(256), nullptr);
	m_RenderContext->DeclarePass(0, "UI", 512, false);

	// Create render utilities (before GPU thread deactivates context)
	m_RenderUtil.Reset(new FRenderUtil(m_MainWindow->GetGpuContext()));

	// Create render thread
#if defined AAMP_USE_GPU_THREAD
	m_MainWindow->GetGpuContext()->Deactivate();
	m_GpuThread.Create();
#endif
}

// ----------------------------------------------------------------
// Function:	CreateUserInterface
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::CreateUserInterface()
{
	FGpuContext* pGpuContext = m_MainWindow->GetGpuContext();

	FPropertyMapStringKey MainFrameLayout;
	if (!LoadPropertyMap("layout/main.ui", MainFrameLayout))
		return false;

	// The canvas owns the text processor the style sheet loads its fonts through, so it comes first
	m_Canvas.Reset(new FCanvas(pGpuContext, 1024));
	m_UserInterface.Reset(new FUserInterface);
	m_UserInterface->SetDisplayScaleOverride(m_DisplayScaleOverride);

	if (!m_UserInterface->Initialize(m_MainWindow.GetPtr(), &m_Canvas->GetTextProcessor(), FDelegateFactory::Create<&LThisClass::LoadStyleSheet>(this)))
		return false;

	LoadUserLayout();

	m_MainFrame = m_UserInterface->InstanceLayout(MainFrameLayout);
	if (!m_MainFrame)
	{
		FLog::Error("Failed to create mainframe");
		return false;
	}

	m_MainFrame->Initialize(this);
	m_MainFrame->OnInitializeGPU(pGpuContext);
	m_UserInterface->SetRootWidget(m_MainFrame);

	LoadLayouts();

	return true;
}

// ----------------------------------------------------------------
// Function:	SaveState
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::SaveState()
{
	if (m_MainWindow == nullptr)
		return;

	// A window size from the command line is not what the user chose, so the window geometry is left as it was saved
	if (m_WindowSizeOverride.x == 0 && m_WindowSizeOverride.y == 0)
	{
		m_Preferences.SetPropertyValue("WindowSize", m_MainWindow->GetNormalSize());
		m_Preferences.SetPropertyValue("WindowPosition", m_MainWindow->GetNormalPosition());
		m_Preferences.SetPropertyValue("bWindowMaximized", m_MainWindow->IsMaximized());
	}

	m_Preferences.SetPropertyValue("DefaultPath", m_MainFrame->GetDefaultOpenPath());

	SavePreferences();
	SaveUserLayout();
}

// ----------------------------------------------------------------
// Function:	DestroyGraphics
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::DestroyGraphics()
{
	m_GpuThread.Terminate();

	// The GPU thread released the context when it terminated, so teardown takes it over
	if (m_MainWindow != nullptr && m_MainWindow->GetGpuContext() != nullptr)
	{
		FGpuContext* pGpuContext = m_MainWindow->GetGpuContext();
		pGpuContext->Activate();
		pGpuContext->WaitForGpuIdle();

		StopPipelineRecord();
	}

	// The user interface outlives the context, so the widgets free their GPU resources here
	if (m_MainFrame != nullptr)
	{
		m_MainFrame->OnShutdownGPU();
		m_MainFrame.Reset();
	}

	m_UIFramebuffer.Reset();
	m_RenderUtil.Reset();
	m_Canvas.Reset();
	m_StyleSheet.Reset();
	m_RenderContext.Reset();

	// Destroy the context after the resources released through it and before the window it renders to
	if (m_GpuContext)
	{
		m_GpuContext->Destroy();
		m_GpuContext.Reset();
	}

	m_MainWindow.Reset();
	m_UserInterface.Reset();
}

// ----------------------------------------------------------------
// Function:	ParseTestSwitches
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::ParseTestSwitches()
{
	const FCommandLine& CommandLine = GetCommandLine();

	int32 Width = 0;
	int32 Height = 0;
	if (!CommandLine.ParseSwitchValue(AAMP_SWITCH_WIDTH, Width, 1, AAMP_MAX_WINDOW_SIZE) || !CommandLine.ParseSwitchValue(AAMP_SWITCH_HEIGHT, Height, 1, AAMP_MAX_WINDOW_SIZE))
		return false;

	m_WindowSizeOverride = ivec2(Width, Height);
	if (!CommandLine.ParseSwitchValue(A_SWITCH_DISPLAY_SCALE, m_DisplayScaleOverride, 0.25f, 8.0f))
		return false;

	m_SmokeTestSeconds = AAMP_SMOKE_TEST_DEFAULT_SECONDS;
	if (!CommandLine.ParseSwitchValue(AAMP_SWITCH_SMOKE_TEST, m_SmokeTestSeconds, 0.0f, AAMP_SMOKE_TEST_MAX_SECONDS))
		return false;

	const bool bScreenshot = CommandLine.GetSwitchValue(AAMP_SWITCH_SMOKE_TEST_SCREENSHOT, m_SmokeTestScreenshot);
	if (bScreenshot && m_SmokeTestScreenshot.IsEmpty())
	{
		FLog::Error("--%s needs a path", AAMP_SWITCH_SMOKE_TEST_SCREENSHOT.m_pLongName);
		return false;
	}

	m_bSmokeTest = bScreenshot || CommandLine.HasSwitch(AAMP_SWITCH_SMOKE_TEST);
	if (m_bSmokeTest)
	{
		m_SmokeTestLogScope.Reset(new FScopeLogger(&m_SmokeTestLog));
		FLog::Print("[SmokeTest] Enabled, exits after %g seconds\n", float64(m_SmokeTestSeconds));
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	UpdateSmokeTest
// Description:	Runs before the frame is rendered, so the previous frame has been submitted and the screenshot is read between frames
// ----------------------------------------------------------------
void AModulePlayerGuiApp::UpdateSmokeTest(const FStepInfo& StepInfo)
{
	if (StepInfo.GetElapsed() < FDuration::FromSecondsF64(m_SmokeTestSeconds) || StepInfo.GetFrame() < AAMP_SMOKE_TEST_MIN_FRAMES)
		return;

	// The screenshot is written even when errors were logged, since it shows what went wrong
	if (!m_SmokeTestScreenshot.IsEmpty())
	{
		if (TakeScreenshot(m_SmokeTestScreenshot))
			FLog::Print("[SmokeTest] Screenshot saved to '%s'\n", m_SmokeTestScreenshot.GetPtr());
		else
			FLog::Error("[SmokeTest] Failed to write screenshot '%s'", m_SmokeTestScreenshot.GetPtr());
	}

	const int nErrors = m_SmokeTestLog.GetNumErrors();
	if (nErrors == 0)
	{
		FLog::Print("SmokeTest completed, terminating\n");
		Terminate(0);
	}
	else
	{
		FLog::Print("[SmokeTest] Failed, %d errors were logged\n", nErrors);
		Terminate(1);
	}
}

// ----------------------------------------------------------------
// Function:	TakeScreenshot
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::TakeScreenshot(const FString& Filename)
{
	if (m_UIFramebuffer == nullptr)
		return false;

#if defined AAMP_USE_GPU_THREAD
	FGpuThread* pGpuThread = &m_GpuThread;
#else
	FGpuThread* pGpuThread = nullptr;
#endif

	// The framebuffer is larger than the window in coarse steps, only the part the canvas rendered to is the window
	const ivec2 DrawableSize = m_MainWindow->GetDrawableSize();
	// A minimized window has no drawable area, and a KeepSize of 0 would read the whole framebuffer
	if (DrawableSize.x <= 0 || DrawableSize.y <= 0)
		return false;

	FBitmap Screenshot;
	if (!FRenderUtil::ReadbackTextureBlocking(m_MainWindow->GetGpuContext(), pGpuThread, m_UIFramebuffer->GetColorAttachment(0), Screenshot, DrawableSize))
		return false;

	// The alpha the interface leaves in the framebuffer is not part of what the window shows
	uint8* pData = static_cast<uint8*>(Screenshot.GetDataPtr());
	for (int y = 0; y < Screenshot.GetHeight(); y++)
	{
		uint8* pPixel = pData + y * Screenshot.GetPitch();
		for (int x = 0; x < Screenshot.GetWidth(); x++, pPixel += 4)
			pPixel[3] = 255;
	}

	return Screenshot.Write(Filename);
}

// ----------------------------------------------------------------
// Function:	ReadPreferencesFile
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::ReadPreferencesFile()
{
	// Read template
	if (!LoadPropertyMap("preferences_template.upf", m_PreferencesTemplate))
		return false;

	if (!DiscoverStyles())
		return false;

	// Read preferences
	if (!FVirtualFileSystem::FileExists(AAMP_PREFERENCES_FILE))
		return true;

	if (!FPropertyUtil::ParseText(A_PREFERENCES_FILE, m_Preferences))
		return false;

	const FString StyleFile = m_Preferences.ReturnPropertyValue<FString>("Style", AAMP_DEFAULT_STYLE_FILENAME);
	const FValidatedIndex StyleIndex = m_Styles.Find([&StyleFile](const LStyle& Style) { return Style.m_Filename == StyleFile; });
	if (!StyleIndex.IsValid())
		FLog::Warning("Style '%s' is unavailable, reverting to default", StyleFile.GetPtr());

	m_Preferences.SetPropertyValue("Style", StyleIndex.GetValueOr(0));

	return true;
}

// ----------------------------------------------------------------
// Function:	DiscoverStyles
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::DiscoverStyles()
{
	m_Styles.Clear();

	for (const FPath& Filename : FVirtualFileSystem::CollectGlob("styles/*/style.uistyle"))
	{
		FPropertyMapStringKey Properties;
		if (!LoadPropertyMap(Filename, Properties))
		{
			FLog::Warning("Failed to discover style '%s'", Filename.GetPtr());
			continue;
		}

		LStyle Style;
		if (!Properties.GetPropertyValue("Name", Style.m_Name) || Style.m_Name.IsEmpty())
		{
			FLog::Warning("Style '%s' has no name", Filename.GetPtr());
			continue;
		}

		Style.m_Filename = Filename.GetPosixString();
		m_Styles.PushBack(FMove(Style));
	}

	m_Styles.Sort([](const LStyle& A, const LStyle& B, void*)
	{
		const bool bDefaultA = A.m_Filename == AAMP_DEFAULT_STYLE_FILENAME;
		const bool bDefaultB = B.m_Filename == AAMP_DEFAULT_STYLE_FILENAME;

		if (bDefaultA != bDefaultB)
			return bDefaultA;
		const int NameOrder = A.m_Name.CompareCaseInsensitive(B.m_Name);
		return NameOrder != 0 ? NameOrder < 0 : A.m_Filename < B.m_Filename;
	});

	if (m_Styles.IsEmpty() || m_Styles[0].m_Filename != AAMP_DEFAULT_STYLE_FILENAME)
	{
		FLog::Error("Default style is unavailable");
		return false;
	}

	for (auto It = m_PreferencesTemplate.GetIterator(); It.IsValid(); ++It)
	{
		if (!It->IsMap())
			continue;

		FPropertyMapStringKey& Template = It->GetMap();
		if (Template.ReturnPropertyValue<FString>("Key", "") == "Style")
		{
			using LValue = FPropertyMapStringKey::LValueType;
			LValue* pValues = new LValue[m_Styles.GetNum()];
			for (int iStyle = 0; iStyle < m_Styles.GetNum(); iStyle++)
			{
				FProperty* pName = new FProperty;
				pName->SetValue(m_Styles[iStyle].m_Name);
				pValues[iStyle] = LValue(pName);
			}
			Template.GetMap("Widget").SetArray("Values", pValues, m_Styles.GetNum());

			return true;
		}
	}

	FLog::Error("Style preference is missing from the template");
	return false;
}

// ----------------------------------------------------------------
// Function:	LoadPreferences
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::LoadPreferences()
{
	// Generate default preferences
	FSharedPtr<FPropertyGrid> PreferencesWidget = FWidget::New<FPropertyGrid>(m_UserInterface.GetPtr());
	PreferencesWidget->Create(m_PreferencesTemplate, FPropertyMapStringKey());
	m_DefaultPreferences = PreferencesWidget->GetFinalProperties();

	// The preferences file was read by Initialize, verify that the VERSION key is intact, if it is not we can't trust this data
	if (!m_Preferences.IsKeyUsed("Version") || m_Preferences.GetProperty("Version").GetType() != FProperty::T_INT32)
		RestorePreferences();

	// Merge with default properties
	m_Preferences.Join(m_DefaultPreferences);

	// Verify important properties
	if (!VerifyPreferences())
		RestorePreferences();

	SavePreferences();
}

// ----------------------------------------------------------------
// Function:	VerifyPreferences
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::VerifyPreferences()
{
	// Check version
	if (m_DefaultPreferences.ReturnPropertyValue<int>("Version") != m_Preferences.ReturnPropertyValue<int>("Version"))
		return false;

	// Verify audio driver index
	const uint iAudioDriver = m_Preferences.ReturnPropertyValue<int>("AudioDriver");
	if (iAudioDriver >= F_ARRAY_LENGTH(g_aAudioDrivers))
		return false;

	// Verify GPU driver index
	const uint iGpuDriver = m_Preferences.ReturnPropertyValue<int>("GpuDriver");
	if (iGpuDriver >= F_ARRAY_LENGTH(g_aGpuDrivers))
		return false;

	// Verify loop mode
	const uint iLoopSong = m_Preferences.ReturnPropertyValue<int>("LoopSong");
	if (iLoopSong > 2)
		return false;

	// Verify stereo separation in the 0-10 preference scale
	const uint ModStereoSeparation = m_Preferences.ReturnPropertyValue<int>("MOD_StereoSeparation");
	if (ModStereoSeparation > 10)
		return false;

	// Verify decode buffer size
	const uint DecodeBufferSize = m_Preferences.ReturnPropertyValue<int>("DecodeBufferSize");
	if (DecodeBufferSize < 250 || DecodeBufferSize > 10000)
		return false;

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateEffectChain
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::CreateEffectChain()
{
	FAudioMixer& rMixer = m_AudioDriver->GetMixer();

	m_SpectrumAnalyzerDSP = rMixer.CreateDSP<FMixerDSP_SpectrumAnalyzer>(FMixerDSP_SpectrumAnalyzer::PRESET_DETAILED);
	m_SpectrumAnalyzerDSP->SetEnabled(false);
	m_VolumeDSP = rMixer.CreateDSP<FMixerDSP_ChannelGain>();
	m_LimiterDSP = rMixer.CreateDSP<FMixerDSP_Limiter>(AAMP_LIMITER_THRESHOLD, AAMP_LIMITER_RELEASE_TIME);

	rMixer.GetMasterSubmixVoice().SetDSP(rMixer.CreateDSP<FMixerDSP_Chain>(FArray<FSharedPtr<FMixerDSP>>{m_SpectrumAnalyzerDSP, m_VolumeDSP, m_LimiterDSP}));
}

// ----------------------------------------------------------------
// Function:	ApplyVolume
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::ApplyVolume()
{
	if (m_AudioDriver && m_Player && m_DecoderVoiceGroup)
	{
		m_Player->SetVolumeDB(AAMP_HEADROOM_MODULE_DB);
		m_DecoderVoiceGroup->SetVolumeDB(AAMP_HEADROOM_DECODER_DB);
		m_VolumeDSP->SetAllChannels(FMath::Square(m_Volume));
	}
}

// ----------------------------------------------------------------
// Function:	ApplyFrameRateLimiter
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::ApplyFrameRateLimiter()
{
	float32 DisplayRefreshRate = 60.0f;
	for (int i = 0; i < GetDisplayCount(); i++)
		DisplayRefreshRate = FMax(DisplayRefreshRate, GetDisplayProperties(i).m_RefreshRate);

	const auto bReducedFPS = m_Preferences.ReturnPropertyValue<bool>("bReducedFPS");
	const int DesiredFPS = int(FMath::Ceil(DisplayRefreshRate));

	m_MaxFPSInFocus = DesiredFPS;
	m_MaxFPSNotInFocus = bReducedFPS ? 30 : DesiredFPS;
}

// ----------------------------------------------------------------
// Function:	ApplyVisualization
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::ApplyVisualization(int Visualization)
{
	APatternView* pPatternView = m_MainFrame->GetPatternView();
	pPatternView->SetSpectrumAnalyzer(m_SpectrumAnalyzerDSP.GetPtr());
	switch (Visualization)
	{
		case 0: pPatternView->SetVisualization(AVisualization::OFF); break;
		case 1: pPatternView->SetVisualization(AVisualization::LEVELS); break;
		case 2: pPatternView->SetVisualization(AVisualization::LEVELS_WITH_PEAK); break;
		case 3: pPatternView->SetVisualization(AVisualization::SPECTRUM); break;
		case 4: pPatternView->SetVisualization(AVisualization::SPECTRUM_WITH_PEAK); break;
		case 5: pPatternView->SetVisualization(AVisualization::STRIPE); break;
		case 6: pPatternView->SetVisualization(AVisualization::FIRE_LEVELS); break;
		case 7: pPatternView->SetVisualization(AVisualization::FIRE_SPECTRUM); break;
		case 8: pPatternView->SetVisualization(AVisualization::WATERFALL_LEVELS); break;
		case 9: pPatternView->SetVisualization(AVisualization::WATERFALL_SPECTRUM); break;
	}
}

// ----------------------------------------------------------------
// Function:	ApplyAudioDriverChanges
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::ApplyAudioDriverChanges()
{
	const auto DecodeBufferSize = m_Preferences.ReturnPropertyValue<int>("DecodeBufferSize");
	const auto iAudioDriver = m_Preferences.ReturnPropertyValue<int>("AudioDriver");
	const auto iAudioRate = m_Preferences.ReturnPropertyValue<int>("SampleRate");
	auto iAudioAPI = m_Preferences.ReturnPropertyValue<int>("API");

	if (m_AudioDriver != nullptr)
	{
		if (iAudioDriver != m_iLastAudioDriver)
		{
			// The platform APIs belong to the driver so switching drivers resets the API
			iAudioAPI = 0;
			m_Preferences.SetPropertyValue("API", 0);
		}
		else if (iAudioAPI == m_iLastAudioAPI && iAudioRate == m_iLastAudioRate && DecodeBufferSize == m_LastDecodeBufferSize)
		{
			// Nothing changed
			return true;
		}
	}

	// Notify mainframe that audio is shutting down
	m_MainFrame->OnShutdownAudio();

	// Delete all voice before deleting the audio driver
	m_SpectrumAnalyzerDSP.Reset();
	m_VolumeDSP.Reset();
	m_LimiterDSP.Reset();
	m_DecoderVoiceGroup.Reset();
	m_Player.Reset();

	// Create audio driver
	const int aSampleRates[] = { F_AUDIO_DEFAULT_RATE, 44100, 48000, 96000, 192000 };

	m_AudioDriver = FClassFactory::Create(g_aAudioDrivers[iAudioDriver]);
	if (m_AudioDriver == nullptr)
		return false;

	FAudioInitInfo AudioInitInfo;
	if (iAudioRate >= 0 && iAudioRate < F_ARRAY_LENGTH(aSampleRates))
		AudioInitInfo.m_SampleRate = aSampleRates[iAudioRate];

	FString AudioApiName;
	if (iAudioAPI > 0)
	{
		const auto PlatformAPIs = m_AudioDriver->EnumerateAPI();

		if (PlatformAPIs.IsValidIndex(iAudioAPI - 1))
		{
			AudioInitInfo.m_PlatformAPI = PlatformAPIs[iAudioAPI - 1].m_PlatformAPI;
			AudioApiName = PlatformAPIs[iAudioAPI - 1].m_Name;
		}
		else
		{
			iAudioAPI = 0;
			m_Preferences.SetPropertyValue("API", 0);
		}
	}

	if (!m_AudioDriver->Install(AudioInitInfo))
	{
		m_AudioDriver.Reset();
		return false;
	}

	// Remember what is applied, after the driver exists
	m_iLastAudioDriver = iAudioDriver;
	m_iLastAudioAPI = iAudioAPI;
	m_iLastAudioRate = iAudioRate;
	m_LastDecodeBufferSize = DecodeBufferSize;

	// Create decoder
	FAudioMixer& rMixer = m_AudioDriver->GetMixer();
	FAudioDecodeBuffer::SetGlobalDecodeBufferSize(DecodeBufferSize);
	m_DecoderVoiceGroup = rMixer.GetMasterSubmixVoice().CreateVoices<FAudioDecoderVoice>(1);

	// Create replayer
	m_Player.Reset(new FModuleAudioPlayer(rMixer.GetMasterSubmixVoice()));
	m_Player->SetVisualize(true);

	// Initialize mainframe audio
	m_MainFrame->OnInitializeAudio(m_AudioDriver.GetPtr(), m_Player.GetPtr(), &m_DecoderVoiceGroup->GetVoice(0), AudioApiName);

	return true;
}

// ----------------------------------------------------------------
// Function:	UpdateAutoVolume
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::UpdateAutoVolume(const FStepInfo& StepInfo)
{
	static const float32 Threshold = FAudioUtil::ConvertdB2Linear(-0.01f);
	const float32 LimiterGainReduction = m_LimiterDSP->GetGainReduction();

	if (LimiterGainReduction < Threshold)
	{
		// Reduce volume if auto volume is enabled and we are hitting the limiter threshold
		const auto bAutoVolume = m_Preferences.ReturnPropertyValue<bool>("bAutoVolume");
		if (bAutoVolume)
		{
			const float32 DeltaTime = StepInfo.GetDeltaTime32();
			const float32 LimiterReleaseTime = m_LimiterDSP->GetReleaseTime();
			const float32 LimiterGainReductionDB = FAudioUtil::ConvertLinear2dB(LimiterGainReduction);
			const float32 VolumeDB = FAudioUtil::ConvertLinear2dB(FMath::Square(m_Volume));
			const float32 ReductionDB = -LimiterGainReductionDB * FClamp(DeltaTime / LimiterReleaseTime, 0.0f, 1.0f);
			const float32 ReducedVolumeDB = VolumeDB - ReductionDB;
			const float32 ReducedVolume = FMath::Sqrt(FAudioUtil::ConvertdB2Linear(ReducedVolumeDB));

			SetVolume(ReducedVolume);
		}

		// Update UI
		m_MainFrame->NotifyAudioClipping(m_Volume);
	}
}

// ----------------------------------------------------------------
// Function:	ReplayPipelines
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::ReplayPipelines()
{
	FGpuContext* pGpuContext = m_MainWindow->GetGpuContext();
	FGpuPipelineRecord Record(pGpuContext);

	FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(GetPipelineRecordFile(pGpuContext));
	if (Reader != nullptr && F_VERIFY(Record.Read(*Reader)))
		pGpuContext->ReplayPipelines(Record);
}

// ----------------------------------------------------------------
// Function:	StartPipelineRecord
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::StartPipelineRecord()
{
#ifdef A_ENABLE_PIPELINE_RECORD
	const FCommandLine& CommandLine = GetCommandLine();
	const bool bRecordPipelines = CommandLine.HasSwitch(A_SWITCH_GPU_RECORD_PIPELINES);

	if (bRecordPipelines)
	{
		FGpuContext* pGpuContext = m_MainWindow->GetGpuContext();
		pGpuContext->StartPipelineRecord();
	}
#endif
}

// ----------------------------------------------------------------
// Function:	StopPipelineRecord
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::StopPipelineRecord()
{
#ifdef A_ENABLE_PIPELINE_RECORD
	const FCommandLine& CommandLine = GetCommandLine();
	const bool bRecordPipelines = CommandLine.HasSwitch(A_SWITCH_GPU_RECORD_PIPELINES);
	if (!bRecordPipelines)
		return;

	FGpuContext* pGpuContext = m_MainWindow->GetGpuContext();
	const FGpuPipelineRecord Record = pGpuContext->StopPipelineRecord();
	if (Record.IsEmpty())
		return;

	const FString Filename = GetPipelineRecordFile(pGpuContext);
	FUniquePtr<FWriter> Writer = FVirtualFileSystem::OpenWrite(Filename);

	if (Writer != nullptr && Record.Write(*Writer))
	{
		FLog::Info("Wrote %d recorded pipeline(s) to '%s'", Record.GetRecordedGraphicsDescs().GetNum(), Filename.GetPtr());
	}
	else
	{
		FLog::Error("Failed to write pipeline record '%s'", Filename.GetPtr());
		Writer.Reset();
		FVirtualFileSystem::DeleteFile(Filename);
	}
#endif
}

// ----------------------------------------------------------------
// Function:	LoadStyleSheet
// Description:	Style sheet loader invoked by FUserInterface, initially, on a style change and whenever the display scale changes
// ----------------------------------------------------------------
FStyleSheet* AModulePlayerGuiApp::LoadStyleSheet(float32 DisplayScale)
{
	// The first load runs before the preferences are merged with the defaults, so the style can be missing
	int iStyle = m_Preferences.ReturnPropertyValue<int>("Style", 0);
	if (iStyle < 0 || iStyle >= m_Styles.GetNum())
	{
		iStyle = 0;
		m_Preferences.SetPropertyValue("Style", iStyle);
		FLog::Warning("Invalid style selected, reverting to default");
	}

	FStyleSheet::LBitmapLoader BitmapLoader = FDelegateFactory::Create<&LThisClass::LoadBitmap>(this);
	FStyleSheet::LTypeFaceLoader TypeFaceLoader = FDelegateFactory::Create<&LThisClass::LoadTypeFace>(this);

	// Loaded aside so a failed reload keeps the sheet the interface is already running on
	FUniquePtr<FStyleSheet> StyleSheet(new FStyleSheet);
	if (!StyleSheet->Load(m_MainWindow->GetGpuContext(), m_Styles[iStyle].m_Filename, BitmapLoader, TypeFaceLoader, DisplayScale))
	{
		FLog::Error("Failed to load style sheet");
		return nullptr;
	}

	// Previous GPU commands can still refer to the old brush atlas
#if defined AAMP_USE_GPU_THREAD
	m_GpuThread.Wait();
#endif

	m_StyleSheet = FMove(StyleSheet);
	m_iLoadedStyle = iStyle;

	return m_StyleSheet.GetPtr();
}

// ----------------------------------------------------------------
// Function:	LoadLayouts
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::LoadLayouts()
{
	const auto Files = FVirtualFileSystem::CollectFiles("layout/persistent/*.ui");
	for (const auto& File : Files)
		F_VERIFY(m_UserInterface->LoadLayout(File));
}

// ----------------------------------------------------------------
// Function:	LoadBitmap
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::LoadBitmap(const FString& Filename, FBitmap& rBitmap)
{
	FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(Filename);
	if (Reader)
		return rBitmap.Read(Reader);

	return false;
}

// ----------------------------------------------------------------
// Function:	LoadTypeFace
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<const FTypeFace> AModulePlayerGuiApp::LoadTypeFace(const FString& Name)
{
	FSharedPtr<FTypeFace> TypeFace = FClassFactory::Create<FTypeFace>();
	FUniquePtr<FReader> Reader = FVirtualFileSystem::OpenRead(Name);
	if (Reader && TypeFace->Load(Reader))
		return TypeFace;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	LoadPropertyMap
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::LoadPropertyMap(const FString& Filename, FPropertyMapStringKey& rPropertyMap)
{
	return FPropertyUtil::ParseText(Filename, rPropertyMap);
}

// ----------------------------------------------------------------
// Function:	LoadUserLayout
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::LoadUserLayout()
{
	FPropertyMapStringKey UISettings;
	FPropertyUtil::ParseText(AAMP_UI_SETTINGS_FILE, UISettings);
	m_UserInterface->SetUserSettings(UISettings);
}

// ----------------------------------------------------------------
// Function:	SaveUserLayout
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::SaveUserLayout()
{
	// A smoke test must not change what the user has saved
	if (!m_bSmokeTest)
	{
		FPropertyMapStringKey UISettings;
		m_UserInterface->CollectUserSettings(UISettings);
		FPropertyUtil::WriteText(AAMP_UI_SETTINGS_FILE, UISettings);
	}
}

// ----------------------------------------------------------------
// Function:	FMain
// Description:	N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	return AModulePlayerGuiApp::GetInstance().Main(nArgs, ppArgs);
}
