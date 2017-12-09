// ----------------------------------------------------------------
// File: aamp_gui.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include <framework/app/commandline.h>
#include <framework/ui/classlink.h>
#include <framework/ui/widget/ui_propertygrid.h>
#include <framework/audio/base/audioutil.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/base/mixer/voice.h>
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_command.h>
#include "../common/common.h"
#include "channelview.h"
#include "aamp_gui.h"

F_CLASS_LINK(FInputDriver_SDL);
F_CLASS_LINK(FAudioDriver_SDL);
F_CLASS_LINK(FAudioDriver_PortAudio);
F_CLASS_LINK(FGpuContext_OpenGL3_SDL);

//#define AAMP_USE_GPU_THREAD

const FPath AAMP_PREFERENCES_FILE = AGetUserProfileDirectory() + FPath::ConstructFilename("preferences.upf");

enum
{
	SWITCH_BASEPATH,
};

const FCommandLine::LSwitchDeclaration g_aSwitchDecls[] =
{
	{ 0, "basepath", "Set base path", FCommandLine::SWITCHFLAG_REQUIRE_VALUE }
};

const FCommandLine::LDeclaration g_CommandLineDecl =
{
	nullptr, 0,
	g_aSwitchDecls, F_STATICARRAYLENGTH(g_aSwitchDecls)
};

const FStaticString g_aAudioAPI[2] = { "FAudioDriver_PortAudio", "FAudioDriver_SDL" };

// ----------------------------------------------------------------
// Function:	AModulePlayerGUIApp
// Description: N/A
// ----------------------------------------------------------------
AModulePlayerGUIApp::AModulePlayerGUIApp()
{
	m_Volume = 1.0f; // Linear
	m_GainReduction = -10.0f; // dB
}

// ----------------------------------------------------------------
// Function:	~AModulePlayerGUIApp
// Description: N/A
// ----------------------------------------------------------------
AModulePlayerGUIApp::~AModulePlayerGUIApp()
{
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlayerGUIApp::Initialize(int nArgs, const char** ppArgs, LOptions Options)
{
	if (!LSuperClass::Initialize(nArgs, ppArgs, Options))
		return false;

	FPath BasePath;
	FCommandLine CommandLine;

	if (CommandLine.Parse(nArgs, ppArgs, g_CommandLineDecl))
	{
		FString BasePathString;
		if (CommandLine.GetSwitch(SWITCH_BASEPATH, &BasePathString))
			BasePath = FPath::ConstructDirectory(BasePathString);
	}
	else
	{
		FLog::Error("Failed to parse command line");
		return false;
	}

	g_LayeredFileSystem.AddPath(BasePath);
	g_LayeredFileSystem.AddArchive(FPath::ConstructFilename("aamp.dat"));

	// Create user interface
	{
		FStyleSheet::LBitmapLoader BitmapLoader = FStyleSheet::LBitmapLoader::MemberConstruct<LThisClass, &LThisClass::LoadBitmap>(this);
		FStyleSheet::LTypeFaceLoader TypeFaceLoader = FStyleSheet::LTypeFaceLoader::MemberConstruct<LThisClass, &LThisClass::LoadTypeFace>(this);

		m_StyleSheet.Reset(new FStyleSheet);
		if (!m_StyleSheet->Load("ui/default.uistyle", BitmapLoader, TypeFaceLoader))
			return false;

		FPropertyMapStringKey MainFrameLayout;
		if (!LoadPropertyMap("ui/layout/main.ui", MainFrameLayout))
			return false;

		m_Canvas.Reset(new FDefaultCanvas(128));
		m_UserInterface.Reset(new FUserInterface);

		m_MainFrame = m_UserInterface->InstanceLayout(MainFrameLayout);
		if (!m_MainFrame)
		{
			FLog::Error("Failed to create mainframe");
			return false;
		}

		m_MainFrame->Initialize(this);
		m_UserInterface->SetRootWidget(m_MainFrame);

		LoadLayouts();
	}

	// Load preferences
	if (!LoadPreferences())
	{
		FLog::Error("Failed to load preferences");
		return false;
	}

	// Initialize audio
	if (!InitializeAudio())
	{
		FLog::Error("Failed to initialize audio");
		return false;
	}

	// Apply preferences
	ApplyPreferences();

	// Create main window
	const ivec2 WindowSize = m_Preferences.ReturnPropertyValue<ivec2>("WINDOWSIZE", ivec2(900, 400));
	const ivec2 WindowPosition = m_Preferences.ReturnPropertyValue<ivec2>("WINDOWPOSITION", ivec2(-1, -1));

	FWindowInfo MainWindowInfo;
	MainWindowInfo.m_Size = WindowSize;
	MainWindowInfo.m_Position = WindowPosition;
	MainWindowInfo.m_Caption = "aamp " AAMP_VERSION ", built " AAMP_DATE;
	MainWindowInfo.m_bHidden = true;
	MainWindowInfo.m_bCentered = WindowPosition.x < 0 || WindowPosition.y < 0;
	MainWindowInfo.m_bResizeable = true;
	MainWindowInfo.m_bResizeContent = true;
	MainWindowInfo.m_GpuContextInfo.m_ClassName = "OpenGL3Drv";
	MainWindowInfo.m_GpuContextInfo.m_SwapInterval = 1;
	MainWindowInfo.m_Icon.Read("ui/app/icon.png");

	m_MainWindow = CreateWindow(MainWindowInfo);
	m_MainWindow->SetCallbacks(this);

	if (m_MainWindow->GetGpuContext() == nullptr)
		return false;

	// Load shaders
	m_MainWindow->GetGpuContext()->LoadPrograms("ui/shader/");

	// Create render context
	m_RenderContext.Reset(new FRenderContext);
	m_RenderContext->Create(m_MainWindow->GetGpuContext(), F_KIBIBYTES(256), F_KIBIBYTES(128), F_KIBIBYTES(64), F_KIBIBYTES(32), nullptr);
	m_RenderContext->DeclarePass(0, "UI", 512, false);

	// Create render thread
#if defined AAMP_USE_GPU_THREAD
	m_MainWindow->GetGpuContext()->Deactivate();
	m_GpuThread.Create();
#endif

	// Set default path
	m_MainFrame->SetDefaultOpenPath(m_Preferences.ReturnPropertyValue<FString>("DEFAULTPATH", ""));

	return true;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::Finalize()
{
	LSuperClass::Finalize();

	if (m_MainWindow)
	{
		m_Preferences.SetPropertyValue("WINDOWSIZE", m_MainWindow->GetSize());
		m_Preferences.SetPropertyValue("WINDOWPOSITION", m_MainWindow->GetPosition());
		m_Preferences.SetPropertyValue("DEFAULTPATH", m_MainFrame->GetDefaultOpenPath());

		SavePreferences();

		m_MainFrame.Reset();
	}

	if (m_Player)
		m_Player->Stop();
	if (m_AudioDriver)
		m_AudioDriver->Uninstall();

	m_GpuThread.Terminate();
	m_Canvas.Reset();
	m_UserInterface.Reset();
	m_StyleSheet.Reset();
	m_RenderContext.Reset();
	m_MainWindow.Reset();
}

// ----------------------------------------------------------------
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::Update(const FStepInfo& StepInfo)
{
	LSuperClass::Update(StepInfo);

	const bool bFocus = m_MainWindow->HaveMouseFocus() || m_MainWindow->HaveKeyboardFocus();
	SetMaxFPS(bFocus ? 65 : 35);

	if (m_AudioDriver->GetMixer().CheckClipStatus())
	{
		m_MainFrame->NotifyClipping();
		m_GainReduction -= 0.25f;
		ApplyVolume();
	}

	m_MainFrame->UpdateApp();
}

// ----------------------------------------------------------------
// Function:	Render
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::Render(FWindow* pWindow, const FStepInfo& StepInfo)
{
	FGpuContext* pGpuContext = pWindow->GetGpuContext();

	// Viewport
	FViewport Viewport(pGpuContext->GetBackbufferSize());
	Viewport.SetOrthographicProjection();

	// Update UI
	m_UserInterface->UpdateAndPaint(m_StyleSheet.GetPtr(), m_Canvas.GetPtr(), Viewport.GetRect(), GetInputState(), StepInfo);

	// Sync with previous frame
#if defined AAMP_USE_GPU_THREAD
	m_GpuThread.Wait();
#endif

	m_RenderContext->Clear();
	m_RenderContext->PushViewport(&Viewport);

	m_Canvas->Render(m_RenderContext.GetPtr(), 0, 0, 1000);

	if (!m_RenderContext->IsEmptyPass(0))
	{
		m_RenderContext->AddPageFlip(0, F_INT32_MAX);

#if	defined AAMP_USE_GPU_THREAD
		m_RenderContext->SubmitPass(0, m_GpuThread, pGpuContext);
#else
		m_RenderContext->SubmitPass(0, pGpuContext);
#endif

		// Show window after first page flip
		static bool bFirstRender = true;
		if (bFirstRender)
		{
			bFirstRender = false;
			m_MainWindow->Show();
		}
	}
}

// ----------------------------------------------------------------
// Function:	OnInputEvent
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::OnInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	m_UserInterface->HandleInputEvent(InputState, InputEvent);
}

// ----------------------------------------------------------------
// Function:	OnExposed
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::OnExposed(FWindow* pWindow)
{
	// Intel driver workaround
#ifdef AAMP_USE_GPU_THREAD
	m_GpuThread.Submit(nullptr, nullptr);
#else
	pWindow->GetGpuContext()->Deactivate();
	pWindow->GetGpuContext()->Activate();
#endif

	// Repaint user interface
	m_UserInterface->RepaintAll();
}

// ----------------------------------------------------------------
// Function:	OnDropFile
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::OnDropFile(FWindow*, const FPath& File)
{
	m_UserInterface->HandleSystemDropFile(File);
}

// ----------------------------------------------------------------
// Function:	OnDropText
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::OnDropText(FWindow*, const FString& Text)
{
	m_UserInterface->HandleSystemDropText(Text);
}

// ----------------------------------------------------------------
// Function:	ApplyVolume
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::ApplyVolume()
{
	const fp32 MaxVolume = FAudioUtil::ConvertdB2Linear(m_GainReduction);
	const fp32 Volume = FMath::Square(m_Volume) * MaxVolume;
	const fp32 Gain = FAudioUtil::ConvertLinear2dB(Volume);

	m_AudioDriver->GetMixer().GetMasterSubmixVoice().SetGain(Gain);
}

// ----------------------------------------------------------------
// Function:	ApplyInterpolation
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::ApplyInterpolation()
{
	const FModuleSong* pSong = m_Player->GetSong();
	if (pSong)
	{
		const bool bMODInterpolation = m_Preferences.ReturnPropertyValue<bool>("MODInterpolation");
		const bool bS3MInterpolation = m_Preferences.ReturnPropertyValue<bool>("S3MInterpolation");
		const bool bXMInterpolation = m_Preferences.ReturnPropertyValue<bool>("XMInterpolation");

		bool bInterpolation = bMODInterpolation;
		if (pSong->IsTracker(FModuleSong::TRACKER_FT2))
			bInterpolation = bXMInterpolation;
		else if (pSong->IsTracker(FModuleSong::TRACKER_ST3))
			bInterpolation = bS3MInterpolation;

		m_Player->SetResampleInterpolation(bInterpolation ? FResampleInterpolation::CUBIC : FResampleInterpolation::NONE);
	}
}

// ----------------------------------------------------------------
// Function:	SetPreferences
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::SetPreferences(const FPropertyMapStringKey& Preferences)
{
	m_Preferences = Preferences;

	SavePreferences();
	ApplyPreferences();
}

// ----------------------------------------------------------------
// Function:	LoadPreferences
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlayerGUIApp::LoadPreferences()
{
	// Read template
	if (!LoadPropertyMap("ui/preferences_template.upf", m_PreferencesTemplate))
		return false;

	// Generate default preferences
	FSharedPtr<FPropertyGrid> PreferencesWidget = FWidget::New<FPropertyGrid>(m_UserInterface.GetPtr());
	PreferencesWidget->Create(m_PreferencesTemplate, FPropertyMapStringKey());
	m_DefaultPreferences = PreferencesWidget->GetFinalProperties();

	// Read preferences
	FPropertyUtil::ParseText(AAMP_PREFERENCES_FILE, m_Preferences);
	m_Preferences.Join(m_DefaultPreferences);

	// Verify version
	if (m_DefaultPreferences.ReturnPropertyValue<int>("VERSION") != m_Preferences.ReturnPropertyValue<int>("VERSION", -1))
		RestorePreferences();
	else
		SavePreferences();

	return true;
}

// ----------------------------------------------------------------
// Function:	SavePreferences
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::SavePreferences()
{
	if (!FFileSystem::FileExist(AAMP_PREFERENCES_FILE))
		m_MainFrame->InvokeEvent("MainFrame:OnPreferencesCreated");

	FPropertyUtil::WriteText(AAMP_PREFERENCES_FILE, m_Preferences);
}

// ----------------------------------------------------------------
// Function:	ApplyPreferences
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::ApplyPreferences()
{
	const auto iAPI = m_Preferences.ReturnPropertyValue<int>("API");
	const auto bMono = m_Preferences.ReturnPropertyValue<bool>("MONO");
	const auto iLoopSong = m_Preferences.ReturnPropertyValue<int>("LOOPSONG");
	const auto Visualization = m_Preferences.ReturnPropertyValue<int>("VISUALIZATION");
	const auto ModFrequency = m_Preferences.ReturnPropertyValue<int>("MODFREQUENCY");
	const auto ModStereoSeparation = m_Preferences.ReturnPropertyValue<int>("MODSTEREOSEPARATION");

	// Verify
	if (iAPI < 0 || iAPI >= F_STATICARRAYLENGTH(g_aAudioAPI) ||
		iLoopSong < 0 || iLoopSong >= 3 ||
		ModStereoSeparation < 0 || ModStereoSeparation > 100)
	{
		RestorePreferences();
		ApplyPreferences();
		return;
	}

	// Apply
	if (g_aAudioAPI[iAPI] != m_AudioDriver->GetClassName())
		InitializeAudio();

	ApplyVolume();
	ApplyInterpolation();

	m_Player->SetMono(bMono);
	m_Player->SetLoopMode((FModuleLoopMode)iLoopSong);

	m_ModulePreferences.m_bNTSC = ModFrequency == 1;
	m_ModulePreferences.m_StereoSeparation = ModStereoSeparation;

	FSharedPtr<AChannelView> ChannelView = m_MainFrame->FindChild("MainFrame.ChannelView");
	switch (Visualization)
	{
	case 0: ChannelView->SetVisualization(0); break;
	case 1: ChannelView->SetVisualization(A_VIS_BAR); break;
	case 2: ChannelView->SetVisualization(A_VIS_BAR | A_VIS_PEAK); break;
	case 3: ChannelView->SetVisualization(A_VIS_STRIPE); break;
	}
}

// ----------------------------------------------------------------
// Function:	RestorePreferences
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::RestorePreferences()
{
	m_Preferences = m_DefaultPreferences;

	SavePreferences();

	m_MainFrame->InvokeEvent("MainFrame:OnPreferencesRestored");
}

// ----------------------------------------------------------------
// Function:	InitializeAudio
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlayerGUIApp::InitializeAudio()
{
	m_MainFrame->ShutdownAudio();

	// Create audio driver
	const auto iAPI = m_Preferences.ReturnPropertyValue<int>("API");
	m_AudioDriver = FClassFactory::Create(g_aAudioAPI[iAPI]);
	if (!m_AudioDriver || !m_AudioDriver->Install(FAudioFormat::STEREO))
		return false;

	// Enable clip detection
	m_AudioDriver->GetMixer().SetClipDetection(true);

	// Create player
	if (!m_Player)
		m_Player.Reset(new FModuleAudioPlayer);

	// Initialize mainframe audio
	m_MainFrame->InitializeAudio(m_AudioDriver.GetPtr(), m_Player.GetPtr());

	ApplyVolume();

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadLayouts
// Description: N/A
// ----------------------------------------------------------------
void AModulePlayerGUIApp::LoadLayouts()
{
	const auto Files = g_LayeredFileSystem.Collect("ui/layout/persistent/*.ui");
	for (const auto& File : Files)
		F_VERIFY(m_UserInterface->LoadLayout(File));
}

// ----------------------------------------------------------------
// Function:	LoadBitmap
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlayerGUIApp::LoadBitmap(const FString& Filename, FBitmap& rBitmap)
{
	FUniquePtr<FReader> Reader = g_LayeredFileSystem.Open(Filename);
	if (Reader)
		return rBitmap.Read(Reader);

	return false;
}

// ----------------------------------------------------------------
// Function:	LoadTypeFace
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<const FTypeFace> AModulePlayerGUIApp::LoadTypeFace(const FString& Name)
{
	FSharedPtr<FTypeFace> TypeFace = FClassFactory::Create<FTypeFace>();
	FUniquePtr<FReader> Reader = g_LayeredFileSystem.Open(Name);
	if (Reader && TypeFace->Load(Reader))
		return TypeFace;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	LoadPropertyMap
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlayerGUIApp::LoadPropertyMap(const FString& Filename, FPropertyMapStringKey& rPropertyMap)
{
	return FPropertyUtil::ParseText(Filename, rPropertyMap);
}

// ----------------------------------------------------------------
// Function:	GetInstance
// Description: N/A
// ----------------------------------------------------------------
AModulePlayerGUIApp& AModulePlayerGUIApp::GetInstance()
{
	static AModulePlayerGUIApp App;
	return App;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description: N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	return AModulePlayerGUIApp::GetInstance().Main(nArgs, ppArgs);
}
