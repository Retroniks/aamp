#include <cstdio>
#include <framework/base/libc.h>
#include <framework/base/file.h>
#include <framework/base/string.h>
#include <framework/audio/audiodevice.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/mixer/dsp/dsp_chorus.h>
#include <framework/audio/mod/mod.h>
#include <framework/audio/mod/mod_replayer.h>
#include <framework/system/thread.h>
#include <framework/terminal/terminalutil.h>

F_CLASS_LINK(FAudioDevice_PortAudio);

const char* OPTION_CHORUS = "--chorus";
const char* OPTION_SAMPLE_RATE = "--sample-rate";

class CApplication
{
public:
	void Initialize()
	{
		FSignalContext::ms_AbortSignal.AddListener(FNew FMemberFunction0<CApplication>(this, &CApplication::Finalize));
	}

	void Finalize()
	{
		m_AudioDevice->Close();

		FTerminalUtil::Reset();
	}

	void PrintLayout(const FMod& Module, const FModInfo& Info)
	{
		FTerminalUtil::Clear();
		FTerminalUtil::HideCursor();
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);

		printf("An Accurate Module Player (aamp) by Markus Buretorp\n\n");

		for (int i = 0; i < Module.GetNumTracks(); i++)
		{
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
			printf("  %.02i", i + 1);
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
			printf(":\n");
		}

		printf("\n");

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		printf("  Name: ");
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
		printf("%s\n", Info.m_Name.GetPtr());

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		printf("  Format: ");
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
		printf("%s\n", Info.m_pFormat);

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		printf("  Tracker: ");
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
		printf("%s\n", Info.m_TrackerName.GetPtr());

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
	}

	void Execute(int nArgs, char** pArgs)
	{
		// Parse command line
		int SampleRate = 44100;
		bool bChorus = false;

		for (int i = 1; i < nArgs - 1; i++)
		{
			if (FCStringFind(pArgs[i], OPTION_CHORUS))
				bChorus = true;
			else if (FCStringFind(pArgs[i], OPTION_SAMPLE_RATE))
				SampleRate = FCStringToInt(pArgs[i] + FCStringLength(OPTION_SAMPLE_RATE) + 1);
		}

		// Initialize Audio Kit
		m_AudioDevice = FClassFactory::Create("AudioDevice.PortAudio");
		if (!m_AudioDevice->Open(AD_FMT_STEREO, SampleRate))
		{
			printf("Failed to initialize audio stream\n");
			return;
		}

		// Load module
		FMod Module;
		FModInfo Info;
		FModReplayer Player(m_AudioDevice.GetPtr());

		FBlockFileReader Reader(pArgs[nArgs-1]);

		if (!Reader.IsReady())
		{
			printf("Failed to open file\n");
			return;
		}

		if (!Module.Load(Reader, &Info))
		{
			printf("Failed to load module file\n");
			return;
		}

		//if (bChorus)
		{
			//static CChorus Chorus(&m_AudioDevice, 3, 5000);
			//Player.GetVoicePool()->SetDSP(&Chorus);
		}

		// Print layout
		PrintLayout(Module, Info);

		// Start playback
		Player.StartPlayback(&Module, false);

		int AverageOutput[64] = { 0 };

		while (Player.IsPlaying())
		{
			int Row			= Player.GetCurrentRow();
			int MaxRows		= Player.GetCurrentPatternLength();
			int Position	= Player.GetCurrentPosition();
			int nOrders		= Module.GetNumOrders();
			int nMaxVoices	= Module.GetNumTracks();

			FAudioDeviceInfo Info = m_AudioDevice->GetInfo();

			FVoicePool* pMixer = Player.GetVoicePool();

			for (int i = 0; i < nMaxVoices; i++)
			{
				const int MaxVisualLevels = 30;
				int Sample = pMixer->GetVoice(i).GetOutputLevel();

				if (Sample > AverageOutput[i])
					AverageOutput[i] = Sample;
				else if (AverageOutput[i] > 0)
					AverageOutput[i] = FMax(0, AverageOutput[i] - 1000);

				int CurrentVisualLevel = MaxVisualLevels  * AverageOutput[i] / 0x7FFF;

				const char* pChar;
				if (CurrentVisualLevel < MaxVisualLevels * 1/3)
					pChar = "\xB0";
				else if (CurrentVisualLevel < MaxVisualLevels * 2/3)
					pChar = "\xB1";
				else
					pChar = "\xB2";

#ifdef PLATFORM_UNIX
				pChar = "#";
#endif

				FTerminalUtil::SetCursorPosition(6, 2 + i);

				for (int j = 0; j < MaxVisualLevels; j++)
					printf(j < CurrentVisualLevel ? pChar : " ");
			}

			FTerminalUtil::Flush();

			FThread_Sleep(1.0f / 15.0f);
		}
	}

private:
	FSharedPtr<FAudioDevice> m_AudioDevice;
};

bool SystemMain(int, char**)
{
	return true;
}

int main(int nArgs, char** pArgs)
{
	if (nArgs < 2)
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
	App.Execute(nArgs, pArgs);
	App.Finalize();

	return 0;
}
