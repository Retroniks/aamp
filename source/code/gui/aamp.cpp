// ----------------------------------------------------------------
// File: aamp.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/system/system.h>
#include <framework/base/text/commandline.h>
#include <framework/ui/classlink.h>
#include <framework/ui/widget/ui_menu.h>
#include <framework/ui/widget/ui_propertygrid.h>
#include <framework/ui/extended/ui_messagebox.h>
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

F_APPLICATION_IDENTITY("", "aamp");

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

// File paths
const FPath A_PREFERENCES_FILE = FPath::ConstructFilename("save:/preferences.upf");
const FPath A_UI_SETTINGS_FILE = FPath::ConstructFilename("save:/layout.upf");

// Window constants
constexpr ivec2 A_INITIAL_WINDOW_SIZE = ivec2(1152, 648);
constexpr int A_MAX_WINDOW_SIZE = 16384;
constexpr int A_MAX_DISPLAY_SCALE = 3;

// Smoke test constants
constexpr uint32 A_SMOKE_TEST_MIN_FRAMES = 2;
constexpr float32 A_SMOKE_TEST_DEFAULT_SECONDS = 3.0f;
constexpr float32 A_SMOKE_TEST_MAX_SECONDS = 3600.0f;

// Command-line switches
constexpr FCommandLineSwitchDef A_SWITCH_WIDTH = { 0, "width", "Override the window width", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_HEIGHT = { 0, "height", "Override the window height", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_DISPLAY_SCALE = { 0, "display-scale", "Override the UI display scale (0.25 to 8)", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_STYLE = { 0, "style", "Override style by directory name", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_SMOKE_TEST = { 0, "smoke-test", "Run for N seconds (default 3) and exit without saving any state", FCommandLineSwitchDef::OPTIONAL_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_SMOKE_TEST_SCREENSHOT = { 0, "smoke-test-screenshot", "Write a screenshot to this path before the smoke test exits, implies --smoke-test", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_GPU_DRIVER = { 0, "gpu-driver", "Override the GPU driver class name", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef A_SWITCH_GPU_VALIDATION = { 0, "gpu-validation", "GPU validation level, 0 = off, 1 = validation, 2 = extended validation", FCommandLineSwitchDef::REQUIRE_VALUE };
#ifdef A_ENABLE_PIPELINE_RECORD
constexpr FCommandLineSwitchDef A_SWITCH_GPU_RECORD_PIPELINES = { 0, "gpu-record-pipelines", "Write the pipelines used back to the data directory", 0 };
#endif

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
// Function:	GetGlyphCacheSize
// Description:	N/A
// ----------------------------------------------------------------
static int GetGlyphCacheSize(int DisplayScale)
{
	return DisplayScale <= 1 ? 512 : 1024;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	AModulePlayerGuiApp
// Description:	N/A
// ----------------------------------------------------------------
AModulePlayerGuiApp::AModulePlayerGuiApp()
	: m_DecoderThreadPool("AudioDecoder", 1)
{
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

	if (!ParseStyleSwitch())
		return 1;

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

	UpdateFrameRateLimiter();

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
	if (DrawableSize.x == 0 || DrawableSize.y == 0 || pWindow->IsMinimized())
		return;

	// Viewport
	FViewport Viewport(DrawableSize);
	Viewport.SetOrthographicProjection();

	// Update UI
	m_UserInterface->UpdateAndPaint(this, pWindow, m_Canvas.GetPtr(), Viewport.GetRect(), GetInputState(), StepInfo);

	// Grow the UI framebuffer in coarse steps and never shrink it
	const ivec2 OldFramebufferSize = m_UIFramebuffer != nullptr ? m_UIFramebuffer->GetDimensions() : ivec2(0, 0);
	if (DrawableSize.x > OldFramebufferSize.x || DrawableSize.y > OldFramebufferSize.y)
	{
		const ivec2 NewFramebufferSize(FMax(OldFramebufferSize.x, FAlignUp(DrawableSize.x, 256)), FMax(OldFramebufferSize.y, FAlignUp(DrawableSize.y, 256)));
		m_UIFramebuffer.Reset(new FGpuFramebuffer);
		m_UIFramebuffer->Create(pGpuContext, NewFramebufferSize.x, NewFramebufferSize.y);
		m_UIFramebuffer->AttachTexture(F_GPU_TEXTURE_FORMAT_SRGB8_A8);
	}

	// Sync with previous frame
	m_GpuThread.Wait();
	m_RenderContext->Clear();

	// Render off-screen passes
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
		// Framebuffer can be larger than the drawable size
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

	m_RenderContext->SubmitPass(0, m_GpuThread);
}

// ----------------------------------------------------------------
// Function:	WaitForPresent
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::WaitForPresent()
{
	m_GpuThread.Wait();
}

// ----------------------------------------------------------------
// Function:	OnInputEvent
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::OnInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
#ifndef F_RELEASE
	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().IsPress())
	{
		switch (InputEvent.GetScanCodeEvent().GetScanCode())
		{
			case F_INPUT_KEY_F10:
				m_UserInterface->ReloadStyleSheet();
				break;
		}
	}
#endif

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
	const bool bDisplayScaleChanged = Preferences.ReturnPropertyValue<int>("DisplayScale") != m_Preferences.ReturnPropertyValue<int>("DisplayScale");
	const bool bAudioDriverChanged = Preferences.ReturnPropertyValue<int>("AudioDriver") != m_Preferences.ReturnPropertyValue<int>("AudioDriver");

	m_Preferences = Preferences;

	if (bStyleChanged)
	{
		m_Preferences.SetPropertyValue("Hue", 0);
		m_iStyleOverride = -1;
	}

	if (bDisplayScaleChanged)
		m_DisplayScaleOverride = 0.0f;

	if (bAudioDriverChanged)
		m_Preferences.SetPropertyValue("API", 0);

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
		if (!FVirtualFileSystem::FileExists(A_PREFERENCES_FILE))
			m_MainFrame->InvokeEvent("MainFrame:OnPreferencesCreated");

		FPropertyMapStringKey Preferences = m_Preferences;
		const int iStyle = Preferences.ReturnPropertyValue<int>("Style", 0);
		Preferences.SetPropertyValue("Style", m_StyleLoader.GetStyle(iStyle >= 0 && iStyle < m_StyleLoader.GetNum() ? iStyle : 0).m_Filename);
		FPropertyUtil::WriteText(A_PREFERENCES_FILE, Preferences);
	}
}

// ----------------------------------------------------------------
// Function:	ApplyPreferences
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::ApplyPreferences()
{
	const int iStyle = m_iStyleOverride >= 0 ? m_iStyleOverride : m_Preferences.ReturnPropertyValue<int>("Style");

	// Reapply display change
	m_UserInterface->SetDisplayScaleOverride(GetDisplayScaleOverride());

	// Reload stylesheet if needed
	if (iStyle != m_iLoadedStyle)
		m_UserInterface->ReloadStyleSheet();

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

	// Player preferences
	m_Player->SetMono(bMono);
	m_Player->SetLoopMode(FModuleLoopMode(iLoopSong));

	m_ModulePreferences.m_bNTSC = ModFrequency == 1;
	m_ModulePreferences.m_StereoSeparation = ModStereoSeparation * 10; // 0-10 in preferences is 0-100 in the player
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
// Function:	PopulateAudioApiList
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::PopulateAudioApiList(FArray<FString>& ApiList) const
{
	FSharedPtr<FAudioDriver> AudioDriver = m_AudioDriver;
	if (AudioDriver == nullptr)
	{
		const uint iAudioDriver = m_Preferences.ReturnPropertyValue<int>("AudioDriver");
		if (iAudioDriver < F_ARRAY_LENGTH(g_aAudioDrivers))
			AudioDriver = FClassFactory::Create(g_aAudioDrivers[iAudioDriver]);
	}

	if (AudioDriver != nullptr)
	{
		const auto PlatformApis = AudioDriver->EnumerateApi();

		ApiList.Reserve(PlatformApis.GetNum() + 1);
		ApiList.PushBack("Auto");

		for (const auto& Api : PlatformApis)
			ApiList.PushBack(Api.m_Name);
	}
	else
	{
		ApiList = { "<error>" };
	}
}

// ----------------------------------------------------------------
// Function:	PopulateStyleList
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::PopulateStyleList(FArray<FString>& rStyleList) const
{
	for (int iStyle = 0; iStyle < m_StyleLoader.GetNum(); iStyle++)
		rStyleList.PushBack(m_StyleLoader.GetStyle(iStyle).m_Name);
}

// ----------------------------------------------------------------
// Function:	TakeScreenshot
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::TakeScreenshot(const FString& Filename)
{
	if (m_UIFramebuffer == nullptr)
		return false;

	const ivec2 DrawableSize = m_MainWindow->GetDrawableSize();
	if (DrawableSize.x <= 0 || DrawableSize.y <= 0)
		return false;

	// Readback framebuffer from GPU
	FBitmap Screenshot;
	if (!FRenderUtil::ReadbackTextureBlocking(m_MainWindow->GetGpuContext(), &m_GpuThread, m_UIFramebuffer->GetColorAttachment(0), Screenshot, DrawableSize))
		return false;

	// Interface alpha in framebuffer is not part of what the window shows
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
		rDefCollector.AddSwitch(A_SWITCH_GPU_DRIVER) &&
		rDefCollector.AddSwitch(A_SWITCH_GPU_VALIDATION) &&
#ifdef A_ENABLE_PIPELINE_RECORD
		rDefCollector.AddSwitch(A_SWITCH_GPU_RECORD_PIPELINES) &&
#endif
		rDefCollector.AddSwitch(A_SWITCH_WIDTH) &&
		rDefCollector.AddSwitch(A_SWITCH_DISPLAY_SCALE) &&
		rDefCollector.AddSwitch(A_SWITCH_HEIGHT) &&
		rDefCollector.AddSwitch(A_SWITCH_STYLE) &&
		rDefCollector.AddSwitch(A_SWITCH_SMOKE_TEST) &&
		rDefCollector.AddSwitch(A_SWITCH_SMOKE_TEST_SCREENSHOT);
}

// ----------------------------------------------------------------
// Function:	MountFileSystem
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::MountFileSystem()
{
#ifdef A_ENABLE_PIPELINE_RECORD
	const bool bRecordPipelines = GetCommandLine().HasSwitch(A_SWITCH_GPU_RECORD_PIPELINES);
#else
	const bool bRecordPipelines = false;
#endif

	// Mount save:/ drive
	FVirtualFileSystem::MountSave(m_bSmokeTest);

	// Mount addons
	MountAddons(FPath::ConstructDirectory("addons/"));
	MountAddons(FPath::ConstructDirectory("save:/addons/"));

	// Mount data directories as an empty drive
	FVirtualFileSystem::MountArchive("", FPath::ConstructFilename("aamp.pk"));
	FVirtualFileSystem::Mount("", FPath::ConstructDirectory("source/data/"), bRecordPipelines);
}

// ----------------------------------------------------------------
// Function:	MountAddons
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::MountAddons(const FPath& Path)
{
	F_ASSERT(Path.IsDirectoryPath());

	FPath Directory;
	if (FVirtualFileSystem::GetPhysicalPath(Path, Directory))
	{
		const FUniqueArray<FPath> Files = FFileSystem::CollectGlob(Directory.GetPosixString() + "*.pk");
		for (const FPath& File : Files)
		{
			if (!FVirtualFileSystem::MountArchive("", File))
				FLog::Warning("Failed to mount add-on '%s'", File.GetPtr());
		}
	}
}

// ----------------------------------------------------------------
// Function:	CreateMainWindow
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::CreateMainWindow()
{
	const FCommandLine& CommandLine = GetCommandLine();
	ivec2 WindowSize = m_Preferences.ReturnPropertyValue<ivec2>("WindowSize", A_INITIAL_WINDOW_SIZE);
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
	if (!CommandLine.ParseSwitchValue(A_SWITCH_GPU_VALIDATION, ValidationLevel, 0, 2))
		return false;

	const bool bGpuDriverOverridden = CommandLine.GetSwitchValue(A_SWITCH_GPU_DRIVER, GpuDriverOverride);

	if (bGpuDriverOverridden)
	{
		FLog::Info("Driver overridden to '%s'", GpuDriverOverride.GetPtr());
		GpuDriverName = GpuDriverOverride;
	}
	else
	{
		// Fallback to default driver if invalid index is stored in the preferences, an explicit override is left to fail
		if (iGpuDriver < 0 || iGpuDriver >= F_ARRAY_LENGTH(g_aGpuDrivers))
		{
			RestorePreference("GpuDriver", iGpuDriver);
			FLog::Warning("Invalid GPU driver selected, reverting to default");
		}

		GpuDriverName = g_aGpuDrivers[iGpuDriver];
	}

	FGpuContextDesc GpuContextDesc;
	GpuContextDesc.m_ApplicationName = FSystem::GetInstance().GetInfo().m_ApplicationName;
	GpuContextDesc.m_SwapInterval = FGpuSwapInterval::VSYNC;
	GpuContextDesc.m_ValidationLevel = ValidationLevel;
	GpuContextDesc.m_nExpectedDrawsPerFrame = 256;

	FWindowDesc WindowDesc;
	WindowDesc.m_Size = WindowSize;
	WindowDesc.m_Position = WindowPosition;
	WindowDesc.m_Caption = "aamp " A_VERSION;
	WindowDesc.m_bHidden = true;
	WindowDesc.m_bCentered = WindowPosition.x < 0 || WindowPosition.y < 0;
	WindowDesc.m_bMaximized = bWindowMaximized;
	WindowDesc.m_bResizeable = true;
	WindowDesc.m_bResizeContent = true;
	WindowDesc.m_Icon.Read("app/icon.ico");

	if (TryCreateMainWindow(GpuDriverName, WindowDesc, GpuContextDesc))
		return true;

	if (bGpuDriverOverridden || iGpuDriver == 0)
		return false;

	// Fallback to default driver if the preferred driver failed to initialize
	RestorePreference("GpuDriver", iGpuDriver);
	FLog::Warning("Failed to initialize %s, falling back to %s", GpuDriverName.GetPtr(), g_aGpuDrivers[iGpuDriver].GetPtr());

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

	// Commit shaders while main thread still holds the context, since pipeline record resolves descriptors through them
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
	m_RenderContext->Create(m_MainWindow->GetGpuContext(), F_KIBIBYTES(1024), F_KIBIBYTES(1536), F_KIBIBYTES(1024), nullptr);
	m_RenderContext->DeclarePass(0, "UI", 1024, false);

	// Create render utilities (before GPU thread deactivates context)
	m_RenderUtil.Reset(new FRenderUtil(m_MainWindow->GetGpuContext()));

	// Create render thread
	m_MainWindow->GetGpuContext()->Deactivate();
	m_GpuThread.Create();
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

	m_Canvas.Reset(new FCanvas(pGpuContext, 1024, 0));
	m_UserInterface.Reset(new FUserInterface);
	m_UserInterface->SetDisplayScaleOverride(GetDisplayScaleOverride());

	if (!m_UserInterface->Initialize(m_MainWindow.GetPtr(), &m_Canvas->GetTextProcessor(), FDelegateFactory::Create<&LThisClass::LoadStyleSheet>(this)))
		return false;

	LoadUserLayout();
	LoadLayouts();

	m_MainFrame = m_UserInterface->InstanceLayout(MainFrameLayout);
	if (!m_MainFrame)
	{
		FLog::Error("Failed to create mainframe");
		return false;
	}

	m_MainFrame->Initialize(this);
	m_MainFrame->OnInitializeGPU(pGpuContext);
	m_UserInterface->SetRootWidget(m_MainFrame);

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

	// Window size from command line is not what the user chose, so window geometry is left as saved
	if (m_WindowSizeOverride.x == 0 && m_WindowSizeOverride.y == 0)
	{
		m_Preferences.SetPropertyValue("WindowSize", m_MainWindow->GetNormalSize());
		m_Preferences.SetPropertyValue("WindowPosition", m_MainWindow->GetNormalPosition());
		m_Preferences.SetPropertyValue("bWindowMaximized", m_MainWindow->IsMaximized());
	}

	m_Preferences.SetPropertyValue("DefaultPath", m_MainFrame->GetDefaultOpenPath());
	m_Preferences.SetPropertyValue("PlayingSong", m_MainFrame->GetPlaylist().GetPlayingSong().GetPosixString());
	m_Preferences.SetPropertyValue("PlaylistFilter", m_MainFrame->GetPlaylist().GetFilter());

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

	// GPU thread released the context when it terminated, so teardown takes it over
	if (m_MainWindow != nullptr && m_MainWindow->GetGpuContext() != nullptr)
	{
		FGpuContext* pGpuContext = m_MainWindow->GetGpuContext();
		pGpuContext->Activate();
		pGpuContext->WaitForGpuIdle();

		StopPipelineRecord();
	}

	// User interface outlives the context, so widgets free their GPU resources here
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

	// Destroy context after resources released through it and before the window it renders to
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
	if (!CommandLine.ParseSwitchValue(A_SWITCH_WIDTH, Width, 1, A_MAX_WINDOW_SIZE) || !CommandLine.ParseSwitchValue(A_SWITCH_HEIGHT, Height, 1, A_MAX_WINDOW_SIZE))
		return false;

	m_WindowSizeOverride = ivec2(Width, Height);
	if (!CommandLine.ParseSwitchValue(A_SWITCH_DISPLAY_SCALE, m_DisplayScaleOverride, 0.25f, 8.0f))
		return false;

	m_SmokeTestSeconds = A_SMOKE_TEST_DEFAULT_SECONDS;
	if (!CommandLine.ParseSwitchValue(A_SWITCH_SMOKE_TEST, m_SmokeTestSeconds, 0.0f, A_SMOKE_TEST_MAX_SECONDS))
		return false;

	const bool bScreenshot = CommandLine.GetSwitchValue(A_SWITCH_SMOKE_TEST_SCREENSHOT, m_SmokeTestScreenshot);
	if (bScreenshot && m_SmokeTestScreenshot.IsEmpty())
	{
		FLog::Error("--%s needs a path", A_SWITCH_SMOKE_TEST_SCREENSHOT.m_pLongName);
		return false;
	}

	m_bSmokeTest = bScreenshot || CommandLine.HasSwitch(A_SWITCH_SMOKE_TEST);
	if (m_bSmokeTest)
	{
		m_SmokeTestLogScope.Reset(new FScopeLogger(&m_SmokeTestLog));
		FLog::Print("[SmokeTest] Enabled, exits after %g seconds\n", float64(m_SmokeTestSeconds));
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	ParseStyleSwitch
// Description:	N/A
// ----------------------------------------------------------------
bool AModulePlayerGuiApp::ParseStyleSwitch()
{
	FString Directory;
	if (!GetCommandLine().GetSwitchValue(A_SWITCH_STYLE, Directory))
		return true;

	const FValidatedIndex StyleIndex = m_StyleLoader.FindStyleByDirectory(Directory);
	if (!StyleIndex.IsValid())
	{
		FLog::Error("Style '%s' is unavailable", Directory.GetPtr());
		return false;
	}

	m_iStyleOverride = StyleIndex.GetValueOr(0);

	return true;
}

// ----------------------------------------------------------------
// Function:	UpdateSmokeTest
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::UpdateSmokeTest(const FStepInfo& StepInfo)
{
	if (StepInfo.GetElapsed() < FDuration::FromSecondsF64(m_SmokeTestSeconds) || StepInfo.GetFrame() < A_SMOKE_TEST_MIN_FRAMES)
		return;

	// Screenshot is written even when errors were logged, since it shows what went wrong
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
// Function:	RestorePreference
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::RestorePreference(const FStringKey& Key, int& rValue)
{
	rValue = 0;
	m_Preferences.SetPropertyValue(Key, rValue);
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

	if (!m_StyleLoader.CollectStyles())
		return false;

	// Read preferences
	if (!FVirtualFileSystem::FileExists(A_PREFERENCES_FILE))
		return true;

	if (!FPropertyUtil::ParseText(A_PREFERENCES_FILE, m_Preferences))
		return false;

	const FString StyleFile = m_Preferences.ReturnPropertyValue<FString>("Style", m_StyleLoader.GetStyle(0).m_Filename);
	const FValidatedIndex StyleIndex = m_StyleLoader.FindStyle(StyleFile);
	if (!StyleIndex.IsValid())
		FLog::Warning("Style '%s' is unavailable, reverting to default", StyleFile.GetPtr());

	m_Preferences.SetPropertyValue("Style", StyleIndex.GetValueOr(0));

	return true;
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

	// Initialize read the preferences file, data cannot be trusted without an intact VERSION key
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
	m_LimiterDSP = rMixer.CreateDSP<FMixerDSP_Limiter>(A_LIMITER_THRESHOLD, A_LIMITER_RELEASE_TIME);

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
		m_Player->SetVolumeDB(A_HEADROOM_MODULE_DB);
		m_DecoderVoiceGroup->SetVolumeDB(A_HEADROOM_DECODER_DB);
		m_VolumeDSP->SetAllChannels(FMath::Square(m_Volume));
	}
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
	auto iAudioApi = m_Preferences.ReturnPropertyValue<int>("API");

	if (m_AudioDriver != nullptr &&
		iAudioDriver == m_iLastAudioDriver &&
		iAudioApi == m_iLastAudioApi &&
		iAudioRate == m_iLastAudioRate &&
		DecodeBufferSize == m_LastDecodeBufferSize)
	{
		// Nothing changed
		return true;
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

	if (iAudioApi > 0)
	{
		const auto PlatformApis = m_AudioDriver->EnumerateApi();

		if (PlatformApis.IsValidIndex(iAudioApi - 1))
			AudioInitInfo.m_PlatformApi = PlatformApis[iAudioApi - 1].m_PlatformApi;
		else
			RestorePreference("API", iAudioApi);
	}

	if (!m_AudioDriver->Install(AudioInitInfo))
	{
		m_AudioDriver.Reset();
		return false;
	}

	// Remember what is applied, after the driver exists
	m_iLastAudioDriver = iAudioDriver;
	m_iLastAudioApi = iAudioApi;
	m_iLastAudioRate = iAudioRate;
	m_LastDecodeBufferSize = DecodeBufferSize;

	// Create decoder
	FAudioMixer& rMixer = m_AudioDriver->GetMixer();
	FAudioDecodeBuffer::SetGlobalDecodeBufferSize(DecodeBufferSize);
	m_DecoderVoiceGroup = rMixer.GetMasterSubmixVoice().CreateVoices<FAudioDecoderVoice>(1, &m_DecoderThreadPool);

	// Create replayer
	m_Player.Reset(new FModuleAudioPlayer(rMixer.GetMasterSubmixVoice()));
	m_Player->SetVisualize(true);

	// Initialize mainframe audio
	m_MainFrame->OnInitializeAudio(m_AudioDriver.GetPtr(), m_Player.GetPtr(), &m_DecoderVoiceGroup->GetVoice(0));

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
// Function:	UpdateFrameRateLimiter
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::UpdateFrameRateLimiter()
{
	constexpr float32 DEFAULT_REFRESH_RATE = 60.0f;	// Fallback if the display refresh rate cannot be queried
	constexpr float32 REDUCED_FPS_TARGET = 60.0f;	// Rounded to a divisor of the refresh rate
	constexpr float32 MINIMIZED_FPS = 30.0f;		// FPS when minimized, has to be high enough for the auto volume update to work

	if (m_MainWindow->IsMinimized())
	{
		SetMaxFPS(MINIMIZED_FPS);
	}
	else
	{
		const float32 DisplayRefreshRate = m_MainWindow->GetDisplayRefreshRate();
		const float32 RefreshRate = DisplayRefreshRate > 0.0f ? DisplayRefreshRate : DEFAULT_REFRESH_RATE;
		float32 Divisor = 1.0f;

		const bool bReduceFPS = m_Preferences.ReturnPropertyValue<bool>("bReduceFPS");
		if (bReduceFPS)
		{
			Divisor = FMax(1.0f, FMath::Round(RefreshRate / REDUCED_FPS_TARGET));
			if (!m_MainWindow->HaveMouseFocus() && !m_MainWindow->HaveKeyboardFocus())
				Divisor *= 2.0f;
		}

		SetMaxFPS(RefreshRate / Divisor);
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
// Function:	GetDisplayScaleOverride
// Description:	N/A
// ----------------------------------------------------------------
float32 AModulePlayerGuiApp::GetDisplayScaleOverride() const
{
	if (m_DisplayScaleOverride > 0.0f)
		return m_DisplayScaleOverride;

	return float32(FClamp(m_Preferences.ReturnPropertyValue<int>("DisplayScale", 0), 0, A_MAX_DISPLAY_SCALE));
}

// ----------------------------------------------------------------
// Function:	LoadStyleSheet
// Description:	N/A
// ----------------------------------------------------------------
FStyleSheet* AModulePlayerGuiApp::LoadStyleSheet(int DisplayScale)
{
	// First load runs before preferences are merged with defaults, so the style can be missing
	int iStyle = m_iStyleOverride >= 0 ? m_iStyleOverride : m_Preferences.ReturnPropertyValue<int>("Style", 0);
	if (iStyle < 0 || iStyle >= m_StyleLoader.GetNum())
	{
		RestorePreference("Style", iStyle);
		FLog::Warning("Invalid style selected, reverting to default");
	}

	FGpuContext* pGpuContext = m_MainWindow->GetGpuContext();
	FUniquePtr<FStyleSheet> StyleSheet = m_StyleLoader.Load(pGpuContext, iStyle, DisplayScale);

	if (StyleSheet == nullptr)
	{
		FLog::Warning("Failed to load style '%s'", m_StyleLoader.GetStyle(iStyle).m_Filename.GetPtr());
		if (m_StyleSheet != nullptr)
			return nullptr;

		// A failed override does not restore defaults
		if (m_iStyleOverride >= 0)
			return nullptr;

		// First load falls back to the default style
		if (iStyle != 0)
		{
			RestorePreference("Style", iStyle);
			StyleSheet = m_StyleLoader.Load(pGpuContext, iStyle, DisplayScale);
		}

		// This should never happen
		if (StyleSheet == nullptr)
		{
			FLog::Error("Failed to load default style");
			return nullptr;
		}
	}

	// Previous GPU commands can still refer to the old brush atlas
	m_GpuThread.Wait();

	// Reset glyph cache since otherwise old glyphs stay until cache is full
	m_Canvas->ResetGlyphCache(GetGlyphCacheSize(DisplayScale));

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
	FPropertyUtil::ParseText(A_UI_SETTINGS_FILE, UISettings);
	m_UserInterface->SetUserSettings(UISettings);
}

// ----------------------------------------------------------------
// Function:	SaveUserLayout
// Description:	N/A
// ----------------------------------------------------------------
void AModulePlayerGuiApp::SaveUserLayout()
{
	// Smoke test must not change what the user has saved
	if (!m_bSmokeTest)
	{
		FPropertyMapStringKey UISettings;
		m_UserInterface->CollectUserSettings(UISettings);
		FPropertyUtil::WriteText(A_UI_SETTINGS_FILE, UISettings);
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
