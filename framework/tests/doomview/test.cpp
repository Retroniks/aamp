#include <framework/base/random/random.h>
#include <framework/base/time/timer.h>
#include <framework/base/time/stepinfo.h>
#include <framework/base/container/string.h>
#include <framework/base/math/math.h>
#include <framework/base/math/vec2.h>
#include <framework/base/math/vec3.h>
#include <framework/base/math/vec4.h>
#include <framework/base/math/plane.h>
#include <framework/base/math/linesegment.h>
#include <framework/base/system/system.h>
#include <framework/app/application.h>
#include <framework/app/window.h>
#include <framework/input/inputdrv.h>
#include <framework/graphics/raster/bitmap.h>
#include "render.h"
#include "world.h"
#include "wad.h"

// ----------------------------------------------------------------
// Class:		FDoomApplication
// Description: N/A
// ----------------------------------------------------------------
class FDoomApplication : public FApplication
{
	F_CLASS_DECLARE(FDoomApplication, FApplication);

public:
	virtual bool Initialize(int nArgs, const char** ppArgs, LOptions Options) override
	{
		if (!LSuperClass::Initialize(nArgs, ppArgs, Options))
			return false;

		// Create window
		FWindowInfo WindowInfo;
		WindowInfo.m_Size.x = VP_WIDTH;
		WindowInfo.m_Size.y = VP_HEIGHT;
		WindowInfo.m_FramebufferType = FWindowFramebufferType::CPU;
		m_Window = CreateWindow(WindowInfo);

		// Load WAD
		m_Wad.Open("heretic.wad");
		m_World = m_Wad.LoadMap("E1M1");
		if (!m_World)
			return false;

		m_RenderContext.SetPalette(m_Wad.GetPlayPal());
		m_RenderContext.SetColorMap(m_Wad.GetColorMap());

		return true;
	}

	virtual void Finalize() override
	{
		LSuperClass::Finalize();
	}

	virtual void Update(const FStepInfo& StepInfo) override
	{
		LSuperClass::Update(StepInfo);

		const FInputState& InputState = GetInputState();
		const fp32 dT = StepInfo.GetDeltaTime();
		const fp32 WalkSpeed(3000.0f);
		const fp32 WalkDamping(10.0f);
		const fp32 LookSpeed(20.0f);
		const fp32 LookDamping(10.0f);

		fp32 WantedShearing = 0;

		m_PlayerVel -= WalkDamping * dT * m_PlayerVel;
		m_PlayerAngleVel -= LookDamping * dT * m_PlayerAngleVel;

		if (InputState.IsDown(F_INPUT_KEY_W))
			m_PlayerVel += dT * WalkSpeed * vec3(FMath::Sin(m_PlayerAngle), FMath::Cos(m_PlayerAngle), 0);
		if (InputState.IsDown(F_INPUT_KEY_S))
			m_PlayerVel -= dT * WalkSpeed * vec3(FMath::Sin(m_PlayerAngle), FMath::Cos(m_PlayerAngle), 0);
		if (InputState.IsDown(F_INPUT_KEY_Q))
			m_PlayerVel -= dT * WalkSpeed * vec3(FMath::Sin(m_PlayerAngle + FMath::Numbers<fp32>::PI_HALF), FMath::Cos(m_PlayerAngle + FMath::Numbers<fp32>::PI_HALF), 0);
		if (InputState.IsDown(F_INPUT_KEY_E))
			m_PlayerVel += dT * WalkSpeed * vec3(FMath::Sin(m_PlayerAngle + FMath::Numbers<fp32>::PI_HALF), FMath::Cos(m_PlayerAngle + FMath::Numbers<fp32>::PI_HALF), 0);
		if (InputState.IsDown(F_INPUT_KEY_R))
			m_PlayerVel.z += dT * 1500;
		if (InputState.IsDown(F_INPUT_KEY_F))
			m_PlayerVel.z -= dT * 1500;
		if (InputState.IsDown(F_INPUT_KEY_A))
			m_PlayerAngleVel -= dT * LookSpeed * FMath::Numbers<fp32>::PI_HALF;
		if (InputState.IsDown(F_INPUT_KEY_D))
			m_PlayerAngleVel += dT * LookSpeed * FMath::Numbers<fp32>::PI_HALF;
		if (InputState.IsDown(F_INPUT_KEY_T))
			WantedShearing -= 250;
		if (InputState.IsDown(F_INPUT_KEY_G))
			WantedShearing += 250;

		if (m_PlayerShearing != WantedShearing)
			m_PlayerShearing = FMath::Lerp(m_PlayerShearing, WantedShearing, 5 * dT);

		if (m_PlayerVel.x != 0 || m_PlayerVel.y != 0 || m_PlayerVel.z != 0)
			m_PlayerPos += dT * m_PlayerVel;

		if (m_PlayerAngleVel != 0)
			m_PlayerAngle += dT * m_PlayerAngleVel;

		const DSector* pSector = m_World->GetSector(vec2(m_PlayerPos.x, m_PlayerPos.y));
		fp32 NewZ = pSector->m_FloorHeight + 40;
		m_PlayerPos.z = FMath::Lerp(m_PlayerPos.z, NewZ, 10 * dT);

		if (GetInputState().IsDown(F_INPUT_KEY_ESC))
			Terminate();

		FLog::Print("PFPS: %.0f (%f ms), Nodes: %i, Subsectors: %i          \r", StepInfo.GetDeltaTimeRcp(), StepInfo.GetDeltaTime() * 1000, m_RenderContext.m_Stat_NodesTraversed, m_RenderContext.m_Stat_SubsectorsRendered);
	}

	virtual void Render(FWindow* pWindow, const FStepInfo& StepInfo) override
	{
		uint32* pFramebuffer = pWindow->LockFramebuffer();

		DRenderView View;
		View.SetAngle(m_PlayerAngle);
		View.SetPosition(m_PlayerPos);
		View.SetShearing(m_PlayerShearing);

		m_RenderContext.BeginFrame(DFramebuffer{ pFramebuffer, VP_WIDTH, VP_HEIGHT }, &View);

		m_World->Render(&m_RenderContext);
		//m_World->RenderBlueprint(&m_RenderContext);

		m_RenderContext.EndFrame();

		pWindow->UnlockFramebuffer();
	}

private:
	DWad m_Wad;
	DRenderContext m_RenderContext;
	FSharedPtr<DWorld> m_World;
	FSharedPtr<FWindow> m_Window;

	vec3 m_PlayerPos = vec3(-96, 784, 96.0f);
	vec3 m_PlayerVel;
	fp32 m_PlayerAngle = 0;
	fp32 m_PlayerAngleVel = 0;
	fp32 m_PlayerShearing = 0;
};

int FMain(int nArgs, const char** ppArgs)
{
	static FDoomApplication App;
	return App.Main(nArgs, ppArgs);
}
