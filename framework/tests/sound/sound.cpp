#include <foo/base/base.h>
#include <foo/func/filestream.h>
#include <framework/base/log.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/sample.h>
#include <framework/sound/module.h>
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

	pSoundServer->SetMixerVolume(64);

	CModule Mod;
	//NFoo::CFileReader File("e:/media/music/mods/dd8bit.xm");
	NFoo::CFileReader File("e:/media/music/jogeir/tinytune.mod");
	
	if (!Mod.LoadMOD(File))
	{
		CLog::Write("Can't load mod\n");
		return 0;
	}
	
	pSoundServer->PlayModule(&Mod);

	NFoo::Sleep(500);

	while (1)
		NFoo::Sleep(100);

	pSoundServer->Halt();

	return 0;
}
