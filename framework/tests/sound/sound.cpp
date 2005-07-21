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

	ISoundServer *pSoundServer = (ISoundServer *)NFoo::NClassRegistry::CreateByTag("framework/soundserver");

	if (!pSoundServer->Start(ISoundServer::ESampleRate_44100 | ISoundServer::EChannels_2, 2))
	{
		CLog::Write("Can't init sound\n");
		return 0;
	}

	pSoundServer->SetMixerVolume(48);

	CModule Mod;

	NFoo::CFileReader File("songs/outrun2k.xm");
	if (!Mod.Load(File))
	{
		CLog::Write("Can't load mod\n");
		return 0;
	}

	pSoundServer->PlayModule(&Mod);

	NFoo::Sleep(5000);

	while (pSoundServer->ActiveChannels())
	{
		CLog::Write("Active Channels: %i\n", pSoundServer->ActiveChannels());
		NFoo::Sleep(2000);
	}

	pSoundServer->Halt();
	SafeDelete(pSoundServer);

	return 0;
}
