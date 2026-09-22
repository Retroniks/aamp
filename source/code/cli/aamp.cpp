// ----------------------------------------------------------------
// File: aamp.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cstdio>
#include <framework/base/log/threadlogger.h>
#include <framework/base/time/timer.h>
#include <framework/base/system/system.h>
#include <framework/base/io/filestream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/container/path.h>
#include <framework/base/container/uniquearray.h>
#include <framework/base/concurrency/thread.h>
#include <framework/base/text/commandline.h>
#include <framework/consoleapp/consoleapplication.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/dsp/dsp_limiter.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/input/inputdrv.h>
#include "../common/common.h"
#include "../common/playlist.h"
#include "../common/songreaderutil.h"

F_CLASS_LINK(FAudioDriver_MiniAudio);

#ifdef F_DEBUG
	const int LogSuppressFlags = 0;
#else
	const int LogSuppressFlags = FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING;
#endif

enum
{
	SWITCH_SHUFFLE,
	SWITCH_RECURSIVE,
	SWITCH_NO_LOOP,
	SWITCH_MONO,
	SWITCH_LOAD_STARRED,
	SWITCH_LOAD_PLAYLIST,
	SWITCH_REGRESSION_TEST,
	SWITCH_LOAD_TEST,
	SWITCH_NO_COLORS,
};

const FCommandLineSwitchDef g_aSwitchDecls[] =
{
	{ 's',	"shuffle",			"Shuffle playlist", 0 },
	{ 'r',	"recursive",		"Collect files recursively", 0 },
	{ 'n',	"no-loop",			"Never loop looping modules", 0 },
	{ 0,	"mono",				"Force mono mixing", 0 },
	{ 0,	"load-starred",		"Load starred songs", 0 },
	{ 0,	"load-playlist",	"Load songs from text file", 0 },
	{ 0,	"regression-test",	"", FCommandLineSwitchDef::HIDDEN },
	{ 0,	"load-test",		"", FCommandLineSwitchDef::HIDDEN },
	{ 0,	"no-colors",		"Disable colored output", 0 },
};

inline void print(const char Char) { fputc(Char, stdout); }
inline void print(const char* pString) { fputs(pString, stdout); }

// ----------------------------------------------------------------
// Function:	TruncateFilename
// Description:	N/A
// ----------------------------------------------------------------
static void TruncateFilename(FString& rFilename, int MaxLength)
{
	if (rFilename.GetLength() > MaxLength)
	{
		rFilename = rFilename.GetSubstring(0, MaxLength - 2);
		rFilename += "..";
	}
}

// ----------------------------------------------------------------
// Class:		AMoudlePlayerApp
// Description:	N/A
// ----------------------------------------------------------------
class AMoudlePlayerApp : public FConsoleApplication
{
	F_CLASS_DECLARE(AMoudlePlayerApp, FConsoleApplication);

public:
	virtual int Initialize(int nArgs, const char** ppArgs) override;
	virtual void Finalize() override;
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) override;
	virtual void OnSystemMessage(const FSystemMessage&) override;

	bool PlaySong();
	bool PlayFirstSong();
	bool PlayNextSong();

	void PrintHeading(bool bEndScreen, bool bClearScreen);
	void PrintPlaylist();
	void PrintPlayback();

	int RunRegressionTests();
	int RunLoadTests();

private:
	static void RenderingThreadMain(FThread*, void*);

	FCommandLine m_CommandLine;
	FPath m_WorkingDirectory;
	APlaylist m_Playlist;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FUniquePtr<FModuleAudioPlayer> m_Player;
	FModuleVisFrame m_FrameVis;
	FModuleSong m_Song;
	FModuleInfo m_Info;
	FString m_FindFilter;

	FThread m_RenderingThread;
	FMutex m_RenderingMutex;

	int m_aLastPrintedPan[32] = {};
	int m_aLastPrintedVolume[32] = {};

	bool m_bRenderPlaybackFrame = false;
	bool m_bFinding = false;
};

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
int AMoudlePlayerApp::Initialize(int nArgs, const char** ppArgs)
{
	if (const int ReturnCode = LSuperClass::Initialize(nArgs, ppArgs))
		return ReturnCode;

	const bool bParseSuccessful = m_CommandLine.Parse(nArgs, ppArgs, g_aSwitchDecls);
	const bool bLoadStarred = m_CommandLine.GetSwitch(SWITCH_LOAD_STARRED);
	const bool bLoadPlaylist = m_CommandLine.GetSwitch(SWITCH_LOAD_PLAYLIST);
	const bool bColoredOutput = m_CommandLine.GetSwitch(SWITCH_NO_COLORS) == false;

	SetColoredText(bColoredOutput);

	FArray<FStaticString> Arguments;
	m_CommandLine.GetExecutableArguments(Arguments);

	if (!bParseSuccessful ||
		(bLoadStarred && bLoadPlaylist) ||
		(Arguments.GetNum() < 1 && !bLoadStarred) ||
		(Arguments.GetNum() != 0 && bLoadStarred) ||
		(Arguments.GetNum() != 1 && bLoadPlaylist))
	{
		if (bParseSuccessful)
			PrintHeading(true, false);

		print("\nUsage: aamp [<SWITCHES>] <FILE PATTERN> [FILE PATTERN ...]\n\n");
		print("Supported file formats:\n");
		printf("  %-30sFastTracker 2\n",				".XM");
		printf("  %-30sScream Tracker 3\n",				".S3M");
		printf("  %-30sMulti Track\n",					".MTM");
		printf("  %-30sSoundtracker / ProTracker\n\n",	".MOD");

		m_CommandLine.PrintHelp();

		return Terminate(0);
	}

	FThreadLogger LogSupress(LogSuppressFlags);
	FScopeLogger LogSupressScope(&LogSupress);

	PrintHeading(true, false);
	print("\nLoading...\n");

	// Initialize
	m_bFinding = false;

	if (bLoadStarred)
	{
		// Load playlist with starred songs
		m_Playlist.LoadStarred();
	}
	else if (bLoadPlaylist)
	{
		// Load playlist from text file
		m_Playlist.LoadM3U(Arguments[0]);
	}
	else
	{
		// Load playlist using all file filters
		for (int i = 0; i < Arguments.GetNum(); i++)
			m_Playlist.LoadPattern(Arguments[i].GetPtr(), m_CommandLine.GetSwitch(SWITCH_RECURSIVE));
	}

	// Exit if there are not files to play
	if (m_Playlist.IsEmpty())
	{
		print("No files in playlist, exiting\n");
		return Terminate(0);
	}

	// Shuffle
	if (m_CommandLine.GetSwitch(SWITCH_SHUFFLE))
		m_Playlist.Shuffle();

	// Check if we should run some tests
	if (m_CommandLine.GetSwitch(SWITCH_REGRESSION_TEST))
	{
		return Terminate(RunRegressionTests());
	}
	if (m_CommandLine.GetSwitch(SWITCH_LOAD_TEST))
	{
		return Terminate(RunLoadTests());
	}

	// Detect valid console needed for player
	if (GetScreenColumns() == 0 || GetScreenRows() == 0)
	{
		FLog::Error("No proper text console detected");
		return 1;
	}

	// Create audio driver
	m_AudioDriver = FClassFactory::Create("MiniAudioDrv");
	if (!m_AudioDriver || !m_AudioDriver->Install(FAudioInitInfo()))
	{
		print("Failed to initialize audio device, exiting\n");
		return 1;
	}

	// Initialize mixer
	{
		FAudioMixer& rMixer = m_AudioDriver->GetMixer();
		rMixer.GetMasterSubmixVoice().SetPostVolumeDB(AAMP_HEADROOM_MODULE_DB);
		rMixer.GetMasterSubmixVoice().SetDSP(rMixer.CreateDSP<FMixerDSP_Limiter>(AAMP_LIMITER_THRESHOLD, AAMP_LIMITER_RELEASE_TIME));
	}

	// Create player
	m_Player.Reset(new FModuleAudioPlayer(m_AudioDriver->GetMixer().GetMasterSubmixVoice()));
	m_Player->SetMono(m_CommandLine.GetSwitch(SWITCH_MONO));
	m_Player->SetLoopMode(m_CommandLine.GetSwitch(SWITCH_NO_LOOP) ? FModuleLoopMode::NEVER : FModuleLoopMode::AUTO);
	m_Player->SetVisualize(true);

	// Play first song
	PlayFirstSong();

	// Create rendering thread
	m_RenderingThread.Create("RenderingThread", RenderingThreadMain, this);

	return 0;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerApp::Finalize()
{
	// Wait for rendering thread to exit
	m_RenderingThread.Wait();

	// Destroy player
	m_Player.Reset();

	// Destroy audio driver
	if (m_AudioDriver)
	{
		m_AudioDriver.Reset();

		// Only print heading if successfully initialized
		PrintHeading(true, true);
		ResetCursor();
	}
}

// ----------------------------------------------------------------
// Function:	HandleInputEvent
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerApp::OnInputEvent(const FInputState&, const FInputEvent& Event)
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	bool bClearFind = false;
	bool bUpdateFind = false;

	if (Event.IsScanCodeEvent())
	{
		const FInputScanCode ScanCode = Event.GetScanCodeEvent().GetScanCode();

		if (ScanCode == F_INPUT_KEY_UP)
		{
			m_Playlist.SetSelected(m_Playlist.GetSelected() - 1);
			PrintPlaylist();
		}
		else if (ScanCode == F_INPUT_KEY_DOWN)
		{
			m_Playlist.SetSelected(m_Playlist.GetSelected() + 1);
			PrintPlaylist();
		}
		else if (ScanCode == F_INPUT_KEY_PAGEUP)
		{
			m_Playlist.SetSelected(m_Playlist.GetSelected() - 9);
			PrintPlaylist();
		}
		else if (ScanCode == F_INPUT_KEY_PAGEDOWN)
		{
			m_Playlist.SetSelected(m_Playlist.GetSelected() + 9);
			PrintPlaylist();
		}
		else if (ScanCode == F_INPUT_KEY_HOME)
		{
			m_Playlist.SetSelected(0);
			PrintPlaylist();
		}
		else if (ScanCode == F_INPUT_KEY_END)
		{
			m_Playlist.SetSelected(m_Playlist.GetNum() - 1);
			PrintPlaylist();
		}
		else if (ScanCode == F_INPUT_KEY_RETURN)
		{
			m_bFinding = false;
			bClearFind = true;
			if (m_Playlist.SetPlaying(m_Playlist.GetSelected()))
				PlaySong();
		}
		else if (ScanCode == F_INPUT_KEY_SPACE)
		{
			if (m_AudioDriver->IsStarted())
				m_AudioDriver->Stop();
			else
				m_AudioDriver->Start();
		}
		else if (ScanCode == F_INPUT_KEY_BACKSPACE)
		{
			if (m_FindFilter.IsNonEmpty())
				m_FindFilter.PopBack();
			m_Playlist.SetSelected(0);
			bUpdateFind = true;
		}
		else if (ScanCode == F_INPUT_KEY_ESC)
		{
			if (m_bFinding)
				bClearFind = true;
			else
				m_Playlist.SetSelected(m_Playlist.GetPlaying());

			PrintPlaylist();
		}
	}
	else if (Event.IsTextEvent())
	{
		const char Char = FStringTools::ToLower( Event.GetTextEvent().GetText()[0] );

		if (m_bFinding)
		{
			if (m_FindFilter.GetLength() < 20)
			{
				m_FindFilter += Char;
				m_Playlist.SetSelected(0);
				bUpdateFind = true;
			}
		}
		else if (Char == 's')
		{
			m_Playlist.Shuffle();
			PrintPlaylist();
		}
		else if (Char == 'f')
		{
			if (!m_bFinding)
			{
				m_bFinding = true;
				bUpdateFind = true;
				m_Playlist.SetSelected(0);
				m_FindFilter.Clear();
			}
		}
		else if (Char == '*')
		{
			m_Playlist.StarPlaying();
			PrintPlaylist();
		}
		else if (Char == 'q')
		{
			Terminate(0);
		}
	}

	if (bClearFind)
	{
		m_bFinding = false;
		m_FindFilter.Clear();
	}
	if (bUpdateFind || bClearFind)
	{
		if (m_bFinding)
		{
			SetCursorPosition(0, 0);
			printf("%80s", "");
			SetCursorPosition(0, 1);
			printf("%80s", "");

			SetCursorColor(FAnsiColor::DWHITE);
			SetCursorPosition(0, 0);
			print("Type to find song in playlist. [ENTER] Play, [ESC] Abort");
			SetCursorPosition(0, 1);
			SetCursorColor(FAnsiColor::GRAY);
			print("> ");

			SetCursorColor(FAnsiColor::WHITE);
			printf("%s", m_FindFilter.GetPtr());
		}
		else
			PrintHeading(false, false);

		m_Playlist.Filter(m_FindFilter);

		if (bClearFind)
			m_Playlist.SetSelected(m_Playlist.GetPlaying());

		PrintPlaylist();
	}
}

// ----------------------------------------------------------------
// Function:	OnSystemMessage
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerApp::OnSystemMessage(const FSystemMessage& Msg)
{
	LSuperClass::OnSystemMessage(Msg);

	if (Msg.m_Type == FSystemMessage::CONSOLE_SIZE_CHANGE)
	{
		F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

		m_bRenderPlaybackFrame = true;

		// Clear cached volumes
		FMemory::Fill(m_aLastPrintedPan, sizeof(m_aLastPrintedPan), 255);
		FMemory::Fill(m_aLastPrintedVolume, sizeof(m_aLastPrintedVolume), 255);

		// Clear screen
		PrintHeading(false, true);
		PrintPlaylist();
		PrintPlayback();
	}
}

// ----------------------------------------------------------------
// Function:	RenderingThreadMain
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerApp::RenderingThreadMain(FThread*, void* pData)
{
	AMoudlePlayerApp* pModulePlayer = (AMoudlePlayerApp*)pData;

	while (!pModulePlayer->IsTerminating())
	{
		// Sleep some
		FPlatform::ThreadSleep(FDuration::FromMillisecondsF64(66.0));

		pModulePlayer->PrintPlayback();

		// Auto play next song
		{
			F_CRITICAL_SECTION_SCOPE(pModulePlayer->m_RenderingMutex);

			if (!pModulePlayer->m_Player->IsPlaying())
			{
				const bool bPlayNext = pModulePlayer->PlayNextSong();
				if (!bPlayNext)
					pModulePlayer->Terminate(0);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	PlaySong
// Description:	N/A
// ----------------------------------------------------------------
bool AMoudlePlayerApp::PlaySong()
{
	FThreadLogger ThreadLogger(LogSuppressFlags);
	FScopeLogger ScopeThreadLogger(&ThreadLogger);

	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	const int iPlayingOrder = m_Playlist.GetPlaying();

	if (m_Playlist.GetStatus(iPlayingOrder) == APlaylist::STATUS_LOAD_FAILED)
		return false;

	m_Player->Stop();

	ASongReaderUtil SongReaderUtil;
	FUniquePtr<FReader> Reader = SongReaderUtil.Open(m_Playlist.GetSong(iPlayingOrder));

	// Try load
	FModulePreferences Preferences;
	if (m_Song.Load(Reader, Preferences, &m_Info))
	{
		m_Playlist.SetSelected(iPlayingOrder);

		// Clear cached volumes
		FMemory::Fill(m_aLastPrintedPan, sizeof(m_aLastPrintedPan), 255);
		FMemory::Fill(m_aLastPrintedVolume, sizeof(m_aLastPrintedVolume), 255);

		// Clear screen
		PrintHeading(false, true);
		PrintPlaylist();
		m_bRenderPlaybackFrame = true;

		// Set load status
		if (ThreadLogger.GetNumErrors() == 0 && ThreadLogger.GetNumWarnings() == 0)
			m_Playlist.SetStatus(iPlayingOrder, APlaylist::STATUS_LOAD_OK);
		else
			m_Playlist.SetStatus(iPlayingOrder, APlaylist::STATUS_LOAD_WITH_WARNINGS);

		// And play
		m_Player->Play(&m_Song);
		m_AudioDriver->Start();

		return true;
	}
	else
	{
		// Broken file
		m_Playlist.SetStatus(iPlayingOrder, APlaylist::STATUS_LOAD_FAILED);
		return false;
	}
}

// ----------------------------------------------------------------
// Function:	PlayFirstSong
// Description:	N/A
// ----------------------------------------------------------------
bool AMoudlePlayerApp::PlayFirstSong()
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	if (m_Playlist.SetPlaying(0))
	{
		do
		{
			if (PlaySong())
				return true;
		}
		while (m_Playlist.SetNextPlaying());
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	PlayNextSong
// Description:	N/A
// ----------------------------------------------------------------
bool AMoudlePlayerApp::PlayNextSong()
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	while (m_Playlist.SetNextPlaying())
	{
		if (PlaySong())
			return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	PrintHeading
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerApp::PrintHeading(bool bEndScreen, bool bClearScreen)
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	if (bClearScreen)
	{
		ClearScreen();
		HideCursor();
	}

	SetCursorColor(FAnsiColor::DWHITE);

	if (bEndScreen)
	{
		printf("aamp (An Accurate Module Player), %s\n", AAMP_VERSION);
		printf("built %s by %s\n", AAMP_DATE, AAMP_AUTHOR);
	}
	else
	{
		SetCursorPosition(0, 0);
		printf("aamp, %s, by %s\n", AAMP_VERSION, AAMP_AUTHOR);
		print("[UP/DOWN] Select, [ENTER] Play, [f] Find, [s] Shuffle, [*] Star, [q] Quit\n");
	}
}

// ----------------------------------------------------------------
// Function:	PrintPlaylist
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerApp::PrintPlaylist()
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	const int nMaxVisibleSongs = GetScreenRows() - 8;
	const int RowStart = 5;
	const int RowEnd = RowStart + nMaxVisibleSongs + 1;
	const int Column = 60;

	const int nSongs = m_Playlist.GetNum();
	const int nVisibleSongs = FMin(nSongs, nMaxVisibleSongs);
	const int iPlayingOrder = m_Playlist.GetPlaying();
	const int iSelectedOrder = m_Playlist.GetSelected();

	const int Offset = FClamp(iSelectedOrder - nVisibleSongs/2, 0, FMax(0, nSongs - nVisibleSongs));
	const int iLast = FMin(nVisibleSongs + Offset, nSongs);
	const int iFirst = FMin(Offset, iLast);

	const int MaxRowLength = GetScreenColumns() - 60;
	if (MaxRowLength <= 8)
		return;

	int Row = RowStart;

	SetCursorColor(FAnsiColor::GRAY);
	SetCursorPosition(Column, Row++);
	printf("Playlist (%i)   ", nSongs);

	FString ClearRowString;
	ClearRowString.SetLength(MaxRowLength);
	FMemory::Fill(ClearRowString.GetPtr(), MaxRowLength, ' ');

	for (int iOrder = iFirst; iOrder < iLast; iOrder++)
	{
		const FPath& Song = m_Playlist.GetSong(iOrder);

		// Clear
		SetCursorPosition(Column, Row);
		print(ClearRowString.GetPtr());
		SetCursorPosition(Column, Row);

		// Print number
		if (iOrder == iSelectedOrder)
			SetCursorColor(FAnsiColor::WHITE);
		else
			SetCursorColor(FAnsiColor::DYELLOW);

		printf("%i", iOrder + 1);

		// Starred
		SetCursorColor(FAnsiColor::YELLOW);
		print(m_Playlist.IsStarredSong(iOrder) ? "*" : " ");

		// Print song name
		if (iOrder == iPlayingOrder)
			SetCursorColor(FAnsiColor::WHITE);
		else if (m_Playlist.GetStatus(iOrder) == APlaylist::STATUS_LOAD_FAILED)
			SetCursorColor(FAnsiColor::RED);
		else if (m_Playlist.GetStatus(iOrder) == APlaylist::STATUS_LOAD_WITH_WARNINGS)
			SetCursorColor(FAnsiColor::DGREEN);
		else if (m_Playlist.GetStatus(iOrder) == APlaylist::STATUS_LOAD_OK)
			SetCursorColor(FAnsiColor::GREEN);
		else
			SetCursorColor(FAnsiColor::GRAY);

		if ((iOrder == iFirst && iFirst > 0) || (iOrder == iLast - 1 && iLast < nSongs))
		{
			SetCursorColor(FAnsiColor::DWHITE);
			print("<more>");
		}
		else
		{
			const int MaxFilenameLength = MaxRowLength - FMath::Log10(uint32(iOrder + 1)) - 2;
			FString Filename = FPath::ConstructFilename(Song).GetFilename();
			TruncateFilename(Filename, MaxFilenameLength);
			print(Filename.GetPtr());
		}

		Row++;
	}

	// Clear remaining rows
	while (Row < RowEnd)
	{
		SetCursorPosition(Column, Row++);
		print(ClearRowString.GetPtr());
	}
}

// ----------------------------------------------------------------
// Function:	CalcQuantizedFloat
// Description:	N/A
// ----------------------------------------------------------------
static void CalcQuantizedFloat(float32 Input, int nSteps, int nFractionSteps, int& rOutInt, int& rOutFraction)
{
	const float32 ScaledInput = Input * (nSteps + 1.0f / nFractionSteps - 1.0f);

	rOutInt = int(ScaledInput);
	rOutFraction = int(FMath::Frac(ScaledInput) * nFractionSteps);
}

// ----------------------------------------------------------------
// Function:	PrintPlayback
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerApp::PrintPlayback()
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	if (!m_Player->IsPlaying())
		return;

	const int nVolumeSteps = 12;
	const int nPanSteps = 13;
	const int nFracSteps = 3;

	const FAnsiColor aFractionToColor[nFracSteps] = { FAnsiColor::WHITE, FAnsiColor::DWHITE, FAnsiColor::GRAY };

#ifdef F_PLATFORM_WINDOWS
	const uint8 aFractionToChar[nFracSteps] = { 0xB1, 0xB1, 0xB1 }; // Extended ASCII
#else
	const uint8 aFractionToChar[nFracSteps] = { '#', '#', '#' }; // Normal ASCII
#endif

	// Render max 32 channels
	const int nChannels = FMin(32, m_Song.GetNumChannels());

	if (m_bRenderPlaybackFrame)
	{
		const int iPlaying = m_Playlist.GetPlaying();
		const FString& PlayingSongPath = m_Playlist.GetSong(iPlaying);
		FString PlayingSongFilename = FPath::ConstructFilename(PlayingSongPath).GetFilename();
		TruncateFilename(PlayingSongFilename, 60);

		SetCursorColor(FAnsiColor::GRAY);
		SetCursorPosition(0, 3);
		print("Filename");
		SetCursorPosition(0, 4);
		print("Name");

		SetCursorPosition(38, 4);
		print("Tracker");

		SetCursorPosition(0, 5);
		print("Row     Pos       Pattern    Speed    Tempo    ");

		for (int i = (nChannels+15)/16; i--;)
		{
			SetCursorPosition(i*30, 7);
			print("Ch    Volume       Panning");
		}

		SetCursorColor(FAnsiColor::DWHITE);
		SetCursorPosition(9, 3);
		print(PlayingSongFilename.GetPtr());

		SetCursorPosition(5, 4);
		print(m_Info.m_Name.GetPtr());

		SetCursorPosition(46, 4);
		print(m_Info.m_TrackerName.GetPtr());

		m_bRenderPlaybackFrame = false;
	}

	// State statistics
	{
		SetCursorColor(FAnsiColor::DWHITE);

		const auto SampleClock = m_AudioDriver->GetMixer().GetSampleClock();
		m_Player->UpdateVisualization(SampleClock, m_FrameVis);

		const FModuleState& State = m_FrameVis.m_State;
		const int Row = State.GetLastRow();
		const int Pos = State.GetOrder();
		const int Speed = State.GetSpeed();
		const int Tempo = State.GetTempo();
		const int Pattern = State.GetPattern();

		SetCursorPosition(4, 5);
		printf("%.3X", Row);

		SetCursorPosition(12, 5);
		printf("%.2X/%.2X", Pos, m_Song.GetNumOrders() - 1);

		SetCursorPosition(26, 5);
		printf("%.2X", Pattern);

		SetCursorPosition(35, 5);
		printf("%.2X", Speed);

		SetCursorPosition(44, 5);
		printf("%d ", Tempo);
	}

	const int StartingRow = 8;

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		const auto& ChannelVis = m_FrameVis.m_aChannels[iChannel];

		// Voice pan and volume from 0 to 128
		float32 VoicePan = 0.0f;
		float32 VoiceVolume = 0.0f;

		// Voice pan and volume from 0 to 128
		if (ChannelVis.m_aOutput[0] > 0.0f || ChannelVis.m_aOutput[1] > 0.0f)
			VoicePan = 0.5f + 0.5f * (ChannelVis.m_aOutput[1] - ChannelVis.m_aOutput[0]) / FMax(ChannelVis.m_aOutput[1], ChannelVis.m_aOutput[0]);
		else
			VoicePan = 0.5f;

		VoiceVolume = FMax(ChannelVis.m_aOutput[0], ChannelVis.m_aOutput[1]);

		// Calculate panning and fraction
		int VoicePanInt;
		int VoicePanFrac;
		CalcQuantizedFloat(VoicePan, nPanSteps, nFracSteps, VoicePanInt, VoicePanFrac);

		// Calculate volume and fraction
		int VoiceVolumeInt;
		int VoiceVolumeFrac;
		CalcQuantizedFloat(VoiceVolume, nVolumeSteps, nFracSteps, VoiceVolumeInt, VoiceVolumeFrac);

		// Compute the "printed" value so we can see if it's changed from the last frame
		const int PrintedVoicePan = VoicePanInt*nFracSteps + VoicePanFrac;
		const int PrintedVoiceVolume = VoiceVolumeInt*nFracSteps + VoiceVolumeFrac;

		const int StartingColumn = iChannel < 16 ? 0 : 30;
		const int Row = StartingRow + (iChannel & 0xF);

		// Channel and volume
		if (m_aLastPrintedVolume[iChannel] != PrintedVoiceVolume)
		{
			int Column = StartingColumn;

			SetCursorPosition(Column, Row);

			if (VoiceVolume > 0.0f)
				SetCursorColor(FAnsiColor::YELLOW);
			else
				SetCursorColor(FAnsiColor::DYELLOW);
			printf("%.02i ", iChannel + 1);

			Column += 3;

			SetCursorColor(FAnsiColor::GRAY);
			print("------------");

			SetCursorPosition(Column + VoiceVolumeInt, Row);
			SetCursorColor(aFractionToColor[VoiceVolumeFrac]);
			print(aFractionToChar[VoiceVolumeFrac]);

			if (VoiceVolumeFrac > 0)
			{
				SetCursorColor(aFractionToColor[nFracSteps - VoiceVolumeFrac]);
				print(aFractionToChar[nFracSteps - VoiceVolumeFrac]);
			}

			m_aLastPrintedVolume[iChannel] = PrintedVoiceVolume;
		}

		// Panning
		if (m_aLastPrintedPan[iChannel] != PrintedVoicePan)
		{
			const int Column = StartingColumn + 13 + 3;

			SetCursorPosition(Column, Row);
			SetCursorColor(FAnsiColor::GRAY);
			print("-------------");

			SetCursorPosition(Column + VoicePanInt, Row);
			SetCursorColor(aFractionToColor[VoicePanFrac]);

			print(aFractionToChar[VoicePanFrac]);
			if (VoicePanFrac > 0)
			{
				SetCursorColor(aFractionToColor[nFracSteps - VoicePanFrac]);
				print(aFractionToChar[nFracSteps - VoicePanFrac]);
			}

			m_aLastPrintedPan[iChannel] = PrintedVoicePan;
		}
	}
}

// ----------------------------------------------------------------
// Function:	RunRegressionTests
// Description:	N/A
// ----------------------------------------------------------------
int AMoudlePlayerApp::RunRegressionTests()
{
	struct LTestChannel
	{
		LTestChannel() : m_bPlaying(false), m_bCanResume(false), m_Rate(-1), m_VolumeL(-1), m_VolumeR(-1), m_iInstrument(-1), m_iSample(-1), m_Tick(-1) { }

		bool m_bPlaying;
		bool m_bCanResume;
		int m_Rate;
		int m_VolumeL;
		int m_VolumeR;
		int m_iInstrument;
		int m_iSample;
		int m_Tick;
	};

	FModuleInfo Info;
	FModuleFrame Frame;
	FModuleReplayer Replayer;
	FModulePreferences Preferences;
	FArray<LTestChannel> Channels;
	FString Log;
	int nFailed = 0;

	for (int i = 0; i < m_Playlist.GetNum(); i++)
	{
		const FPath& Filename = m_Playlist.GetSong(i);
		FString LogFilename = Filename;
		LogFilename += ".log";

		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("[");

		bool bSongLoaded;
		FModuleSong Song;
		FThreadLogger LoadLog(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING | FThreadLogger::SUPRESS_ERROR);
		{
			FScopeLogger ScopeLogger(&LoadLog);
			FBlockFileReader File(Filename);
			bSongLoaded = Song.Load(File, Preferences, &Info);
		}

		if (bSongLoaded)
		{
			Channels.Clear();
			Channels.SetNum(Song.GetNumChannels());

			Log.Clear();
			Replayer.SetLoopMode(FModuleLoopMode::NEVER);
			Replayer.Load(&Song);

			const FModuleState& State = Frame.m_State;

			while (Replayer.RenderFrame(Frame))
			{
				for (const FModuleEvent& Event : Frame.m_Events)
				{
					switch (Event.m_Type)
					{
					case FModuleEvent::SAMPLE:
						Channels[Event.m_iChannel].m_iInstrument = Event.m_Parameter0;
						Channels[Event.m_iChannel].m_iSample = Event.m_Parameter1;
						break;
					case FModuleEvent::START:
						Channels[Event.m_iChannel].m_bPlaying = true;
						Channels[Event.m_iChannel].m_bCanResume = false;
						Channels[Event.m_iChannel].m_Tick = Event.m_Parameter0;
						break;
					case FModuleEvent::STOP:
						Channels[Event.m_iChannel].m_bPlaying = false;
						Channels[Event.m_iChannel].m_bCanResume = true;
						break;
					case FModuleEvent::RESUME:
						if (Channels[Event.m_iChannel].m_bCanResume)
						{
							Channels[Event.m_iChannel].m_bPlaying = true;
							Channels[Event.m_iChannel].m_bCanResume = false;
						}
						break;
					case FModuleEvent::RATE:
						Channels[Event.m_iChannel].m_Rate = Event.m_Parameter0;
						break;
					case FModuleEvent::VOLUME:
						Channels[Event.m_iChannel].m_VolumeL = Event.m_Parameter0 >> 5;
						Channels[Event.m_iChannel].m_VolumeR = Event.m_Parameter1 >> 5;
						break;
					default:
						F_BREAKPOINT;
					}
				}

				Log += FStringFormat("ROW:%.2X ORD:%.2X PAT:%.2X SPD:%.2i BPM:%.3i", State.GetLastRow(), State.GetOrder(), State.GetPattern(), State.GetSpeed(), State.GetTempo());

				for (int iChannel = 0; iChannel < Channels.GetNum(); iChannel++)
				{
					LTestChannel& rChannel = Channels[iChannel];

					if (rChannel.m_bPlaying)
					{
						Log += FStringFormat(" | CH:%.2i I:%i S:%i VL:%.2X VR:%.2X R:%i T:%i",
							iChannel,
							rChannel.m_iInstrument,
							rChannel.m_iSample,
							rChannel.m_VolumeL,
							rChannel.m_VolumeR,
							rChannel.m_Rate,
							rChannel.m_Tick
						);

						++rChannel.m_Tick;
					}
				}

				Log += '\n';
			}
		}
		else
			Log = LoadLog.GetLog();

		if (!FFileSystem::FileExists(LogFilename) || FFileSystem::GetFileTime(Filename, FFileSystem::LTime::MODIFIED) > FFileSystem::GetFileTime(LogFilename, FFileSystem::LTime::MODIFIED))
		{
			// Generate new log file
			FBlockFileWriter LogFile(LogFilename);
			LogFile.Write(Log.GetPtr(), Log.GetLength());

			SetCursorColor(FAnsiColor::YELLOW);
			FLog::Print("NEW ");
		}
		else
		{
			// Compare against old log file
			FString OldLog;
			{
				FFileReader LogFile(LogFilename);
				FStreamUtil::ReadStream(LogFile, OldLog);
			}

			const FString FailLogFilename = LogFilename + ".fail";

			if (Log == OldLog)
			{
				FFileSystem::DeleteFile(FailLogFilename);

				SetCursorColor(FAnsiColor::GREEN);
				FLog::Print("PASS");
			}
			else
			{
				FBlockFileWriter LogFile(FailLogFilename);
				LogFile.Write(Log.GetPtr(), Log.GetLength());

				SetCursorColor(FAnsiColor::RED);
				FLog::Print("FAIL");
				nFailed++;
			}
		}

		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("] %s (%s)\n", Filename.GetFilename().GetPtr(), Info.m_Name.GetPtr());

		if (FSystem::IsBreakRequested())
		{
			FLog::Print("Interrupted\n");
			return 1;
		}
	}

	if (nFailed > 0)
	{
		FLog::Print("\n%i tests failed!\n", nFailed);

		if (FPlatform::IsDebuggerPresent())
			F_BREAKPOINT;
	}

	return nFailed == 0 ? 0 : 1;
}

// ----------------------------------------------------------------
// Function:	RunLoadTests
// Description:	N/A
// ----------------------------------------------------------------
int AMoudlePlayerApp::RunLoadTests()
{
	FBlockFileWriter LogFile("load_test.log");
	FScopeLogTimer Timer(nullptr, "Finished in %s\n");

	FModuleInfo Info;
	FModuleSong Song;
	FModulePreferences Preferences;

	int nFailed = 0;
	int LastProgress = -1;

	for (int iSong = 0; iSong < m_Playlist.GetNum(); iSong++)
	{
		const FPath& Filename = m_Playlist.GetSong(iSong);

		bool bSongLoaded;
		FThreadLogger LoadLog(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING | FThreadLogger::SUPRESS_ERROR);
		{
			FScopeLogger ScopeLogger(&LoadLog);
			FBlockFileReader File(Filename);
			bSongLoaded = Song.Load(File, Preferences, &Info);
		}

		if (bSongLoaded)
		{
			// Dig out used effects
			FUniqueArray<uint8> UsedEffects;
			const int nPatterns = Song.GetNumPatterns();
			for (int iPattern = 0; iPattern < nPatterns; iPattern++)
			{
				const FModulePattern& Pattern = Song.GetPattern(iPattern);
				for (const FModuleNote& Note : Pattern.GetNotes())
				{
					if (Note.m_Effect)
						UsedEffects.Insert(Note.m_Effect);
				}
			}

			// Convert used effects to string
			FString UsedEffectsString;
			for (const uint8& Effect : UsedEffects)
				UsedEffectsString += FStringFormat("%X ", Effect);

			FStreamUtil::WriteLine(LogFile, FStringFormat("[LOAD OK] %s (Tracker: %s) (Effects: %s)", Filename.GetPtr(), Info.m_TrackerName.GetPtr(), UsedEffectsString.GetPtr()));
		}
		else
		{
			nFailed++;
			FStreamUtil::WriteLine(LogFile, FStringFormat("[LOAD FAILED] %s", Filename.GetPtr()));
		}

		// Print load warnings
		FStreamUtil::WriteLine(LogFile, LoadLog.GetLog());

		// Print progress
		if (m_Playlist.GetNum() > 1)
		{
			const int Progress = 100 * iSong / (m_Playlist.GetNum() - 1);
			if (Progress != LastProgress)
			{
				printf("\rRunning load test: %i%%", Progress);
				LastProgress = Progress;
			}
		}

		if (FSystem::IsBreakRequested())
		{
			FLog::Print("Interrupted\n");
			return 1;
		}
	}

	printf("\n%d modules failed to load\n", nFailed);

	return nFailed == 0 ? 0 : 1;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description:	N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	if (!AMountSave())
		return 1;

	static AMoudlePlayerApp ModulePlayer;
	return ModulePlayer.Main(nArgs, ppArgs);
}
