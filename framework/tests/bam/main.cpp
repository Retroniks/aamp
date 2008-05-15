//#include <map>
//#include <vector>
#include <cstdio>
//#include <cstdlib>
#include <framework/base/log.h>
#include <framework/base/file.h>
#include <framework/base/timer.h>
#include <framework/base/huffman.h>
#include <framework/base/scoped_ptr.h>
#include <framework/base/propertyfile.h>
#include <framework/base/propertycontainer.h>

#include <framework/input/inputkit.h>

#include <framework/audio/audiokit.h>
#include <framework/audio/module/module.h>
#include <framework/audio/module/player.h>
#include <framework/audio/mixer/effects/delay.h>
#include <framework/audio/mixer/effects/chorus.h>
#include <framework/audio/mixer/effects/equalizer.h>

#include <framework/graphics/graphics.h>
#include <framework/graphics/texture.h>

using namespace NFramework;

class CStdOutLogger : public CLog::ILogger
{
	void Write(const char *pStr)
	{
		printf(pStr);
 	}
};

/*
class CTrackerDialog : public CGui::CFrame
{
public:
	CTrackerDialog()
	{
		m_Window = CGui::CSharedComponentPtr(new CWindow("Window", 50, 50, 400, 300));

		SubscribeEvent(CGui::EVENT_DESTROY, m_Window);
	}

	void Show()
	{
	}

	void HandleEvent(CGui::EEvent Event, CGui::CSharedComponentPtr &rComponent)
	{

	}

private:
	CGui::CSharedComponentPtr m_Window;;
};
*/
/*
void Main()
{
	NGraphics::CreateContext(800, 600, 32, 24, 8);
	NGraphics::QuickLoadOrthoProjection();
	NGraphics::SetBackfaceCulling(false);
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
	Keyboard.SetKeyRepeat(true);
	Keyboard.SetKeyEvents(true);
	Keyboard.SetCharEvents(true);

	// Test AudioKit
	NAudioKit::Initialize(44100, 2);
	NAudioKit::CModule Module;
	NAudioKit::CModulePlayer Player;
	NAudioKit::CChorus Effect(30, 5, 5000);
	NAudioKit::SetPostEffect(&Effect);

	CLog::Write("Loading mod... %s\n", Module.Load(CBufferedFileReader("../audio/songs/term.xm")) ? "OK" : "Failed");
	Player.Start(Module, false);

	// Test Gui
	CGui Gui;
	CSkin Skin;

	Skin.Load(CBufferedFileReader("editor.skin"));
	Gui.Initialize(Skin);
	Gui.SetFlag(CGui::FLAG_SHOW_CURSOR, true);
	bool Run = true;

	fp32 dt = 0.0f;
	fp32 PrevTime = GetTime();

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
		NGraphics::Clear(NGraphics::CLEAR_COLOR | NGraphics::CLEAR_DEPTH);

		Gui.Update();
		Gui.Draw();

		NGraphics::GetContext()->SwapBuffers();
		NInputKit::Update(dt);
		NMemoryManager::ValidateMemoryBlocks();

		dt = GetTime() - PrevTime;
		PrevTime = GetTime();
	} while (Run);

	NGraphics::GetContext()->Destroy();
	NInputKit::Finalize();
	NAudioKit::Finalize();
}

int main()
{
	CStdOutLogger Logger;
	CLog::Attach(&Logger);

	Main();

	CLog::Detach(&Logger);

	NMemoryManager::DumpMemoryBlocks();

	return 0;
}
*/
/*
int TestVector()
{
	CTimer Timer;
	const int Tests = 500000;

	TVector<int> v1;
	std::vector<int> v2;

	Timer.Reset();
	for (int i = 0; i < Tests; i++)
		v1.InsertLast(i);
	printf("TVector insertion: %f s\n", Timer.GetElapsedTime());

	Timer.Reset();
	for (int i = 0; i < Tests; i++)
		v2.push_back(i);
	printf("std::vector insertion: %f s\n", Timer.GetElapsedTime());

	
	return v1.GetLength() + v2.size();
}

int TestMap()
{
	CTimer Timer;
	const int Tests = 10000;

	TMap<int, int> Map;
	std::map<int, int> StlMap;

	static int Order[Tests];

	for (int i = 0; i < Tests; i++)
	{
redo:	int rnd = rand() % Tests;

		for (int j = 0; j < i; j++)
		{
			if (Order[j] == rnd)
				goto redo;
		}

		Order[i] = rnd;
	}


	// Insertion
	Timer.Reset();
	for (int i = 0; i < Tests; i++)
	{
		Map[Order[i]] = i;
		//Vector.InsertLast(buf);
	}
	printf("Insertion to TMap: %f s\n", Timer.GetElapsedTime());

	Timer.Reset();
	for (int i = 0; i < Tests; i++)
	{
		StlMap[Order[i]] = i;
		//StlVector.push_back(buf);
	}
	printf("Insertion to std::map: %f s\n", Timer.GetElapsedTime());

	// Look-up
	Timer.Reset();
	for (int i = 0; i < Tests; i++)
	{
		if (Map[Order[i]] != i)
			Breakpoint();
	}
	printf("Look up in TMap: %f s\n", Timer.GetElapsedTime());

	Timer.Reset();
	for (int i = 0; i < Tests; i++)
	{
		if (StlMap[Order[i]] != i)
			Breakpoint();
	}
	printf("Look up in std::map: %f s\n", Timer.GetElapsedTime());

	return Map.GetSize() + StlMap.size();
}

int main()
{
	int r = TestMap();
//	int r = TestVector();

	return r;
}
*/

#include <framework/base/rtti.h>

class A : public CRtti
{
};

class B : public A
{
	RTTI_SINGLE_INHERITANCE(B, A);
};

class C : public A
{
	RTTI_SINGLE_INHERITANCE(C, A);
};

int main()
{
	CLog::Attach(TSharedPtr<CLog::ILogger>(new CStdOutLogger));

	A *p = new B;

	if (p->IsType<A>())
		CLog::Write("Yes\n");
	else
		CLog::Write("No\n");

	if (p->IsType<B>())
		CLog::Write("Yes\n");
	else
		CLog::Write("No\n");

	if (p->IsType<C>())
		CLog::Write("Yes\n");
	else
		CLog::Write("No\n");

	B* b = RttiCast<B>(p);

	CLog::Write("0x%X\n", b);

	CPropertyFile pf;
	CPropertyContainer pc;

	CBufferedFileReader file("file.pf");
	pf.ReadText(file, pc);
}
