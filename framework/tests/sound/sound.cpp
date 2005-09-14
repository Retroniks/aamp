#include <foo/func/filestream.h>
#include <foo/func/random.h>
#include <foo/ext/3d/3d.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/input/inputserver.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/sample/sample.h>
#include <framework/sound/module/module.h>
#include <framework/opengl/device.h>
#include <cstdio>

using namespace NFramework;

class CPrintFLogger : public NFramework::CLog::CLogger
{
public:
	void Write(const int8 *_pMsg)
	{
		printf(_pMsg);
	}
};

NFoo::N3D::CDevice *pFooDevice = 0x0;

void Init()
{
	pFooDevice = NFoo::N3D::Create3DDevice();
	pFooDevice->Init(NFoo::N3D::CMode(800, 600, false, 0));

	g_pGLDevice = new CDevice;
	g_pGLDevice->Init(800, 600);
	g_pGLDevice->SetNormOrthoProjection();

	g_pGLDevice->SetState(EDepthTest, false);
	g_pGLDevice->SetDepthMask(0);
}

void Shutdown()
{
	SafeDelete(g_pGLDevice);
	SafeDelete(pFooDevice);
}

extern int16 *pOutput;

fp32 Maxs[256] = {0};
fp32 Mins[256] = {0};

void Draw(const int16 *_pBuffer)
{
	g_pGLDevice->ClearBuffers(EColorBuffer);

	g_pGLDevice->LoadIdentityMatrix();

	g_pGLDevice->SetColor(0, 32, 64);
	g_pGLDevice->Begin(EPrimitive_Quads);
	g_pGLDevice->Vertex(0.0f, 0.25f);
	g_pGLDevice->Vertex(0.0f, 0.75f);
	g_pGLDevice->Vertex(1.0f, 0.75f);
	g_pGLDevice->Vertex(1.0f, 0.25f);
	g_pGLDevice->End();

	g_pGLDevice->SetLineWidth(2);
	g_pGLDevice->SetPointSize(2);
	g_pGLDevice->Begin(EPrimitive_Lines);

	g_pGLDevice->SetColor(255,255,0);

	for (int i = 0; i < 128; i++)
	{
		fp32 x = i / 256.0f;
		fp32 v = pOutput[2*i] / fp32(65536 * 2);

		if (v > Maxs[i])
			Maxs[i] = v;
		if (v < Mins[i])
			Mins[i] = v;

		g_pGLDevice->Vertex(x, 0.5);
		g_pGLDevice->Vertex(x, 0.5 + v);
	}

	g_pGLDevice->SetColor(0, 255, 255);

	for (int i = 0; i < 128; i++)
	{
		fp32 x = 0.5f + i / 256.0f;
		fp32 v = pOutput[2*i+1] / fp32(65536 * 2);
		
		if (v > Maxs[128 + i])
			Maxs[128 + i] = v;
		if (v < Mins[128 + i])
			Mins[128 + i] = v;

		g_pGLDevice->Vertex(x, 0.5);
		g_pGLDevice->Vertex(x, 0.5 + v);
	}

	g_pGLDevice->End();

	// Max and Min lines
	g_pGLDevice->SetLineWidth(1);
	g_pGLDevice->SetColor(16, 96, 192);
	g_pGLDevice->Begin(EPrimitive_LineStrip);
	
	for (int i = 0; i < 256; i++)
	{
		g_pGLDevice->Vertex(i / 256.0f, 0.5f + Maxs[i]);

		 Maxs[i] *= 0.995;
	}

	g_pGLDevice->End();
	g_pGLDevice->Begin(EPrimitive_LineStrip);

	for (int i = 0; i < 256; i++)
	{
		g_pGLDevice->Vertex(i / 256.0f, 0.5f + Mins[i]);

		 Mins[i] *= 0.99;
	}

	g_pGLDevice->End();

	//
	pFooDevice->SwapBuffers();
}

void GenTable()
{
	for (int i = 1536; i <= 7744; i++)
	{
		if (i % 16 == 0)
			CLog::Write("\n");

		int Value = int(8363.0f * NFoo::pow(2.0f, fp32(6*12*16*4 - i) / fp32(12*16*4)) + 0.5f);

		CLog::Write("%i, ", Value);
	}
}

int32 FooMain(char *_pCommandLine)
{
	CPrintFLogger Logger;
	CLog::Attach(&Logger);

//	GenTable();

	CString Song;
	TVector<CString> Args;
	CString(_pCommandLine).Explode(Args);

	if (Args.Length() < 2)
		Song = "songs/ph_grim.xm";
	else
		Song = Args[1];

	// Start SoundServer
	ISoundServer *pSoundServer = (ISoundServer *)NFoo::NClassRegistry::CreateByTag("framework/soundserver");

	if (!pSoundServer->Start(ISoundServer::ESampleRate_44100 | ISoundServer::EChannels_2, 2))
	{
		SafeDelete(pSoundServer);
		CLog::Write("Can't init sound\n");
		return 0;
	}

	pSoundServer->SetMixerVolume(2);

    CModule Mod;
	NFoo::CFileReader ModFile(Song.CStr());

	if (!ModFile.IsReady())
	{
		SafeDelete(pSoundServer);
		CLog::Write("Can't open file\n");
		return 0;
	}

	if (!Mod.Load(ModFile))
	{
		SafeDelete(pSoundServer);
		CLog::Write("Can't load mod\n");
		return 0;
	}

	pSoundServer->PlayModule(&Mod);

	Init();

	IInputServer *pInput = IInputServer::Create();
	pInput->Start();

	while (NFoo::NCore::UpdateAndPump())
	{
		pInput->Update();

		if (pInput->GetKeyboard().IsKeyPressed('N'))
			Mod.NextPattern();

		Draw(0);
		NFoo::Sleep(10);
	}

	SafeDelete(pSoundServer);

	Shutdown();

	return 0;
}
