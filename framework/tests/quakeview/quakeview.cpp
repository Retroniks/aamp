#include <framework/base/timer.h>
#include <framework/base/system/system.h>
#include <framework/base/math/mathutil.h>
#include <framework/render/camera.h>
#include "../doomview/display.h"
#include "pak.h"
#include "bsp2.h"
#include "rasterizer.h"

#define WIN32_LEAN_AND_MEAN
#define WIN32_EXTRA_LEAN
#define VC_EXTRA_LEAN
#include <windows.h>
bool IsKeyDown(int Key)
{
	return (GetAsyncKeyState(Key) & 0x8000) != 0;
}

void main()
{
	PAK Pak;
	BSP2World World;

	Pak.Open("pak0.pak");

	FSharedPtr<FReader> Stream;

	if (!Pak.GetFile("maps/demo1.bsp", Stream))
		return;

	DDisplay Display;
	Display.Open(640, 480);

	mat4 M;
	M.ConstructRotationX(-F_FP32_PIHALF);

	vec3 Pos = M*vec3(128, -320, 32);

	FCamera Camera;
	//Camera.SetUp(vec3(0, 0, 1));
	//Camera.SetForward(vec3(0, 1, 0));
	Camera.SetPosition(Pos);

	QFramebuffer Framebuffer(Display.GetWidth(), Display.GetHeight(), Display.GetBuffer());
	QRasterizer Raster(Framebuffer);
	Raster.SetProjectionMatrix(FMathUtil::ProjectionPerspective(FMathUtil::DegToRad(90.0f), 1.333f, 1.0f, 1000.0f));

	World.Load(*Stream);

	FTimer TimerFPS;
	FTimer TimerPFPS;
	fp32 dt = 0.0f;
	const fp32 MoveSpeed = 50.0f;
	const fp32 LookSpeed = 0.5f;

	vec3 CameraVel;
	vec2 CameraAngle;

	while (1)
	{
		TimerFPS.Start();

		fp64 Time = (FPlatform::GetTime() - FTime()).ToSeconds();

		Display.Clear();

		if (IsKeyDown('W'))
			CameraVel += dt*MoveSpeed*Camera.GetForward();
		if (IsKeyDown('S'))
			CameraVel -= dt*MoveSpeed*Camera.GetForward();
		if (IsKeyDown('Q'))
			CameraVel -= dt*MoveSpeed*Camera.GetRight();
		if (IsKeyDown('E'))
			CameraVel += dt*MoveSpeed*Camera.GetRight();
		if (IsKeyDown('R'))
			CameraVel += dt*MoveSpeed*Camera.GetUp();
		if (IsKeyDown('F'))
			CameraVel -= dt*MoveSpeed*Camera.GetUp();
		if (IsKeyDown('A'))
			CameraAngle.x -= dt*LookSpeed;
		if (IsKeyDown('D'))
			CameraAngle.x += dt*LookSpeed;

		Camera.Move(CameraVel);
		Camera.Look(CameraAngle);

		CameraVel -= CameraVel*dt*10;
		CameraAngle -= CameraAngle*dt*10;

		Raster.SetModelViewMatrix(Camera.GetViewTransform()*M);

		TimerPFPS.Start();
		World.Render(Raster, Camera.GetPosition()*M);
		TimerPFPS.Stop();

		Display.PageFlip();

		TimerFPS.Stop();

		{
			dt = (fp32)TimerFPS.Reset();
			fp32 pdt = (fp32)TimerPFPS.Reset();
			FLog::Print("FPS: %.0f (%.1f ms), PFPS: %.0f         \r", 1.0f/dt, dt*1000, 1.0f/pdt);
		}
	}

	Display.Close();

	return;
}
