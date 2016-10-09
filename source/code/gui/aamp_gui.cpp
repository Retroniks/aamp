// ----------------------------------------------------------------
// File: aamp_gui.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/propertyutil.h>
#include <framework/app/commandline.h>
#include <framework/gpu/gpu_context.h>
#include <framework/gpu/gpu_command.h>
#include <framework/ui/classlink.h>
#include <framework/ui/widget/ui_propertygrid.h>
#include "aamp_gui.h"

F_CLASS_LINK(FInputDriver_SDL);
F_CLASS_LINK(FGpuContext_OpenGL_SDL);
F_CLASS_LINK(FAudioDriver_PortAudio);

//#define AAMP_USE_GPU_THREAD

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

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool FModulePlayerGUIApp::Initialize(int nArgs, const char** ppArgs)
{
	if (!LSuperClass::Initialize(nArgs, ppArgs))
		return false;

	FCommandLine CommandLine;
	if (CommandLine.Parse(nArgs, ppArgs, g_CommandLineDecl))
	{
		FString BasePath;
		if (CommandLine.GetSwitch(SWITCH_BASEPATH, &BasePath))
			m_BasePath = FPath::ConstructDirectory(BasePath);
	}
	else
		return false;

	// Preferences
	LoadPreferences();

	// Initialize user interface
	{
		FStyleSheet::LBitmapLoader BitmapLoader = FStyleSheet::LBitmapLoader::MemberConstruct<LThisClass, &LThisClass::LoadBitmap>(this);
		FStyleSheet::LTypeFaceLoader TypeFaceLoader = FStyleSheet::LTypeFaceLoader::MemberConstruct<LThisClass, &LThisClass::LoadTypeFace>(this);
		m_StyleSheet.Load(ResolvePath("ui/default.uistyle"), BitmapLoader, TypeFaceLoader);

		FSharedPtr<FWidget> RootWidget = m_UserInterface.InstanceLayoutFile(ResolvePath("ui/layout/main.ui"));
		m_UserInterface.SetRootWidget(RootWidget);

		LoadMenus();
	}

	// Create main window
	FWindowInfo MainWindowInfo;
	MainWindowInfo.m_Width = 900;
	MainWindowInfo.m_Height = 400;
	MainWindowInfo.m_Caption = "aamp GUI";
	MainWindowInfo.m_bHidden = true;
	MainWindowInfo.m_bResizeable = true;
	MainWindowInfo.m_bResizeContent = true;
	MainWindowInfo.m_GpuContextInfo.m_ClassName = "OpenGLDrv";
	MainWindowInfo.m_GpuContextInfo.m_SwapInterval = 1;
	m_MainWindow = CreateWindow(MainWindowInfo);
	m_MainWindow->SetCallbacks(this);

	// Load shaders
	m_MainWindow->GetGpuContext()->LoadPrograms(ResolvePath("ui/shader/"));

	// Create render context
	m_RenderContext.Create(m_MainWindow->GetGpuContext(), F_KIBIBYTES(512), F_KIBIBYTES(2048), F_KIBIBYTES(512), F_KIBIBYTES(64), nullptr);
	m_RenderContext.DeclarePass(0, "UI", 512, false);

	// Create render thread
#if defined AAMP_USE_GPU_THREAD
	m_MainWindow->GetGpuContext()->Deactivate();
	m_GpuThread.Create();
#endif

	return true;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::Finalize()
{
	LSuperClass::Finalize();

	m_GpuThread.Terminate();
}

// ----------------------------------------------------------------
// Function:	Update
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::Update(const FStepInfo& StepInfo)
{
	LSuperClass::Update(StepInfo);

	const bool bFocus = m_MainWindow->HaveMouseFocus() || m_MainWindow->HaveKeyboardFocus();
	SetMaxFPS(bFocus ? 65 : 35);

	//FProcessInfo ProcessInfo = FSystem::GetProcessInfo();
	//FLog::Print("CPU: %i%%, Mem: %iK\n", ProcessInfo.m_CPUUsage, ProcessInfo.m_MemoryUsageKB);
}

// ----------------------------------------------------------------
// Function:	Render
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::Render(FWindow* pWindow, const FStepInfo& StepInfo)
{
	FGpuContext* pGpuContext = pWindow->GetGpuContext();

	// Viewport
	FViewport Viewport(pGpuContext->GetBackbufferSize());
	Viewport.SetOrthographicProjection();

	// Update UI
	m_UserInterface.UpdateAndPaint(&m_StyleSheet, &m_Canvas, Viewport.GetRect(), GetInputState(), StepInfo);

	// Sync with previous frame
#if defined AAMP_USE_GPU_THREAD
	m_GpuThread.Wait();
#endif

	m_RenderContext.Clear();
	m_RenderContext.PushViewport(&Viewport);

	m_Canvas.Render(&m_RenderContext, 0, 0, 1000);

	if (!m_RenderContext.IsEmptyPass(0))
	{
		m_RenderContext.AddPageFlip(0, F_INT32_MAX);

#if	defined AAMP_USE_GPU_THREAD
		m_RenderContext.SubmitPass(0, m_GpuThread, pGpuContext);
#else
		m_RenderContext.SubmitPass(0, pGpuContext);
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
void FModulePlayerGUIApp::OnInputEvent(const FInputState& InputState, const FInputEvent& InputEvent)
{
	m_UserInterface.HandleInputEvent(InputState, InputEvent);
}

// ----------------------------------------------------------------
// Function:	OnExposed
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::OnExposed(FWindow*)
{
	m_UserInterface.RepaintAll();
}

// ----------------------------------------------------------------
// Function:	SetPreferences
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::SetPreferences(const FPropertyMapStringKey& Preferences)
{
	m_Preferences = Preferences;

	SavePreferences();
	ApplyPreferences();
}

// ----------------------------------------------------------------
// Function:	LoadPreferences
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::LoadPreferences()
{
	// Read template
	FPropertyUtil::ParseText("../ui/preferences_template.upf", m_PreferencesTemplate);

	// Generate default preferences
	FSharedPtr<FPropertyGrid> PreferencesWidget = FWidget::New<FPropertyGrid>(&m_UserInterface);
	PreferencesWidget->Create(m_PreferencesTemplate, FPropertyMapStringKey());
	const FPropertyMapStringKey& DefaultPreferences = PreferencesWidget->GetFinalProperties();

	// Read preferences
	if (!FPropertyUtil::ParseText("d:/preferences.upf", m_Preferences))
		m_Preferences = DefaultPreferences;

	// Check version
	if (DefaultPreferences.GetPropertyValue<int>("VERSION") != m_Preferences.GetPropertyValue<int>("VERSION"))
		m_Preferences = DefaultPreferences;

	// Re-save and apply
	SavePreferences();
	ApplyPreferences();
}

// ----------------------------------------------------------------
// Function:	SavePreferences
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::SavePreferences()
{
	FPropertyUtil::WriteText("d:/preferences.upf", m_Preferences);
}

// ----------------------------------------------------------------
// Function:	ApplyPreferences
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::ApplyPreferences()
{
}

// ----------------------------------------------------------------
// Function:	LoadMenus
// Description: N/A
// ----------------------------------------------------------------
void FModulePlayerGUIApp::LoadMenus()
{
	const FPath Path = FPath::ConstructFilename(ResolvePath("ui/layout/persistent/*.ui"));

	FFileCollectWalker FileCollector(true);
	FFileSystem::Walk(Path, true, &FileCollector);

	for (int i = 0; i < FileCollector.GetNum(); i++)
		F_VERIFY(m_UserInterface.LoadLayout(FileCollector.GetFile(i)));
}

// ----------------------------------------------------------------
// Function:	LoadBitmap
// Description: N/A
// ----------------------------------------------------------------
bool FModulePlayerGUIApp::LoadBitmap(const FString& Filename, FBitmap& rBitmap)
{
	return rBitmap.Read(ResolvePath(Filename));
}

// ----------------------------------------------------------------
// Function:	LoadTypeFace
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<const FTypeFace> FModulePlayerGUIApp::LoadTypeFace(const FString& Name)
{
	FSharedPtr<FTypeFace> TypeFace = FClassFactory::Create<FTypeFace>();
	FBlockFileReader File(ResolvePath(Name));
	if (TypeFace->Load(File))
		return TypeFace;

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	GetInstance
// Description: N/A
// ----------------------------------------------------------------
FModulePlayerGUIApp& FModulePlayerGUIApp::GetInstance()
{
	static FModulePlayerGUIApp App;
	return App;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description: N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	return FModulePlayerGUIApp::GetInstance().Main(nArgs, ppArgs);
}
