#include <foo/base/base.h>
#include <foo/func/filestream.h>
#include <framework/base/log.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/sample.h>
#include <framework/sound/module/module.h>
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

int32 FooMain(char *_pCommandLine)
{
	CPrintFLogger Logger;
	CLog::Attach(&Logger);

	CString Song;
	TVector<CString> Args;
	CString(_pCommandLine).Explode(Args);

	if (Args.Length() < 2)
		Song = "e:/media/music/mods/new/theland.xm";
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

	pSoundServer->SetMixerVolume(32);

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

	NFoo::Sleep(500);
	pSoundServer->PlayModule(&Mod);

	/*
	NFoo::CFileReader f("e:/lefay.wav");

	CStreamSample s;
	s.Load(f);
	s.Play();
	*/

	while (1)
	{
//		s.Poll();

		NFoo::Sleep(100);
	}

	pSoundServer->Halt();
	SafeDelete(pSoundServer);

	return 0;
}
