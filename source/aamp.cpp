#include <cstdio>
#include <cstdio>

#include <framework/base/log.h>
#include <framework/base/libc.h>
#include <framework/base/file.h>
#include <framework/base/system.h>
#include <framework/base/string.h>

#include <framework/terminal/terminalutil.h>

#include <framework/audio/audiodevice.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/mixer/effects/chorus.h>
#include <framework/audio/module/module.h>
#include <framework/audio/module/player.h>

using namespace NFramework;

const char *OPTION_CHORUS = "--chorus";
const char *OPTION_SAMPLE_RATE = "--sample-rate";

class CApplication
{
public:
	void Initialize()
	{
		g_AbortSignal.Connect(new TMemberFunctor0<CApplication>(this, &CApplication::Finalize));
	}

	void Finalize()
	{
		m_AudioDevice.StopStream();

		CTerminalUtil::Reset();
	}

	void PrintLayout(const NAudioKit::CModule &Module, const NAudioKit::CModuleInfo &Info)
	{
		CTerminalUtil::Clear();
		CTerminalUtil::HideCursor();
		CTerminalUtil::SetColor(CTerminalUtil::COLOR_WHITE);

		printf("An Accurate Module Player (aamp) by Markus Buretorp\n\n");

		for (int i = 0; i < Module.GetNumTracks(); i++)
		{
			CTerminalUtil::SetColor(CTerminalUtil::COLOR_YELLOW);
			printf("  %.02i", i + 1);
			CTerminalUtil::SetColor(CTerminalUtil::COLOR_WHITE);
			printf(":\n");
		}

		printf("\n");

		CTerminalUtil::SetColor(CTerminalUtil::COLOR_WHITE);
		printf("  Name: ");
		CTerminalUtil::SetColor(CTerminalUtil::COLOR_GREEN);
		printf("%s\n", Info.m_Name.GetPointer());

		CTerminalUtil::SetColor(CTerminalUtil::COLOR_WHITE);
		printf("  Format: ");
		CTerminalUtil::SetColor(CTerminalUtil::COLOR_GREEN);
		printf("%s\n", Info.m_pFormat);

		CTerminalUtil::SetColor(CTerminalUtil::COLOR_WHITE);
		printf("  Tracker: ");
		CTerminalUtil::SetColor(CTerminalUtil::COLOR_GREEN);
		printf("%s\n", Info.m_TrackerName.GetPointer());

		CTerminalUtil::SetColor(CTerminalUtil::COLOR_DWHITE);
	}

	void Execute(int argc, char **argv)
	{
		// Parse command line
		int SampleRate = 44100;
		bool UseChorus = false;

		for (int i = 1; i < argc - 1; i++)
		{
			if (StringFind(argv[i], OPTION_CHORUS))
				UseChorus = true;
			else if (StringFind(argv[i], OPTION_SAMPLE_RATE))
				SampleRate = StringGetInt(argv[i] + StringLength(OPTION_SAMPLE_RATE) + 1);
		}

		// Initialize Audio Kit
		if (!m_AudioDevice.StartStream(NAudioKit::FMT_STEREO, SampleRate))
		{
			printf("Failed to initialize audio stream\n");
			return;
		}

		// Load module
		NAudioKit::CModule Module;
		NAudioKit::CModuleInfo Info;
		NAudioKit::CModulePlayer Player(&m_AudioDevice);

		CBufferedFileReader ModFile(argv[argc-1]);

		if (!ModFile.IsReady())
		{
			printf("Failed to open file\n");
			return;
		}

		if (!Module.Load(ModFile, &Info))
		{
			printf("Failed to load module file\n");
			return;
		}

		if (UseChorus)
		{
			static NAudioKit::CChorus Chorus(&m_AudioDevice, 3, 5000);
			//NAudioKit::SetPostEffect(&Chorus);
		}

		// Print layout
		PrintLayout(Module, Info);

		// Start playback
		Player.StartPlayback(Module, false);

		int AverageOutput[64] = { 0 };

		while (Player.IsPlaying())
		{
			int Row			= Player.GetCurrentRow();
			int MaxRows		= Player.GetCurrentPatternLength();
			int Position	= Player.GetCurrentPosition();
			int Length		= Module.GetNumOrders();
			int Voices		= m_AudioDevice.GetNumberOfPlayingVoices();
			int MaxVoices	= Module.GetNumTracks();

			NAudioKit::CMixerBoard* pMixer = Player.GetMixerBoard();

			for (int i = 0; i < MaxVoices; i++)
			{
				const int MaxVisualLevels = 30;
				int Sample = pMixer->GetVoice(i).GetOutputLevel();

				if (Sample > AverageOutput[i])
					AverageOutput[i] = Sample;
				else if (AverageOutput[i] > 0)
					AverageOutput[i] = Max(0, AverageOutput[i] - 1000);

				int CurrentVisualLevel = MaxVisualLevels  * AverageOutput[i] / 0x7FFF;

				const char *pChar;
				if (CurrentVisualLevel < MaxVisualLevels * 1/3)
					pChar = "\xB0";
				else if (CurrentVisualLevel < MaxVisualLevels * 2/3)
					pChar = "\xB1";
				else
					pChar = "\xB2";

#ifdef PLATFORM_UNIX
				pChar = "#";
#endif

				CTerminalUtil::SetCursorPosition(6, 2 + i);

				for (int j = 0; j < MaxVisualLevels; j++)
					printf(j < CurrentVisualLevel ? pChar : " ");
			}

			CTerminalUtil::Flush();

			Sleep(1.0f / 15.0f);
		}
	}

private:
	NAudioKit::CAudioDevice m_AudioDevice;
};

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		printf("An Accurate Module Player (aamp) by Markus Buretorp\n");
		printf("Formats supported: mod, mtm, s3m, xm\n\n");
		printf("Usage: aamp <options> <file>\n\n");
		printf("Options:\n");
		printf("  %s=x - Set mixer sampling rate (default 44100)\n", OPTION_SAMPLE_RATE);
		printf("  %s - Adds a post-processing chorus effect\n", OPTION_CHORUS);
		return 0;
	}

	CApplication App;

	App.Initialize();
	App.Execute(argc, argv);
	App.Finalize();

	return 0;
}
