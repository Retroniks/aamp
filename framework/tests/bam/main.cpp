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

	NInputKit::CMouseController Mouse;
	NInputKit::CKeyboardController Keyboard;
	NInputKit::CController::SEvent Event;
	NInputKit::Initialize();
	NInputKit::AddController(&Mouse);
	NInputKit::AddController(&Keyboard);
	Mouse.UseButtonEvents(true);
	Keyboard.UseKeyEvents(true);
	Keyboard.UseCharEvents(true);

	NAudioKit::Initialize(48000, 2);
	NAudioKit::CModule Module;
	NAudioKit::CModulePlayer Player;

	CLog::Write("Loading mod... %s\n", Module.Load(CBufferedFileReader("d:/testsongs/SCRM300.wop.s3m")) ? "OK" : "Failed");

	Player.Start(Module, false);

	CTexture t;	
	t.Create(Img);
	t.SetWrap(CTexture::WRAP_CLAMP_TO_EDGE);
	t.SetFilter(CTexture::FILTER_LINEAR, CTexture::FILTER_LINEAR);

	int x = 0, y = 0;
	int w = t.GetWidth();
	int h = t.GetHeight();
	bool Run = true;

	do
	{
		x += Mouse.GetMovementX();
		y += Mouse.GetMovementY();

		while (Mouse.GetEvent(Event))
		{
			if (Event.m_Flags & NInputKit::FLAG_PRESSED)
			{
				if (Event.m_Key == 0)
					NGraphics::SetColor(255, 64, 64);
				else
					NGraphics::SetColor(0, 64, 64);
			}
			else
				NGraphics::SetColor(255, 255, 255);
		}

		while (Keyboard.GetEvent(Event))
		{
			if (Event.m_Key == NInputKit::KEY_ESC)
				Run = false;
			else if (Event.m_Flags == NInputKit::FLAG_PRESSED && Event.m_Char > 0)
				CLog::Write("%c", Event.m_Char);
		}

		t.Bind();

		NGraphics::CheckError();
		NGraphics::ClearBuffers(NGraphics::BUFFER_COLOR | NGraphics::BUFFER_DEPTH);
		NGraphics::QuickDrawRect(x, y, w, h, 0, 0, 1, 1);
		NGraphics::GetContext()->SwapBuffers();
		NInputKit::Update();
	} while (Run);

	NGraphics::GetContext()->Destroy();
	NInputKit::Finalize();
	NAudioKit::Finalize();
}
