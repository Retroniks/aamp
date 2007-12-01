#include <cstdio>
#include <framework/base/log.h>
#include <framework/base/file.h>

#include <framework/input/inputkit.h>

#include <framework/audio/audiokit.h>
#include <framework/audio/module/module.h>
#include <framework/audio/module/player.h>

#include <framework/graphics/image.h>
#include <framework/graphics/graphics.h>
#include <framework/graphics/texture.h>

#include <framework/system/resourcecontainer.h>

#include <windows.h>

using namespace NFramework;

class CStdOutLogger : public CLog::CLogger
{
	void Write(const char *pStr)
	{
		printf(pStr);
		OutputDebugString(pStr);
	}
};

int main()
{
	CLog::Attach(new CStdOutLogger);

	CImage Img;
	if (!Img.Load(CFileReader("d:/foo.png")))
		return 1;

	NGraphics::CreateContext(800, 600, 32, 24, 8);
	NGraphics::QuickLoadOrthoProjection();
	NGraphics::SetCullFace(false);
	NGraphics::SetDepthTest(false);
	NGraphics::SetTexture2D(true);

	NInputKit::CKeyboardController Keyboard;
	NInputKit::Initialize();
	NInputKit::AddController(&Keyboard);

	NAudioKit::Initialize(48000, 2);
	NAudioKit::CModule Module;
	NAudioKit::CModulePlayer Player;

	CLog::Write("Loading mod... %s\n", Module.Load(CBufferedFileReader("d:/temp/cv.s3m")) ? "OK" : "Failed");

	Player.Start(Module, false);

	CTexture t;	
	t.Create(Img);
	t.SetWrap(CTexture::WRAP_CLAMP_TO_EDGE);
	t.SetFilter(CTexture::FILTER_LINEAR, CTexture::FILTER_LINEAR);

	int Frame = 0;

	do
	{
		int w = t.GetWidth() * Abs(Cos(Frame / 100.0f)) + 100;
		int h = t.GetHeight() * Abs(Sin(Frame / 133.0f)) + 100;

		t.Bind();

		NGraphics::CheckError();
		NGraphics::ClearBuffers(NGraphics::BUFFER_COLOR | NGraphics::BUFFER_DEPTH);
		NGraphics::QuickDrawRect(0, 0, w, h, 0, 0, 1, 1);
		NGraphics::GetContext()->SwapBuffers();
		NInputKit::Update();

		Frame++;
	} while (!Keyboard.IsKeyPressed('A'));

	NGraphics::GetContext()->Destroy();
	NInputKit::Finalize();
	NAudioKit::Finalize();
}
