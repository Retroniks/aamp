#include <framework/base/libc.h>
#include <framework/base/string.h>
#include <framework/base/random.h>
#include <framework/base/timer.h>
#include <framework/base/stepinfo.h>
#include <framework/math/mathutil.h>
#include <framework/math/vec2.h>
#include <framework/math/vec3.h>
#include <framework/math/vec4.h>
#include <framework/math/plane.h>
#include <framework/math/linesegment.h>
#include <framework/math/intersect.h>
#include <framework/input/inputdrv.h>
#include <framework/render/image.h>
#include <framework/render/color.h>
#include <framework/system/system.h>
#include <framework/system/thread.h>
#include "display.h"
#include "render.h"
#include "world.h"
#include "wad.h"

//void R_RenderWorld(DRenderContext* pRC)
//{
//	const int nEdges = 8;
//	DEdge Edges[nEdges];
//
//	for (int i = 0; i < nEdges; i++)
//	{
//		fp32 a0 = F_FP32_PI2 * i / nEdges;
//		fp32 a1 = F_FP32_PI2 * (i+1) / nEdges;
//		fp32 s0 = FSin(a0);
//		fp32 s1 = FSin(a1);
//		fp32 c0 = FCos(a0);
//		fp32 c1 = FCos(a1);
//		Edges[i].m_Vertices[1] = 4*vec2(c0, s0);
//		Edges[i].m_Vertices[0] = 4*vec2(c1, s1);
//		Edges[i].m_iLowerTexture = i % 6;
//		Edges[i].Precalc();
//	}
//
//	for (int i = 0; i < nEdges; i++)
//	{
//		const DEdge& e = Edges[i];
//		pRC->RenderWall(e.m_Vertices[0], e.m_Vertices[1], 1.5f, -0.5f, e.m_TexU[0], e.m_TexU[1], &g_Textures[e.m_iLowerTexture]);
//	}
//}

#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <windows.h>
bool IsKeyDown(int Key)
{
	return (GetAsyncKeyState(Key) & 0x8000) != 0;
}

int main()
{
	fp32 Normal = F_FP32_MIN;
	fp32 Denormal = F_FP32_MIN/2.0f;
	fp32 Test = Normal + Denormal - Normal;

	DWad Wad;
	Wad.Open("c:/jdoom/jdoom/doom2.wad");

	FSharedPtr<DWorld> World = Wad.LoadMap("MAP16");
	if (!World)
		return 1;

	DDisplay Display;
	DRenderContext RenderContext(&Display);
	RenderContext.SetPalette(Wad.GetPlayPal());
	RenderContext.SetColorMap(Wad.GetColorMap());

	Display.Open(VP_WIDTH, VP_HEIGHT);

	FTimer TimerFPS;
	FTimer TimerRFPS;
	fp32 dT = 0;

	vec3 PlayerPos = vec3(-96, 784, 64.0f);
	vec3 PlayerVel;
	fp32 PlayerAngle = 0;
	fp32 PlayerAngleVel = 0;
	fp32 PlayerShearing = 0;

	const fp32 WalkSpeed(3000.0f);
	const fp32 WalkDamping(10.0f);
	const fp32 LookSpeed(20.0f);
	const fp32 LookDamping(10.0f);

	FSystem::Trace("\n\n");

	do
	{
		TimerRFPS.Start();

		// Input
		{
			FStepInfo StepInfo;
			NInputKit::Update(StepInfo);

			fp32 WantedShearing = 0;

			PlayerVel -= WalkDamping*dT*PlayerVel;
			PlayerAngleVel -= LookDamping*dT*PlayerAngleVel;

			if (IsKeyDown('W'))
				PlayerVel += dT * WalkSpeed * vec3(FSin(PlayerAngle), FCos(PlayerAngle), 0);
			if (IsKeyDown('S'))
				PlayerVel -= dT * WalkSpeed * vec3(FSin(PlayerAngle), FCos(PlayerAngle), 0);
			if (IsKeyDown('Q'))
				PlayerVel -= dT * WalkSpeed * vec3(FSin(PlayerAngle+F_FP32_PIHALF), FCos(PlayerAngle+F_FP32_PIHALF), 0);
			if (IsKeyDown('E'))
				PlayerVel += dT * WalkSpeed * vec3(FSin(PlayerAngle+F_FP32_PIHALF), FCos(PlayerAngle+F_FP32_PIHALF), 0);
			if (IsKeyDown('R'))
				PlayerVel.z += dT * 1500;
			if (IsKeyDown('F'))
				PlayerVel.z -= dT * 1500;
			if (IsKeyDown('A'))
				PlayerAngleVel -= dT * LookSpeed * F_FP32_PIHALF;
			if (IsKeyDown('D'))
				PlayerAngleVel += dT * LookSpeed * F_FP32_PIHALF;
			if (IsKeyDown('T'))
				WantedShearing -= 250;
			if (IsKeyDown('G'))
				WantedShearing += 250;

			if (PlayerShearing != WantedShearing)
				PlayerShearing = FLerp(PlayerShearing, WantedShearing, 5*dT);

			if (PlayerVel.x != 0 || PlayerVel.y != 0 || PlayerVel.z != 0)
			{
				vec3 NewPos = PlayerPos + dT * PlayerVel;
				//int iBlock = g_pMapData[int(NewPos.Sy)*16 + FTrunc(NewPos.Sx)];
				//if (iBlock >= 0)
				//{
				//	fp32 HeightDiff = g_pBlocks[iBlock].m_FloorHeight - (PlayerPos.z - fp32(0.5f));
				//	if (HeightDiff < fp32(0.4f))
				//		PlayerPos = NewPos;
				//}
				//else
					PlayerPos = NewPos;
			}

			if (PlayerAngleVel != 0)
				PlayerAngle += dT * PlayerAngleVel;
		}

		{
			//int iBlock = g_pMapData[FTrunc(PlayerPos.Sy)*16 + FTrunc(PlayerPos.Sx)];
			//fp32 NewZ = fp32(0.5f);

			//if (iBlock >= 0 && g_pBlocks[iBlock].m_FloorHeight < g_pBlocks[iBlock].m_CeilingHeight)
			//	NewZ = g_pBlocks[iBlock].m_FloorHeight + fp32(0.5f);

			//PlayerPos.z = FLerp(PlayerPos.z, NewZ, 10*dT);
			//PlayerPos.z += 0.1f*FSin(2*FGetTime32());
		}

		// Render view
		{
			TimerFPS.Start();

			DRenderView View;
			View.SetAngle(PlayerAngle);
			View.SetPosition(PlayerPos);
			View.SetShearing(PlayerShearing);

			RenderContext.BeginFrame(&View);

			//R_RenderWorld(&RenderContext);
			//World->RenderBlueprint(&Display);

			World->Render(&RenderContext);

			RenderContext.EndFrame();

			TimerFPS.Stop();
		}

		Display.PageFlip();

#ifdef F_ENABLE_PROFILER
		FProfiler::Reset();
#endif
		//FThread_Sleep(0.001f);

		dT = fp32(TimerRFPS.Reset());

		{
			fp32 t = TimerFPS.Reset();
			FSystem::Trace("FPS: %.0f (%.1f ms), Nodes: %i, Leafs: %i          \r", 1.0f/t, t*1000, RenderContext.m_Stat_NodesTraversed, RenderContext.m_Stat_LeafsRendered);
		}
	}
	while (!IsKeyDown('P'));

	return 0;
}
