#include <cstdio>

#include <framework/base/log.h>
#include <framework/base/libc.h>
#include <framework/base/file.h>
#include <framework/base/system.h>
#include <framework/base/string.h>
#include <framework/audio/audiokit.h>
#include <framework/audio/module/module.h>
#include <framework/audio/module/player.h>
#include <framework/audio/mixer/effects/chorus.h>

using namespace NFramework;

const char *OPTION_CHORUS = "--chorus";
const char *OPTION_SAMPLE_RATE = "--sample-rate";

int main(int argc, char **argv)
{
	printf("An Accurate Module Player (aamp) by Markus Buretorp\n");
	printf("Formats supported: mod, mtm, s3m, xm\n\n");

	if (argc < 2)
	{
		printf("Usage: aamp <options> <file>\n\n");
		printf("Options:\n");
		printf("  %s=x - Set mixer sampling rate (default 44100)\n", OPTION_SAMPLE_RATE);
		printf("  %s - Adds a post-processing chorus effect\n", OPTION_CHORUS);
		return 0;
	}

	// Parse command line
	int  SampleRate = 44100;
	bool UseChorus = false;

	for (int i = 1; i < argc - 1; i++)
	{
		if (StringFind(argv[i], OPTION_CHORUS))
			UseChorus = true;
		else if (StringFind(argv[i], OPTION_SAMPLE_RATE))
			SampleRate = StringGetInt(argv[i] + StringLength(OPTION_SAMPLE_RATE) + 1);
	}

	// Initialize Audio Kit
	if (!NAudioKit::StartStream(SampleRate, 2))
	{
		printf("Failed to initialize audio stream\n");
		return 0;
	}

	NAudioKit::CModule Module;
	NAudioKit::CModuleInfo Info;
	NAudioKit::CModulePlayer Player;
	CBufferedFileReader ModFile(CString(argv[argc-1]).GetLowerCase().GetPointer());

	if (!ModFile.IsReady())
	{
		printf("Failed to open file\n");
		return 0;
	}

	if (!Module.Load(ModFile, &Info))
	{
		printf("Failed to load module file\n");
		return 0;
	}

	// Effects
	NAudioKit::CChorus Chorus(25, 3, 5000);

	if (UseChorus)
		NAudioKit::SetPostEffect(&Chorus);

	// Print Module Info
	printf("Module information:\n");
	printf("  Name: %s\n",	 	Info.m_Name.GetPointer());
	printf("  Tracker: %s\n", 	Info.m_TrackerName.GetPointer());
	printf("  Format: %s\n", 	Info.m_pFormat);
	printf("  Comment: %s\n\n",	Info.m_Comment.GetPointer());
	printf("Player information:\n");

	Player.Start(Module, false);

	while (Player.IsPlaying())
	{
		int Row			= Player.GetCurrentRow();
		int MaxRows		= Player.GetCurrentPatternLength();
		int Position	= Player.GetCurrentPosition();
		int Length		= Module.GetNumOrders();
		int Voices		= NAudioKit::GetNumPlayingVoices();
		int MaxVoices	= Module.GetNumTracks();

		printf("  Row: %02i/%02i, Position: %02i/%02i, Voices: %02i/%02i        \r", Row, MaxRows, Position, Length, Voices, MaxVoices);

		Sleep(0.01f);
	}

	NAudioKit::StopStream();

	return 0;
}
