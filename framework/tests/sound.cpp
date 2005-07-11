#include <foo/base/base.h>
#include <foo/func/filestream.h>
#include <framework/base/log.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/sample.h>
#include <framework/sound/module.h>

using namespace NFramework;

int32 FooMain(char *)
{
	ISoundServer *pSoundServer = (ISoundServer *)NFoo::NClassRegistry::CreateByTag("framework/soundserver");

	if (!pSoundServer->Start(ISoundServer::ESampleRate_44100 | ISoundServer::EChannels_2, 2))
	{
		CLog::Write("Can't init sound\n");
		return 0;
	}

	pSoundServer->SetMixerVolume(0.5f);

	CModule m;
	m.Load(NFoo::CFileReader("e:/mig-29.mod"));
	pSoundServer->PlayModule(&m);

	NFoo::Sleep(500);

	while (1)
		NFoo::Sleep(100);

	pSoundServer->Halt();

	return 0;
}
