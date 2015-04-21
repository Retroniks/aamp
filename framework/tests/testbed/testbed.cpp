#include <framework/base/base.h>
#include <framework/base/random/random.h>
#include <framework/base/container/map.h>
#include <framework/base/container/path.h>
#include <framework/base/container/string.h>
#include <framework/base/concurrency/atomic.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/math/math.h>
#include <framework/base/math/mat4.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/interval.h>
#include <framework/base/time/timer.h>
#include <framework/app/application.h>
#include <framework/app/window.h>
#include <framework/gpu/gpu_context.h>
#include <framework/gpu/gpu_command.h>

F_CLASS_LINK(FInputDriver_SDL);
F_CLASS_LINK(FGpuContext_OpenGL_SDL);

FMutex m_RenderingMutex;

void RenderThreadEntry(FThread* pThread, void* pUserData);

class FTestApplication : public FApplication
{
	F_CLASS_DECLARE(FTestApplication, FApplication);

public:
	virtual bool Initialize()
	{
		if (!LSuperClass::Initialize())
			return false;

		m_bCloseSecondary = false;

		// Create main window
		FWindowCreateInfo MainWindowInfo;
		MainWindowInfo.m_GpuContextName = "OpenGLDrv";
		m_MainWindow = CreateWindow(MainWindowInfo);
		m_MainWindow->m_OnClose += FDelegate0<>::MemberConstruct<LThisClass, &LThisClass::OnCloseMainWindow>(this);

		// Create secondary window
		FWindowCreateInfo SecondaryWindowInfo;
		SecondaryWindowInfo.m_Width = 300;
		SecondaryWindowInfo.m_Height = 720;
		SecondaryWindowInfo.m_bShareContext = true;
		SecondaryWindowInfo.m_GpuContextName = "OpenGLDrv";
		m_SecondaryWindow = CreateWindow(SecondaryWindowInfo);
		m_SecondaryWindow->m_OnClose += FDelegate0<>::MemberConstruct<LThisClass, &LThisClass::OnCloseSecondaryWindow>(this);

		// Create render thread
		m_MainWindow->GetGpuContext()->Deactivate();
		m_SecondaryWindow->GetGpuContext()->Deactivate();
		m_RenderThread.Create("Render", RenderThreadEntry, this);

		return true;
	}

	virtual void Finalize()
	{
		LSuperClass::Finalize();

		m_RenderThread.Terminate();
	}

	virtual void Tick(const FStepInfo& StepInfo)
	{
		LSuperClass::Tick(StepInfo);

		if (m_bCloseSecondary)
		{
			F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);
			m_SecondaryWindow.Reset();
		}

		if (GetInputState().IsDown(F_INPUT_KEY_ESC))
			Terminate();
	}

	void OnCloseMainWindow()
	{
		Terminate();
	}

	void OnCloseSecondaryWindow()
	{
		m_bCloseSecondary = true;
	}

	FSharedPtr<FWindow> m_MainWindow;
	FSharedPtr<FWindow> m_SecondaryWindow;
	FThread m_RenderThread;
	bool m_bCloseSecondary;
};

void RenderThreadEntry(FThread* pThread, void* pUserData)
{
	FTestApplication* pApp = (FTestApplication*)pUserData;

	while (!pThread->IsTerminating())
	{
		m_RenderingMutex.Lock();

		// Render main window
		{
			FGpuCommand_Clear ClearCommand;
			ClearCommand.EnableColorClear(FColor128f(1.0f, 0.5f, 0.25f, 1.0f));

			FGpuCommand* aCommandBuffer[] = { &ClearCommand };
			FGpuContext* pContext = pApp->m_MainWindow->GetGpuContext();

			pContext->Activate();
			pContext->Submit(aCommandBuffer, F_STATICARRAYLENGTH(aCommandBuffer), 0);
			pContext->PageFlip();
		}

		// Render secondary window
		if (pApp->m_SecondaryWindow)
		{
			FGpuCommand_Clear ClearCommand;
			ClearCommand.EnableColorClear(FColor128f(0.25f, 0.5f, 1.0f, 1.0f));

			FGpuCommand* aCommandBuffer[] = { &ClearCommand };
			FGpuContext* pContext = pApp->m_SecondaryWindow->GetGpuContext();

			pContext->Activate();
			pContext->Submit(aCommandBuffer, F_STATICARRAYLENGTH(aCommandBuffer), 0);
			pContext->PageFlip();
		}

		m_RenderingMutex.Unlock();
	}
}

int FMain(int nArgs, const char** ppArgs)
{
	FTestApplication App;
	return App.Main(nArgs, ppArgs);
}
