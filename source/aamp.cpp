#include <cstdio>
#include <framework/base/libc.h>
#include <framework/base/io/file.h>
#include <framework/base/adt/path.h>
#include <framework/base/adt/string.h>
#include <framework/base/sys/sys.h>
#include <framework/base/sys/thread.h>
#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/mod/mod.h>
#include <framework/audio/mod/mod_replayer.h>
#include <framework/terminal/terminalutil.h>
#include <framework/app/consoleapplication.h>
#include <windows.h>

F_CLASS_LINK(FAudioDriver_PortAudio);
F_CLASS_LINK(FInputDriver_WinConsole);

enum
{
	OPTION_RECURSIVE,
	OPTION_SAMPLERATE,
	OPTION_PT2,
	OPTION_PT3,
	OPTION_FT2,

	ROW_PLAYER = 5
};

const char* g_pOptions[] =
{
	"-r",				"Collect files recursively",
	"-s",				"Set mixing sample rate (default is 44100)",
	//"--pt2",			"Use Protracker 2.x emulation for .MOD files",
	//"--pt3",			"Use Protracker 3.x emulation for .MOD files",
	//"--ft2",			"Use FastTracker 2 emulation for .MOD files",
	0x0
};

const char* g_pVersion = "0.92";

class AAMP
{
	FSharedPtr<FAudioDriver> m_AudioDriver;
	FScopePtr<FMODReplayer> m_Replayer;
	FScopePtr<FMODSong> m_Song;
	FArray<FString> m_Playlist;

	FThread m_InputThread;

	int32 m_iModule;

	bool m_bExit;
	bool m_bShuffle;
	bool m_KeyState[256];

public:
	AAMP()
	{
		m_bExit = false;
		m_bShuffle = false;

		FMemZero(m_KeyState, sizeof m_KeyState);

		// Register Ctrl-C callback
		FSystem::GetInstance().m_Signal_Break.AddListener(FNew FMemberFunction0<AAMP>(this, &AAMP::OnAbort));
	}

	~AAMP()
	{
		if (m_AudioDriver)
			m_AudioDriver->Uninstall();

		FTerminalUtil::Reset();
	}

	void OnAbort()
	{
		m_bExit = true;
	}

	void PrintHeading()
	{
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);

		printf("aamp - An Accurate Module Player, version %s, built %s\n", g_pVersion, __DATE__ " " __TIME__);
		printf("       by Markus Buretorp (markus.buretorp@gmail.com). Exit with ^C or ^Break\n\n");
	}

	void PrintPlaylist()
	{
		int nModules = m_Playlist.GetSize();
		int nVisible = FMin(nModules, 25 - ROW_PLAYER-2);
		int iFirst = 0;
		int iLast = iFirst + nVisible;

		if (m_iModule > nVisible/2)
		{
			int Diff = m_iModule - nVisible/2;
			iLast = FMin(iLast + Diff, nModules);
			iFirst = FMin(iFirst + Diff, iLast);
		}

		int Row = ROW_PLAYER;

		for (int iModule = iFirst; iModule < iLast; iModule++)
		{
			FPath File = m_Playlist[iModule];

			FTerminalUtil::SetCursorPosition(45, Row++);
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
			printf("%.02i", iModule + 1);
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
			printf(": ");

			if (iModule == m_iModule)
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
			else
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);

			if (iModule == iFirst && iFirst > 0 || iModule == iLast-1 && iLast < nModules)
				printf("...");
			else
				printf(File.GetFile().GetPtr());
		}
	}

	void PrintLayout()
	{
		FTerminalUtil::Clear();
		FTerminalUtil::HideCursor();

		PrintHeading();
		PrintPlaylist();

		for (int i = 0; i < m_Song->GetNumTracks(); i++)
		{
			FTerminalUtil::SetCursorPosition(2, ROW_PLAYER + i);
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
			printf("%.02i", i + 1);
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
			printf(":");
		}
	}

	bool TranslateOption(const char* pArg, const char** ppRetValue, int* piOption) const
	{
		const char** pOption = g_pOptions;
		int iOption = 0;

		while (*pOption)
		{
			if (FCStringFind(pArg, *pOption) != -1)
			{
				*piOption = iOption;
				*ppRetValue = pArg + FCStringLength(*pOption);
				if (**ppRetValue == '=')
					(*ppRetValue)++;
				return true;
			}

			iOption++;
			pOption += 2;
		}

		return false;
	}

	void StartPlayback()
	{
		m_Replayer.Reset();
		m_Song.Reset();

		FBlockFileReader Reader(m_Playlist[m_iModule]);
   		if (!Reader.IsReady())
			return;

		// Load module
		m_Song.Reset(FNew FMODSong);

		if (!m_Song->Load(Reader))
		{
			// Module fail to load
			m_Song.Reset();

			// Remove from playlist
			m_Playlist.RemoveAt(m_iModule--);

			// Try the next song in list
			NextSong();
			return;
		}

		m_Replayer.Reset(FNew FMODReplayer(m_AudioDriver));
		m_Replayer->PlaybackStart(m_Song, MOD_FLOWFLAG_NOJUMPBACK);
	}

	void Main(int nArgs, char** pArgs)
	{
		if (nArgs < 2)
		{
			PrintHeading();

			printf("Usage: aamp <options> <file selection>\n\n");
			printf("File Formats:\n");
			printf("  *.XM          - FastTracker 2 module\n");
			printf("  *.S3M         - Scream Tracker 3 module\n");
			printf("  *.MTM         - Multi Track module\n");
			printf("  *.MOD         - Protracker module\n\n");

			printf("Options:\n");

			const char** pOptions = g_pOptions;

			while (*pOptions)
			{
				FTerminalUtil::SetCursorColumn(2);
				printf("%s", *pOptions++);
				FTerminalUtil::SetCursorColumn(16);
				printf("- %s\n", *pOptions++);
			}

			return;
		}

		// Parse command line
		int SampleRate = 44100;
		bool bRecursive = false;

		for (int i = 1; i < nArgs - 1; i++)
		{
			const char* pValue = 0x0;
			int iOption;

			if (!TranslateOption(pArgs[i], &pValue, &iOption))
				continue;

			switch (iOption)
			{
				case OPTION_RECURSIVE:
					bRecursive = true;
					break;
				case OPTION_SAMPLERATE:
					SampleRate = FMax(8000, FCStringToInt(pValue));
					break;
			}
		}

		// Create audio device
		m_AudioDriver = FClassFactory::Create("PortAudioDrv");
		if (!m_AudioDriver->Install(F_AUDIO_FMT_STEREO, SampleRate))
		{
			printf("Failed to initialize audio device\n");
			return;
		}

		// Build playlist
		BuildPlaylist(pArgs[nArgs-1], bRecursive);

		if (m_Playlist.IsEmpty())
		{
			printf("No files selected, exiting\n");
			return;
		}

		// Playlist might shrink if modules fail to load
		while (!m_bExit && m_Playlist.GetSize() > 0)
		{
			StartPlayback();

			if (m_Replayer)
			{
				PrintLayout();
				PrintPlayback();
			}
		}
	}

	void PrintPlayback()
	{
		int MeanOutput[64] = { 0 };

		while (!m_bExit && m_Replayer->IsPlaying())
		{
			const FMODFlow* pFlow = m_Replayer->GetFlow();

			FVoicePool* pMixer = m_Replayer->GetVoicePool();

			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
			FTerminalUtil::SetCursorPosition(2, ROW_PLAYER - 2);
			printf("Row: %02X, Pattern: %02X, Order: %02X/%02X, Speed: %02X, BPM: %03i",
				pFlow->GetRow(),
				pFlow->GetPattern(),
				pFlow->GetOrder(),
				m_Song->GetNumOrders(),
				pFlow->GetSpeed(),
				pFlow->GetBPM());

//			extern fp32 g_DebugMixTime;
//			printf(", MixTime: %.02f ms", g_DebugMixTime*1000);

			int nMaxVoices = m_Song->GetNumTracks();
			for (int i = 0; i < nMaxVoices; i++)
			{
				const int MaxVisualLevels = 30;

				FVoice* pVoice = pMixer->GetVoice(i);

				int Sample = pVoice->GetOutputLevel();

				if (Sample > MeanOutput[i])
					MeanOutput[i] = Sample;
				else if (MeanOutput[i] > 0)
					MeanOutput[i] = FMax(0, MeanOutput[i] - 1000);

				int CurrentVisualLevel = MaxVisualLevels * MeanOutput[i] / 0x7FFF;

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

				FTerminalUtil::SetCursorPosition(6, ROW_PLAYER + i);

				for (int j = 0; j < MaxVisualLevels; j++)
					printf(j < CurrentVisualLevel ? pChar : " ");
			}

			FTerminalUtil::Flush();

			if (CheckKey(VK_LMENU, false) && CheckKey(VK_ADD))
			{
				NextSong();
				return;
			}
			if (CheckKey(VK_LMENU, false) && CheckKey(VK_SUBTRACT))
			{
				PrevSong();
				return;
			}
			if (CheckKey(VK_LMENU, false) && CheckKey(VK_MULTIPLY))
			{
				m_Replayer->OrderJumpNext();
			}
			if (CheckKey(VK_LMENU, false) && CheckKey(VK_DIVIDE))
			{
				if (m_Replayer->GetMasterVolume() == 64)
					m_Replayer->SetMasterVolume(0);
				else
					m_Replayer->SetMasterVolume(64);
			}

			FSystem::ThreadSleep(1.0f / 10.0f);
		}

		// Play next song in list
		NextSong();
	}

	void BuildPlaylist(const char* pArg, bool bRecursive)
	{
		FFileCollector FileCollector(true);
		FSystem::DirectoryTraverse(pArg, bRecursive, &FileCollector);

		m_iModule = 0;
		m_Playlist.Reserve(FileCollector.m_Files.GetSize());

		FString File;

		for (int i = 0; i < FileCollector.m_Files.GetSize(); i++)
		{
			File = FileCollector.m_Files[i].GetLowerCase();

			if (File.Find(".xm")  != -1 ||
				File.Find(".s3m") != -1 ||
				File.Find(".mtm") != -1 ||
				File.Find(".mod") != -1)
			{
				m_Playlist.PushBack(FileCollector.m_Files[i]);
			}
		}
	}

	void NextSong()
	{
		if (++m_iModule >= m_Playlist.GetSize())
			m_iModule = 0;
	}

	void PrevSong()
	{
		if (--m_iModule < 0)
			m_iModule = m_Playlist.GetSize() - 1;
	}

	bool CheckKey(uint8 Key, bool bPress = true)
	{
		bool bDown = (GetAsyncKeyState(Key) & 0x8000) != 0;
		bool bWasDown = m_KeyState[Key];

		m_KeyState[Key] = bDown;

		return bPress ? bDown && !bWasDown : bDown;
	}
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		XMoudlePlayer
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class XMoudlePlayer : public FConsoleApplication
{
public:
	bool Initialize(int nArgs, char** ppArgs);
	void Finalize();
	void HandleInputEvent(const FInputState&, const FInputEvent&);

private:
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool XMoudlePlayer::Initialize(int nArgs, char** ppArgs)
{
	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Finalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::Finalize()
{
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::HandleInputEvent(const FInputState& State, const FInputEvent& Event)
{
	char Char = Event.GetCharEvent().GetChar();

	if (Char == 'Q')
	{
		m_pSystem->BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
	}
}

int main(int nArgs, char** ppArgs)
{
	XMoudlePlayer ModulePlayer;
	return ModulePlayer.Main(nArgs, ppArgs);

//	AAMP App;
//	App.Main(nArgs, pArgs);

	return 0;
}
