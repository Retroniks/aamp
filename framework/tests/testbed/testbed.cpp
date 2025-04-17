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
#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_command.h>
#include <framework/graphics/gpu/gpu_thread.h>

F_CLASS_LINK(FInputDriver_SDL);
F_CLASS_LINK(FGpuContext_OpenGL3_SDL);

// ----------------------------------------------------------------
// Class:		FTestApplication
// Description: N/A
// ----------------------------------------------------------------
class FTestApplication : public FApplication, public FWindowCallbacks
{
	F_CLASS_DECLARE(FTestApplication, FApplication);

public:
	virtual bool Initialize(int nArgs, const char** ppArgs, LOptions Options) override
	{
		if (!LSuperClass::Initialize(nArgs, ppArgs, Options))
			return false;

		// Create main window
		FWindowInfo MainWindowInfo;
		MainWindowInfo.m_GpuContextInfo.m_ClassName = "OpenGL3Drv";
		m_MainWindow = CreateWindow(MainWindowInfo);
		m_MainWindow->SetCallbacks(this);

		// Create secondary window
		FWindowInfo SecondaryWindowInfo;
		SecondaryWindowInfo.m_Size = ivec2(300, 720);
		SecondaryWindowInfo.m_GpuContextInfo.m_bShare = true;
		SecondaryWindowInfo.m_GpuContextInfo.m_ClassName = "OpenGL3Drv";
		m_SecondaryWindow = CreateWindow(SecondaryWindowInfo);
		m_SecondaryWindow->SetCallbacks(this);

		// Create render thread
		m_MainWindow->GetGpuContext()->Deactivate();
		m_SecondaryWindow->GetGpuContext()->Deactivate();

		m_GpuThread.Create();

		return true;
	}

	virtual void Finalize() override
	{
		LSuperClass::Finalize();

		m_GpuThread.Terminate();
	}

	virtual void Update(const FStepInfo& StepInfo) override
	{
		LSuperClass::Update(StepInfo);

		if (m_bCloseSecondary)
		{
			m_GpuThread.Wait();
			m_SecondaryWindow.Reset();
		}

		if (GetInputState().IsDown(F_INPUT_KEY_ESC))
			Terminate();
	}

	virtual void BeginRender() override
	{
		m_GpuThread.Wait();
	}

	virtual void Render(FWindow* pWindow, const FStepInfo& /*StepInfo*/) override
	{
		// Render
		{
			static FGpuCommand_PageFlip PageFlipCommand;

			// Render main window
			if (pWindow == m_MainWindow)
			{
				static FGpuCommand_Clear ClearCommand;
				ClearCommand.ClearColor(FColor128f(1.0f, 0.5f, 0.25f, 1.0f));

				static FGpuCommand* aCommandBuffer[] = { &ClearCommand, &PageFlipCommand };
				FGpuContext* pContext = m_MainWindow->GetGpuContext();

				static FGpuCommandBufferDesc CommandBufferDesc(aCommandBuffer, F_STATICARRAYLENGTH(aCommandBuffer), 0);

				m_GpuThread.Submit(pContext, &CommandBufferDesc);
			}

			// Render secondary window
			if (pWindow == m_SecondaryWindow)
			{
				static FGpuCommand_Clear ClearCommand;
				ClearCommand.ClearColor(FColor128f(0.25f, 0.5f, 1.0f, 1.0f));

				static FGpuCommand* aCommandBuffer[] = { &ClearCommand, &PageFlipCommand };
				FGpuContext* pContext = m_SecondaryWindow->GetGpuContext();

				static FGpuCommandBufferDesc CommandBufferDesc(aCommandBuffer, F_STATICARRAYLENGTH(aCommandBuffer), 0);

				m_GpuThread.Submit(pContext, &CommandBufferDesc);
			}
		}
	}

	virtual void OnWindowClose(FWindow* pWindow) override
	{
		if (pWindow == m_MainWindow)
			Terminate();
		else if (pWindow == m_SecondaryWindow)
			m_bCloseSecondary = true;
	}

	virtual void OnWindowExposed(FWindow*) override { }
	virtual void OnWindowFocusChanged(FWindow*, bool /*bFocus*/) override { }
	virtual void OnWindowResize(FWindow*, const ivec2& /*NewSize*/) override { }
	virtual void OnDropFile(FWindow*, const FPath& /*File*/) override { }
	virtual void OnDropText(FWindow*, const FString& /*Text*/) override { }

private:
	FSharedPtr<FWindow> m_MainWindow;
	FSharedPtr<FWindow> m_SecondaryWindow;
	FGpuThread m_GpuThread;
	bool m_bCloseSecondary = false;
};

int FMain(int nArgs, const char** ppArgs)
{
	static FTestApplication App;
	return App.Main(nArgs, ppArgs);
}
