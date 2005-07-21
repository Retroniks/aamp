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

#define PLAY_XM

int32 FooMain(char *_pCommandLine)
{
	CPrintFLogger Logger;
	CLog::Attach(&Logger);

	ISoundServer *pSoundServer = (ISoundServer *)NFoo::NClassRegistry::CreateByTag("framework/soundserver");

	if (!pSoundServer->Start(ISoundServer::ESampleRate_44100 | ISoundServer::EChannels_2, 2))
	{
		CLog::Write("Can't init sound\n");
		return 0;
	}

	pSoundServer->SetMixerVolume(64);

	CModule Mod;

#ifdef PLAY_XM
	NFoo::CFileReader File("songs/downtheway.xm");
	if (!Mod.LoadXM(File))
#else
	NFoo::CFileReader File("songs/popcorn7.mod");
	if (!Mod.LoadMOD(File))
#endif
	{
		CLog::Write("Can't load mod\n");
		return 0;
	}

	pSoundServer->PlayModule(&Mod);

	while (1)
	{
		CLog::Write("Active Channels: %i\n", pSoundServer->ActiveChannels());
		NFoo::Sleep(5000);
	}

	pSoundServer->Halt();

	return 0;
}
