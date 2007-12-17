#include <cstdio>
#include <framework/base/log.h>
#include <framework/base/file.h>
#include <framework/base/scoped_ptr.h>
#include <framework/base/propertyfile.h>
#include <framework/base/propertycontainer.h>

#include <framework/input/inputkit.h>

#include <framework/audio/audiokit.h>
#include <framework/audio/module/module.h>
#include <framework/audio/module/player.h>

#include <framework/graphics/graphics.h>
#include <framework/graphics/texture.h>

#include <framework/gui/gui.h>
#include <framework/gui/components.h>

#include <framework/system/resourcecontainer.h>

#include <windows.h>

using namespace NFramework;

static class CStdOutLogger : public CLog::CLogger
{
	void Write(const char *pStr)
	{
		printf(pStr);
		OutputDebugString(pStr);
	}
} Logger;

void Main()
{
	NGraphics::CreateContext(800, 600, 32, 24, 8);
	NGraphics::QuickLoadOrthoProjection();
	NGraphics::SetCullFace(false);
	NGraphics::SetDepthTest(false);
	NGraphics::SetTextureRect(true);
	NGraphics::SetAlphaTest(true);
	NGraphics::SetAlphaFunc(NGraphics::FUNC_GREATER, 0.5f);

	// Test InputKit
	NInputKit::CMouseController Mouse;
	NInputKit::CKeyboardController Keyboard;
	NInputKit::CController::SEvent Event;
	NInputKit::Initialize();
	NInputKit::AddController(&Mouse);
	NInputKit::AddController(&Keyboard);
	Mouse.UseButtonEvents(true);
	Keyboard.UseKeyEvents(true);
	Keyboard.UseCharEvents(true);

	// Test AudioKit
	NAudioKit::Initialize(48000, 2);
	NAudioKit::CModule Module;
	NAudioKit::CModulePlayer Player;

	CLog::Write("Loading mod... %s\n", Module.Load(CBufferedFileReader("../audio/songs/dd8bit.xm")) ? "OK" : "Failed");

	Player.Start(Module, false);

	// Test Gui
	CGUI Gui;
	CSkin Skin;
	CWindow* pWindow = new CWindow("Window", 50, 50, 400, 300);

//	Skin.Load(CBufferedFileReader("editor.skin"));
//	Gui.Initialize(Skin);
//	Gui.SetFlag(CGUI::FLAG_SHOW_CURSOR, true);
//	Gui.AddComponenet(pWindow);
//	Gui.SpawnMessageBox("Welcome to a test bed", "Welcome");
	bool Run = true;

	// Test PropertyContainers
	CStringPropertyContainer p;
	p.SetValue("name", "Markus Buretorp");
	p.SetValue("age", 25);
	p.SetValue("balance", 0.85f);

	CPropertyFile File;
//	File.Write(CFileWriter("d:/test.txt"), p);
	File.Read("propfile.txt");

	do
	{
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

		NGraphics::CheckError();
		NGraphics::ClearBuffers(NGraphics::BUFFER_COLOR | NGraphics::BUFFER_DEPTH);

		Gui.Update();
		Gui.Draw();

		NGraphics::GetContext()->SwapBuffers();
		NInputKit::Update();
		NMemoryManager::ValidateMemoryBlocks();
	} while (Run);

	NGraphics::GetContext()->Destroy();
	NInputKit::Finalize();
	NAudioKit::Finalize();
}

int main()
{
	CLog::Attach(&Logger);

	Main();

	NMemoryManager::DumpMemoryBlocks();
}
