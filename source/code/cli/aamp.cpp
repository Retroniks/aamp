// ----------------------------------------------------------------
// File: aamp.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <cstdio>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/base/log/threadlogger.h>
#include <framework/base/log/filelogger.h>
#include <framework/base/system/system.h>
#include <framework/base/time/timer.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/dsp/dsp_limiter.h>
#include <framework/input/inputdrv.h>
#include "../common/common.h"
#include "../common/songreaderutil.h"
#include "../common/songfilerenderer.h"
#include "aamp.h"

F_CLASS_LINK(FAudioDriver_MiniAudio);

#ifdef F_DEBUG
	const int LogSuppressFlags = 0;
#else
	const int LogSuppressFlags = FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING;
#endif

// Command-line switches
constexpr FCommandLineSwitchDef SWITCH_SHUFFLE = { 's', "shuffle", "Shuffle playlist after loading", 0 };
constexpr FCommandLineSwitchDef SWITCH_LOAD_STARRED = { 0, "load-starred", "Load starred songs", 0 };
constexpr FCommandLineSwitchDef SWITCH_LOAD_PLAYLIST = { 0, "load-playlist", "Load songs from .m3u file", 0 };
constexpr FCommandLineSwitchDef SWITCH_LOOP = { 0, "loop", "Set the loop mode of songs to auto, never or always (default never)", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef SWITCH_NO_INTERPOLATION = { 0, "no-interpolation", "Disable sample interpolation", 0 };
constexpr FCommandLineSwitchDef SWITCH_NO_COLORS = { 0, "no-colors", "Disable colored output", 0 };
constexpr FCommandLineSwitchDef SWITCH_MONO = { 0, "mono", "Force mono mixing", 0 };
constexpr FCommandLineSwitchDef SWITCH_RATE = { 0, "rate", "Set mixing sample rate", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef SWITCH_CONVERT_S3M_TO_IT = { 0, "convert-s3m-to-it", "Play S3M modules saved by Impulse Tracker with the IT replayer", 0 };
constexpr FCommandLineSwitchDef SWITCH_RENDER_WAV = { 0, "render-wav", "Render songs to WAV files in the specified directory", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef SWITCH_RENDER_NORMALIZE = { 0, "render-normalize", "Normalize rendered songs to a target loudness in LUFS (ITU-R BS.1770-4 / EBU R128)", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef SWITCH_RENDER_CEILING = { 0, "render-ceiling", "Set the limiter ceiling of rendered songs in dBFS", FCommandLineSwitchDef::REQUIRE_VALUE };
constexpr FCommandLineSwitchDef SWITCH_RENDER_OVERWRITE = { 0, "render-overwrite", "Overwrite existing rendered files instead of skipping them", 0 };
constexpr FCommandLineSwitchDef SWITCH_RENDER_STEMS = { 0, "render-stems", "Render each channel of a song to its own file in a directory named after the song (stems)", 0 };
constexpr FCommandLineSwitchDef SWITCH_RENDER_SECTIONS = { 0, "render-sections", "Render each section of a song with more than one to its own file", 0 };
constexpr FCommandLineSwitchDef SWITCH_REGRESSION_TEST = { 0, "regression-test", "Run regression test", FCommandLineSwitchDef::HIDDEN };
constexpr FCommandLineSwitchDef SWITCH_LOAD_TEST = { 0, "load-test", "Run load test", FCommandLineSwitchDef::HIDDEN };
constexpr FCommandLineSwitchDef SWITCH_SECTIONS = { 0, "sections", "Print the song sections in the load test", FCommandLineSwitchDef::HIDDEN };
constexpr FCommandLineSwitchDef SWITCH_LOG = { 0, "log", "Write log output to file", FCommandLineSwitchDef::REQUIRE_VALUE | FCommandLineSwitchDef::HIDDEN };

// Helper functions to print to stdout without using FLog, which is suppressed in Initialize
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
// Function:	ParseLoopMode
// Description:	Logs an error and returns false if the loop switch names no loop mode
// ----------------------------------------------------------------
static bool ParseLoopMode(const FCommandLine& CommandLine, FModuleLoopMode& rLoopMode)
{
	FString Value;
	if (!CommandLine.GetSwitchValue(SWITCH_LOOP, Value))
		return true;

	// The names are in the order of the loop modes
	const char* ppNames[] = { "auto", "never", "always", nullptr };
	if (Value.TryParseEnum(rLoopMode, ppNames))
		return true;

	FLog::Error("'--%s=%s' is not a valid value, expected auto, never or always", SWITCH_LOOP.m_pLongName, Value.GetPtr());

	return false;
}

// ----------------------------------------------------------------
// Function:	~AMoudlePlayerConsoleApp
// Description:	N/A
// ----------------------------------------------------------------
AMoudlePlayerConsoleApp::~AMoudlePlayerConsoleApp()
{
	// Finalize is not called when Initialize fails, which is how the tests exit
	if (m_FileLogger != nullptr)
		FLog::RemoveLogger(m_FileLogger.GetPtr());
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
int AMoudlePlayerConsoleApp::Initialize(int nArgs, const char** ppArgs)
{
	if (const int ReturnCode = LSuperClass::Initialize(nArgs, ppArgs))
		return ReturnCode;

	FVirtualFileSystem::MountSave("", "aamp");

	LOptions Options;
	if (!ParseCommandLine(nArgs, ppArgs, Options))
		return Terminate(0);

	// Added before the suppressing logger so it gets the same output as the console
	if (!OpenLogFile())
		return 1;

	// Suppresses the output of everything that runs after it, so it has to stay in this scope
	FThreadLogger LogSupress(LogSuppressFlags);
	FScopeLogger LogSupressScope(&LogSupress);

	PrintHeading(true, false);
	print("\nLoading...\n");

	if (!LoadPlaylist(Options))
		return Terminate(0);

	// Check if we should run some tests
	if (m_CommandLine.HasSwitch(SWITCH_REGRESSION_TEST))
	{
		return Terminate(RunRegressionTests());
	}
	if (m_CommandLine.HasSwitch(SWITCH_LOAD_TEST))
	{
		return Terminate(RunLoadTests(m_CommandLine.HasSwitch(SWITCH_SECTIONS)));
	}

	// Render songs to files, which needs no console or audio device
	if (FString Directory; m_CommandLine.GetSwitchValue(SWITCH_RENDER_WAV, Directory))
	{
		return Terminate(RenderFiles(Directory, Options));
	}

	// Detect valid console needed for player
	if (GetScreenColumns() == 0 || GetScreenRows() == 0)
	{
		FLog::Error("No proper text console detected");
		return 1;
	}

	if (!CreateAudioDriver(Options.m_SampleRate))
		return 1;

	CreatePlayer(Options.m_LoopMode);
	PlayFirstSong();

	// Create rendering thread
	m_RenderingThread.Create("RenderingThread", RenderingThreadMain, this);

	return 0;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerConsoleApp::Finalize()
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
void AMoudlePlayerConsoleApp::OnInputEvent(const FInputState&, const FInputEvent& Event)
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
			const int iPlaying = m_Playlist.GetPlaying();
			if (iPlaying != -1)
				m_Starred.Toggle(m_Playlist.GetSong(iPlaying));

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
void AMoudlePlayerConsoleApp::OnSystemMessage(const FSystemMessage& Msg)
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
void AMoudlePlayerConsoleApp::RenderingThreadMain(FThread*, void* pData)
{
	AMoudlePlayerConsoleApp* pModulePlayer = (AMoudlePlayerConsoleApp*)pData;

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
// Function:	ParseCommandLine
// Description:	Prints the usage and returns false if the switches or the arguments are not valid
// ----------------------------------------------------------------
bool AMoudlePlayerConsoleApp::ParseCommandLine(int nArgs, const char** ppArgs, LOptions& rOptions)
{
	m_CommandLine.RegisterSwitch(SWITCH_SHUFFLE);
	m_CommandLine.RegisterSwitch(SWITCH_LOAD_STARRED);
	m_CommandLine.RegisterSwitch(SWITCH_LOAD_PLAYLIST);
	m_CommandLine.RegisterSwitch(SWITCH_LOOP);
	m_CommandLine.RegisterSwitch(SWITCH_NO_INTERPOLATION);
	m_CommandLine.RegisterSwitch(SWITCH_NO_COLORS);
	m_CommandLine.RegisterSwitch(SWITCH_MONO);
	m_CommandLine.RegisterSwitch(SWITCH_RATE);
	m_CommandLine.RegisterSwitch(SWITCH_CONVERT_S3M_TO_IT);
	m_CommandLine.RegisterSwitch(SWITCH_RENDER_WAV);
	m_CommandLine.RegisterSwitch(SWITCH_RENDER_NORMALIZE);
	m_CommandLine.RegisterSwitch(SWITCH_RENDER_CEILING);
	m_CommandLine.RegisterSwitch(SWITCH_RENDER_OVERWRITE);
	m_CommandLine.RegisterSwitch(SWITCH_RENDER_STEMS);
	m_CommandLine.RegisterSwitch(SWITCH_RENDER_SECTIONS);
	m_CommandLine.RegisterSwitch(SWITCH_REGRESSION_TEST);
	m_CommandLine.RegisterSwitch(SWITCH_LOAD_TEST);
	m_CommandLine.RegisterSwitch(SWITCH_SECTIONS);
	m_CommandLine.RegisterSwitch(SWITCH_LOG);

	const bool bParseSuccessful = m_CommandLine.Parse(nArgs, ppArgs);

	rOptions.m_Arguments = m_CommandLine.GetExecutableArguments();

	rOptions.m_bLoadStarred = m_CommandLine.HasSwitch(SWITCH_LOAD_STARRED);
	rOptions.m_bLoadPlaylist = m_CommandLine.HasSwitch(SWITCH_LOAD_PLAYLIST);
	rOptions.m_bNormalize = m_CommandLine.HasSwitch(SWITCH_RENDER_NORMALIZE);
	rOptions.m_SampleRate = F_AUDIO_DEFAULT_RATE;
	rOptions.m_LimiterCeilingDB = AAMP_LIMITER_THRESHOLD;
	m_ModulePreferences.m_bConvertS3MToIT = m_CommandLine.HasSwitch(SWITCH_CONVERT_S3M_TO_IT);

	// Enable or disable colored text
	SetColoredText(m_CommandLine.HasSwitch(SWITCH_NO_COLORS) == false);

	// Validate
	const int nArguments = rOptions.m_Arguments.GetNum();
	const bool bSampleRateValid = m_CommandLine.ParseSwitchValue(SWITCH_RATE, rOptions.m_SampleRate, AAMP_RENDER_SAMPLE_RATE_MIN, AAMP_RENDER_SAMPLE_RATE_MAX);
	const bool bNormalizeValid = m_CommandLine.ParseSwitchValue(SWITCH_RENDER_NORMALIZE, rOptions.m_NormalizeLUFS, -70.0f, 0.0f);
	const bool bCeilingValid = m_CommandLine.ParseSwitchValue(SWITCH_RENDER_CEILING, rOptions.m_LimiterCeilingDB, AAMP_RENDER_CEILING_DB_MIN, AAMP_RENDER_CEILING_DB_MAX);
	const bool bLoopModeValid = ParseLoopMode(m_CommandLine, rOptions.m_LoopMode);
	const bool bSwitchesValid = bParseSuccessful && bSampleRateValid && bNormalizeValid && bCeilingValid && bLoopModeValid;
	const bool bBothLoadSwitches = rOptions.m_bLoadStarred && rOptions.m_bLoadPlaylist;
	const bool bNoFilePattern = nArguments < 1 && !rOptions.m_bLoadStarred;
	const bool bPatternWithStarred = nArguments != 0 && rOptions.m_bLoadStarred;
	const bool bNotOnePlaylistFile = nArguments != 1 && rOptions.m_bLoadPlaylist;

	if (bSwitchesValid && !bBothLoadSwitches && !bNoFilePattern && !bPatternWithStarred && !bNotOnePlaylistFile)
		return true;

	// The parser has already logged an invalid switch
	PrintUsage(bSwitchesValid);

	return false;
}

// ----------------------------------------------------------------
// Function:	PrintUsage
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerConsoleApp::PrintUsage(bool bPrintHeading)
{
	if (bPrintHeading)
		PrintHeading(true, false);

	print("\nUsage: aamp [<SWITCHES>] <FILE PATTERN> [FILE PATTERN ...]\n\n");
	print("File patterns use glob syntax and are case insensitive:\n");
	printf("  %-30sMatches one character in a file or directory name\n",	"?");
	printf("  %-30sMatches any characters in a file or directory name\n",	"*");
	printf("  %-30sMatches any number of directories including inside ZIP archives\n",	"**");
	print("\n");
	print("Supported file formats:\n");
	printf("  %-30sProTracker\n",					".MOD");
	printf("  %-30sScream Tracker 3\n",				".S3M");
	printf("  %-30sImpulse Tracker\n",				".IT");
	printf("  %-30sFastTracker 2\n",				".XM");
	printf("  %-30sMulti Track\n",					".MTM");
	printf("  %-30sEpic MegaGames MASI\n",			".PSM");
	printf("  %-30sScream Tracker 2\n",				".STM");
	printf("  %-30sComposer 669\n",					".669");
	printf("  %-30sPoly Tracker\n",					".PTM");
	printf("  %-30sDigitrakker\n",					".MDL");
	printf("  %-30sUltra Tracker\n",				".ULT");
	printf("  %-30sX-Tracker\n",					".DMF");
	print("\n");

	m_CommandLine.PrintHelp();
}

// ----------------------------------------------------------------
// Function:	OpenLogFile
// Description:	N/A
// ----------------------------------------------------------------
bool AMoudlePlayerConsoleApp::OpenLogFile()
{
	FString LogFilename;
	if (!m_CommandLine.GetSwitchValue(SWITCH_LOG, LogFilename))
		return true;

	FUniquePtr<FFileLogger> FileLogger(new FFileLogger);
	if (!FileLogger->Open(LogFilename))
	{
		FLog::Error("Failed to open log file '%s'", LogFilename.GetPtr());
		return false;
	}

	m_FileLogger = FMove(FileLogger);
	FLog::AddLogger(m_FileLogger.GetPtr());

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadPlaylist
// Description:	N/A
// ----------------------------------------------------------------
bool AMoudlePlayerConsoleApp::LoadPlaylist(const LOptions& Options)
{
	if (Options.m_bLoadStarred)
	{
		// Load playlist with starred songs
		m_Playlist.Load(m_Starred.GetSongs());
	}
	else if (Options.m_bLoadPlaylist)
	{
		// Load playlist from text file
		m_Playlist.LoadM3U(Options.m_Arguments[0]);
	}
	else
	{
		// Load playlist using all file filters
		for (int i = 0; i < Options.m_Arguments.GetNum(); i++)
			m_Playlist.LoadPattern(Options.m_Arguments[i].GetPtr());
	}

	// Exit if there are not files to play
	if (m_Playlist.IsEmpty())
	{
		print("No files in playlist, exiting\n");
		return false;
	}

	if (m_CommandLine.HasSwitch(SWITCH_SHUFFLE))
		m_Playlist.Shuffle();

	return true;
}

// ----------------------------------------------------------------
// Function:	CreateAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
bool AMoudlePlayerConsoleApp::CreateAudioDriver(int SampleRate)
{
	FAudioInitInfo InitInfo;
	InitInfo.m_SampleRate = SampleRate;

	m_AudioDriver = FClassFactory::Create("MiniAudioDrv");
	if (!m_AudioDriver || !m_AudioDriver->Install(InitInfo))
	{
		print("Failed to initialize audio device, exiting\n");
		return false;
	}

	FAudioMixer& rMixer = m_AudioDriver->GetMixer();
	rMixer.GetMasterSubmixVoice().SetDSP(rMixer.CreateDSP<FMixerDSP_Limiter>(AAMP_LIMITER_THRESHOLD, AAMP_LIMITER_RELEASE_TIME));

	return true;
}

// ----------------------------------------------------------------
// Function:	CreatePlayer
// Description:	N/A
// ----------------------------------------------------------------
void AMoudlePlayerConsoleApp::CreatePlayer(FModuleLoopMode LoopMode)
{
	m_Player.Reset(new FModuleAudioPlayer(m_AudioDriver->GetMixer().GetMasterSubmixVoice()));
	m_Player->SetVolumeDB(AAMP_HEADROOM_MODULE_DB);
	m_Player->SetMono(m_CommandLine.HasSwitch(SWITCH_MONO));
	m_Player->SetLoopMode(LoopMode);
	m_Player->SetVisualize(true);
}

// ----------------------------------------------------------------
// Function:	PlaySong
// Description:	N/A
// ----------------------------------------------------------------
bool AMoudlePlayerConsoleApp::PlaySong()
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
	m_Song = Reader != nullptr ? FModuleSong::Load(*Reader, m_ModulePreferences, &m_Info) : FUniquePtr<FModuleSong>();
	if (m_Song != nullptr)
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
		m_Player->Play(m_Song.GetPtr());
		m_Player->SetInterpolation(m_CommandLine.HasSwitch(SWITCH_NO_INTERPOLATION) == false);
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
bool AMoudlePlayerConsoleApp::PlayFirstSong()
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
bool AMoudlePlayerConsoleApp::PlayNextSong()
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
void AMoudlePlayerConsoleApp::PrintHeading(bool bEndScreen, bool bClearScreen)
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
void AMoudlePlayerConsoleApp::PrintPlaylist()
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
		print(m_Starred.IsStarred(m_Playlist.GetSong(iOrder)) ? "*" : " ");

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
void AMoudlePlayerConsoleApp::PrintPlayback()
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	if (!m_Player->IsPlaying())
		return;

	const int nVolumeSteps = 12;
	const int nPanSteps = 13;
	const int nFracSteps = 3;

	const FAnsiColor aFractionToColor[nFracSteps] = { FAnsiColor::WHITE, FAnsiColor::DWHITE, FAnsiColor::GRAY };

	// The medium shade of code page 437 (B1h) in UTF-8
	const char* const aFractionToChar[nFracSteps] = { "\xE2\x96\x92", "\xE2\x96\x92", "\xE2\x96\x92" };

	// Render max 32 channels
	const int nChannels = FMin(32, m_Song->GetNumChannels());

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
		printf("%.2X/%.2X", Pos, m_Song->GetNumOrders() - 1);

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
// Function:	RenderFiles
// Description:	N/A
// ----------------------------------------------------------------
int AMoudlePlayerConsoleApp::RenderFiles(const FString& Directory, const LOptions& Options)
{
	const FPath OutputDirectory = FPath::ConstructDirectory(Directory);
	if (!OutputDirectory.CreateDirectoriesOnDisk())
	{
		FLog::Error("Failed to create directory '%s'", OutputDirectory.GetPtr());
		return 1;
	}

	const int SampleRate = m_CommandLine.HasSwitch(SWITCH_RATE) ? Options.m_SampleRate : AAMP_RENDER_SAMPLE_RATE_DEFAULT;
	const bool bMono = m_CommandLine.HasSwitch(SWITCH_MONO);
	const bool bInterpolation = m_CommandLine.HasSwitch(SWITCH_NO_INTERPOLATION) == false;
	const bool bOverwrite = m_CommandLine.HasSwitch(SWITCH_RENDER_OVERWRITE);
	const bool bStems = m_CommandLine.HasSwitch(SWITCH_RENDER_STEMS);
	const bool bSections = m_CommandLine.HasSwitch(SWITCH_RENDER_SECTIONS);

	// Copy the songs and decide the files before any job runs, so the names are unique and the skipped files print in playlist order
	FArray<FPath> Songs;
	for (int i = 0; i < m_Playlist.GetNum(); i++)
		Songs.PushBack(m_Playlist.GetSong(i));

	const FArray<FPath> OutputFilenames = ASongFileRenderer::MakeOutputFilenames(OutputDirectory, Songs, bStems);

	// The result lines are printed whole under the mutex, since the console color is global
	FMutex PrintMutex;
	const auto PrintResult = [this, &PrintMutex](const FAnsiColor Color, const char* pStatus, const FPath& Filename, const FString& Details)
	{
		F_CRITICAL_SECTION_SCOPE(PrintMutex);

		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("[");
		SetCursorColor(Color);
		FLog::Print("%s", pStatus);
		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("] %s%s\n", Filename.GetPtr(), Details.GetPtr());
	};

	FArray<int> Queue;
	int nSkipped = 0;
	for (int i = 0; i < Songs.GetNum(); i++)
	{
		if (!bOverwrite && ASongFileRenderer::IsRendered(OutputFilenames[i], bStems, bSections))
		{
			PrintResult(FAnsiColor::GRAY, "SKIP", Songs[i].GetFilename(), "");
			nSkipped++;
		}
		else
		{
			Queue.PushBack(i);
		}
	}

	std::atomic<int> nRendered = 0;
	std::atomic<int> nFailed = 0;

	// Start timer
	FTimer Timer;
	Timer.Start();

	{
		FThreadPool ThreadPool("Render WAV");

		// Each worker takes the next song until the queue is empty or the user requests break, a break does not stop the renders in progress
		const auto Worker = [&](FJobIndexer& Indexer)
		{
			ASongReaderUtil SongReaderUtil;

			while (!FSystem::IsBreakRequested() && Indexer.Next())
			{
				const int iSong = Queue[Indexer.GetIndex()];
				const FPath Filename = Songs[iSong].GetFilename();

				FUniquePtr<FModuleSong> Song;
				{
					FThreadLogger LoadLog(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING | FThreadLogger::SUPRESS_ERROR);
					FScopeLogger ScopeLogger(&LoadLog);
					FUniquePtr<FReader> Reader = SongReaderUtil.Open(Songs[iSong]);
					if (Reader != nullptr)
						Song = FModuleSong::Load(*Reader, m_ModulePreferences);
				}

				ASongFileRenderer Renderer(SampleRate, FWavSampleFormat::INT_16, bMono, bInterpolation, Options.m_bNormalize, Options.m_NormalizeLUFS, Options.m_LimiterCeilingDB);

				bool bRendered = false;
				if (Song != nullptr)
				{
					if (bSections)
						bRendered = Renderer.RenderSections(*Song, bStems, OutputFilenames[iSong]);
					else if (bStems)
						bRendered = Renderer.RenderStems(*Song, OutputFilenames[iSong]);
					else
						bRendered = Renderer.Render(*Song, OutputFilenames[iSong]);
				}

				const bool bSplit = Renderer.GetNumSections() > 1;
				if (bRendered && (bSplit || bStems))
				{
					// The results of the last render are only those of the last section or channel
					FString Details = bSplit ? FStringFormat(" (%d sections", Renderer.GetNumSections()) : FString(" (");
					if (bStems)
						Details += FStringFormat(bSplit ? ", %d channel%s" : "%d channel%s", Song->GetNumChannels(), Song->GetNumChannels() == 1 ? "" : "s");
					Details += ")";

					PrintResult(FAnsiColor::GREEN, " OK ", Filename, Details);
					nRendered++;
				}
				else if (bRendered)
				{
					const uint64 nSeconds = Renderer.GetNumFrames() / Renderer.GetSampleRate();

					PrintResult(FAnsiColor::GREEN, " OK ",
						Filename,
						FStringFormat(" (%d:%02d), Integrated %.1f LUFS, Peak %.1f dBFS",
						int(nSeconds / 60), int(nSeconds % 60), Renderer.GetIntegratedLUFS(), Renderer.GetPeakDB())
					);
					nRendered++;
				}
				else
				{
					PrintResult(FAnsiColor::RED, "FAIL", Filename, "");
					nFailed++;
				}
			}
		};

		ThreadPool.ParallelFor(Queue.GetNum(), Worker);
	}

	// Stop timer
	Timer.Stop();

	// Abort if user requested break
	if (FSystem::IsBreakRequested())
	{
		FLog::Print("Interrupted\n");
		return 1;
	}

	// Print summary
	FLog::Print("\n");
	FLog::Print("Render finished in %s:\n", FStringTools::FormatDurationAutomatic(Timer.GetElapsed()).GetPtr());
	FLog::Print("  %d rendered\n", nRendered.load());
	FLog::Print("  %d skipped\n", nSkipped);
	FLog::Print("  %d failed\n", nFailed.load());

	return nFailed.load() == 0 ? 0 : 1;
}

// ----------------------------------------------------------------
// Function:	FMain
// Description:	N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	static AMoudlePlayerConsoleApp ModulePlayer;
	return ModulePlayer.Main(nArgs, ppArgs);
}
