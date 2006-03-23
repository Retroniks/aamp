#include <foo/func/filestream.h>
#include <foo/func/random.h>
#include <foo/ext/3d/3d.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/input/inputserver.h>
#include <framework/audio/audioserver.h>
#include <framework/audio/sample/sample.h>
#include <framework/audio/module/module.h>
#include <framework/opengl/device.h>
#include <cstdio>

//#define CONSOLE

using namespace NFramework;

class CPrintFLogger : public NFramework::CLog::CLogger
{
public:
	void Write(const int8 *pMsg)
	{
		printf(pMsg);
	}
};

#ifndef CONSOLE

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

//extern int16 *pOutput;

fp32 Maxs[256] = {0};
fp32 Mins[256] = {0};

void Draw(const int16 *_pBuffer)
{
	/*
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

		 Maxs[i] *= 0.995f;
	}

	g_pGLDevice->End();
	g_pGLDevice->Begin(EPrimitive_LineStrip);

	for (int i = 0; i < 256; i++)
	{
		g_pGLDevice->Vertex(i / 256.0f, 0.5f + Mins[i]);

		 Mins[i] *= 0.99f;
	}

	g_pGLDevice->End();
	*/

	//
	pFooDevice->SwapBuffers();
}

uint32 ReadVarValue(NFoo::CFileReader &File)
{
	uint8 Data;
	uint32 Value = 0;

	do
	{
		File.Read(&Data, 1);
		Value = (Value << 7) + (Data & 0x7F);
	} while (Data & 0x80);

	return Value;
}

void Test(const char *pFilename)
{
	NFoo::CFileReader File(pFilename);

	uint16	FormatType;
	uint16	NumTracks;
	uint16	TimeDivision;

	// Header Chunk
	File.Seek(8);
	File.ReadBE(FormatType);
	File.ReadBE(NumTracks);
	File.ReadBE(TimeDivision);

	while (1)
	{
		uint32 TrackLength, When;
		uint8 CommandByte;

		File.Seek(4, NFoo::CInputStream::ESeekCurrent);
		File.ReadBE(TrackLength);

		When = ReadVarValue(File);
		File.ReadBE(CommandByte);

		if (CommandByte == 0xFF)
		{
			// Meta-event
			File.ReadBE(CommandByte);

			switch (CommandByte)
			{
				// Track Name
				case 0x3:
				{
					uint8 Length;
					int8 Name[256] = { 0 };

					File.Read(&Length, 1);
					File.Read(&Name, Length);

					CLog::Write("Track Name: %s\n", Name);

					break;
				}

				// Set Tempo
				case 0x51:
				{
					uint32 Tempo;
					uint8 a,b,c;
					File.Read(&a,1);
					File.Read(&b,1);
					File.Read(&c,1);
                    Tempo = c | (b << 8) | (a << 16);

					int BPM = 60000000 / Tempo;

					CLog::Write("BPM: %i\n", BPM);

					break;
				}
			}
		}
		else
		{
			int Command = (CommandByte >> 4) & 0x7;
			int Channel = CommandByte & 0xF;
		}


	}
}

#include <framework/audio/mixer/effects/chorus.h>

extern bool g_Trace;

int32 FooMain(char *pCommandLine)
{
	CPrintFLogger Logger;
	CLog::Attach(&Logger);

	CString Song;
	TVector<CString> Args;
	CString(pCommandLine).Explode(Args);

	if (Args.GetLength() < 2)
		Song = "d:/temp/xr-marie.xm";
	else
		Song = Args[1];

	// Start SoundServer
	CAudioServer *pSoundServer = CAudioServer::Create();

	if (!pSoundServer->Start(44100, 2, 128))
	{
		SafeDelete(pSoundServer);
		CLog::Write("Failed to start Sound Server\n");
		return 0;
	}

//	CChorus Chorus(30, 4, 3000);
//	CAudioServer::GetInstance().SetPostEffect(&Chorus);

	CModule Mod;
	NFoo::CFileReader ModFile(Song.GetPointer());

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

	g_Trace = true;


	pSoundServer->AttachModule(&Mod);

	/*
	CVoiceLump *v = pSoundServer->AllocateVoices(1);

	NFoo::CFileReader File("d:/lefay.wav");

	CStreamSample Sample;
	Sample.Load(File);
	Sample.Play(v, 0);
	*/

	Init();

	IInputServer *pInput = IInputServer::Create();
	pInput->Start();

	while (NFoo::NCore::UpdateAndPump())
	{
		//Sample.Poll();

		pInput->Update();

		if (pInput->GetKeyboard().IsKeyPressed('N'))
			Mod.NextPattern();

		Draw(0);
		NFoo::Sleep(10);

		NFoo::NMemoryManager::CheckMemory();
	}

	SafeDelete(pInput);
	SafeDelete(pSoundServer);

	Shutdown();

	return 0;
}

#else

int32 FooMain(char *pCommandLine)
{
	TVector<CString> Args;
	CString(pCommandLine).Explode(Args);

	if (Args.GetLength() < 2)
	{
		printf("Usage: modplay <mod/s3m/xm file>\n\n");
		return 0;
	}

	// Start SoundServer
	CAudioServer *pSoundServer = CAudioServer::Create();

	if (!pSoundServer->Start(44100, 2, 128))
	{
		SafeDelete(pSoundServer);
		printf("Failed to start Sound Server\n");
		return 0;
	}

	CModule Module;
	CModuleInfo Info;
	NFoo::CFileReader ModFile(Args[1].ToLower().GetPointer());

	if (!ModFile.IsReady())
	{
		SafeDelete(pSoundServer);
		printf("Failed to open file\n");
		return 0;
	}

	if (!Module.Load(ModFile, &Info))
	{
		SafeDelete(pSoundServer);
		printf("Failed to load module file\n");
		return 0;
	}

	// Print Module Info
	printf("\n\n", Info.m_Name.GetPointer());
	printf("Module Name: %s\n", Info.m_Name.GetPointer());
	printf("Module Type: %s\n", Info.m_pType);
	printf("Num Channels: %i\n", Info.m_NumChannels);
	printf("Num Instruments: %i\n\n", Info.m_NumInstruments);

	pSoundServer->AttachModule(&Module);

	while (Module.IsPlaying())
	{
		printf("Active Channels: %02i, Song Position: %02i/%02i, Row: %02i       \r",
			pSoundServer->GetNumVoices(), Module.GetSongPositon(), Module.GetSongLength(), Module.GetCurrentRow());

		NFoo::Sleep(100);
	}

	SafeDelete(pSoundServer);

	return 0;
}
#endif
