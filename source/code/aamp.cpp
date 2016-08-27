#include <cstdio>
#include <framework/base/log/threadlogger.h>
#include <framework/base/time/timer.h>
#include <framework/base/system/system.h>
#include <framework/base/stream/file.h>
#include <framework/base/stream/streamutil.h>
#include <framework/base/random/random.h>
#include <framework/base/container/path.h>
#include <framework/base/container/string.h>
#include <framework/base/container/uniquearray.h>
#include <framework/base/concurrency/thread.h>
#include <framework/app/commandline.h>
#include <framework/app/consoleapplication.h>
#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/voice.h>
#include <framework/audio/mod/mod.h>
#include <framework/audio/mod/mod_channel.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/input/inputdrv.h>
#include <framework/terminal/terminalutil.h>

F_CLASS_LINK(FAudioDriver_PortAudio);

#ifdef F_PLATFORM_WINDOWS
	F_CLASS_LINK(FInputDriver_WinConsole);
#else
	F_CLASS_LINK(FInputDriver_NixConsole);
#endif

#ifdef F_CPU_FEATURE_64BIT
#	define AAMP_ARCH "x86-64"
#else
#	define AAMP_ARCH "x86"
#endif

#define AAMP_VERSION "version 2.alpha, " AAMP_ARCH
#define AAMP_AUTHOR "Markus Buretorp (markus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

#ifdef F_PLATFORM_WINDOWS
const FString AAMP_FILE_STARRED = FStringTools::ExpandEnvironmentVariables("%USERPROFILE%/aamp-starred.m3u");
#else
const char * AAMP_FILE_STARRED = "~/aamp-starred.m3u";
#endif

#ifdef F_CONFIG_DEBUG
	const int LogSuppressFlags = 0;
#else
	const int LogSuppressFlags = FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING;
#endif

enum
{
	SWITCH_SHUFFLE,
	SWITCH_RECURSIVE,
	SWITCH_BACKWARD_JUMP,
	SWITCH_MONO,
	SWITCH_LATENCY,
	SWITCH_HEADROOM,
	SWITCH_LOAD_STARRED,
	SWITCH_LOAD_PLAYLIST,
	SWITCH_REGRESSION_TEST,
	SWITCH_LOAD_TEST,
};

const FCommandLine::LSwitchDeclaration g_aSwitchDecls[] =
{
	{ 's', "shuffle",			"Shuffle playlist", 0 },
	{ 'r', "recursive",			"Collect files recursively", 0 },
	{ 'j', "backward-jump",		"Allow backward jump (endless loop)", 0 },
	{ 0,   "mono",				"Force mono mixing", 0 },
	{ 0,   "latency",			"Audio latency hint in milliseconds", FCommandLine::SWITCHFLAG_REQUIRE_VALUE },
	{ 0,   "headroom",			"Mixing headroom in dB (default 9 dB)", 0 },
	{ 0,   "load-starred",		"Load starred songs", 0 },
	{ 0,   "load-playlist",		"Load songs from text file", 0 },
	{ 0,   "regression-test",	"", FCommandLine::SWITCHFLAG_HIDDEN },
	{ 0,   "load-test",			"", FCommandLine::SWITCHFLAG_HIDDEN },
};

const FCommandLine::LDeclaration g_CommandLineDecl =
{
	nullptr, 0,
	g_aSwitchDecls, F_STATICARRAYLENGTH(g_aSwitchDecls)
};

inline void print(const char Char) { fputc(Char, stdout); }
inline void print(const char* pString) { fputs(pString, stdout); }

// ----------------------------------------------------------------
// Function:	IsSupportedFile
// Description: N/A
// ----------------------------------------------------------------
static bool IsSupportedFile(const FPath& Path)
{
	const FString FileExt = Path.GetFileExtension().GetLowerCase();
	return FileExt == "xm" || FileExt == "s3m" || FileExt == "mtm" || FileExt == "mod";
}

// ----------------------------------------------------------------
// Function:	TruncateFilename
// Description: N/A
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
// Class:		AModuleCollectWalker
// Description: N/A
// ----------------------------------------------------------------
class AModuleCollectWalker : public FFileCollectWalker
{
public:
	AModuleCollectWalker() : FFileCollectWalker(true, 512) { }

	void OnWalkFile(const FPath& ParentDirectory, const FPath& Name) override
	{
		if (IsSupportedFile(Name))
			FFileCollectWalker::OnWalkFile(ParentDirectory, Name);
	}
};

// ----------------------------------------------------------------
// Class:		APlaylist
// Description: N/A
// ----------------------------------------------------------------
class APlaylist
{
public:
	enum LStatus
	{
		STATUS_NOT_LOADED,
		STATUS_LOAD_OK,
		STATUS_LOAD_WITH_WARNINGS,
		STATUS_LOAD_FAILED
	};

	APlaylist() : m_iPlayingSong(-1), m_iSelectedOrder(-1) { }

	void Load(const char* pFilter, bool bRecursive);
	void Load(const FString& PlaylistFilename);
	void Load(const FPath* pSongs, int nSongs);
	void Filter(const FString& Filter);
	void Shuffle();
	void FinishLoad(const FPath& WorkingDirectory);

	void SetStatus(int iOrder, LStatus Status) { m_SongStatus[m_FilteredOrder[iOrder]] = Status; }
	bool SetNextPlaying();
	bool SetPlaying(int iOrder);
	void SetSelected(int iOrder);
	int GetPlaying() const { return m_FilteredOrder.Find(m_iPlayingSong); }
	int GetSelected() const { return m_iSelectedOrder; }

	int GetNum() const { return m_FilteredOrder.GetNum(); }
	const FPath& GetSong(int iSong) const { return m_Songs[m_FilteredOrder[iSong]]; }

	bool IsEmpty() const { return m_FilteredOrder.IsEmpty(); }
	LStatus GetStatus(int iSong) const { return m_SongStatus[m_FilteredOrder[iSong]]; }

private:
	FArray<FPath> m_Songs;
	FArray<LStatus> m_SongStatus;
	FArray<int> m_Order;
	FArray<int> m_FilteredOrder;

	int m_iPlayingSong;
	int m_iSelectedOrder;
};

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Load(const char* pFilter, bool bRecursive)
{
	AModuleCollectWalker ModuleCollector;
	FFileSystem::Walk(FPath::FilenameConstruct(pFilter), bRecursive, &ModuleCollector);
	Load(ModuleCollector.GetPtr(), ModuleCollector.GetNum());
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Load(const FString& PlaylistFilename)
{
	FBlockFileReader File(PlaylistFilename);
	if (File.IsReady())
	{
		FString Line;
		FArray<FPath> Songs;
		Songs.Reserve(1024);

		while (!File.IsEOF())
		{
			FStreamUtil::ReadLine(File, Line);
			Line.RemoveAll('"');

			const FPath Song = FPath::FilenameConstruct(Line);
			if (IsSupportedFile(Song))
				Songs.PushBack(Song);
		}

		Load(Songs.GetPtr(), Songs.GetNum());
	}
}

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Load(const FPath* pSongs, int nSongs)
{
	const int nSongsBefore = m_Songs.GetNum();
	const int nSongsAfter = nSongsBefore + nSongs;

	m_Order.Reserve(nSongsAfter);
	m_Songs.Reserve(nSongsAfter);
	m_SongStatus.SetNum(nSongsAfter, STATUS_NOT_LOADED);

	for (int i = 0; i < nSongs; i++)
	{
		m_Order.PushBack(m_Order.GetNum());
		m_Songs.PushBack(pSongs[i]);
	}

	Filter("");
}

// ----------------------------------------------------------------
// Function:	FinishLoad
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::FinishLoad(const FPath& WorkingDirectory)
{
	for (FPath& rSong : m_Songs)
	{
		// Make path absolute
		if (rSong.IsRelative())
		{
			rSong = WorkingDirectory + rSong;
			rSong.CleanUp();
		}

		// Store every filename in lower case on Windows
#ifdef F_PLATFORM_WINDOWS
		rSong.MakeLowerCase();
#endif
	}
}

// ----------------------------------------------------------------
// Function:	Filter
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Filter(const FString& Filter)
{
	const int iSelectedSong = m_FilteredOrder.IsValidIndex(m_iSelectedOrder) ? m_FilteredOrder[m_iSelectedOrder] : -1;

	FArray<FString> Keywords;
	Filter.Split(Keywords);

	m_FilteredOrder.Clear();
	m_FilteredOrder.Reserve(m_Order.GetNum());

	for (const int iSong : m_Order)
	{
		const FString Filename = FPath::FilenameConstruct(m_Songs[iSong]).GetFilename();
		bool bMatch = true;

		for (const FString& Keyword : Keywords)
		{
			if (Filename.FindNoCase(Keyword) == F_STRING_INVALID_POSITION)
			{
				bMatch = false;
				break;
			}
		}

		if (bMatch)
			m_FilteredOrder.PushBack(iSong);
	}

	if (m_FilteredOrder.Find(iSelectedSong) == -1)
		m_iSelectedOrder = 0;
}

// ----------------------------------------------------------------
// Function:	Shuffle
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::Shuffle()
{
	FArray<int> NewOrderTable;
	NewOrderTable.Reserve(m_Order.GetNum());

	while (m_Order.GetNum() > 0)
	{
		const int iRandom = FRandom::ms_Global.RandomUInt32(m_Order.GetNum() - 1);

		NewOrderTable.PushBack(m_Order[iRandom]);
		m_Order.RemoveAtSwap(iRandom);
	}

	m_Order = NewOrderTable;

	Filter("");
}

// ----------------------------------------------------------------
// Function:	SetNextPlaying
// Description: N/A
// ----------------------------------------------------------------
bool APlaylist::SetNextPlaying()
{
	if (m_Songs.IsValidIndex(m_iPlayingSong))
	{
		const int iPlayingOrder = m_FilteredOrder.Find(m_iPlayingSong) + 1;
		if (!m_FilteredOrder.IsValidIndex(iPlayingOrder))
			return false;

		m_iPlayingSong = m_FilteredOrder[iPlayingOrder];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetPlaying
// Description: N/A
// ----------------------------------------------------------------
bool APlaylist::SetPlaying(int iOrder)
{
	if (m_FilteredOrder.IsValidIndex(iOrder))
	{
		m_iPlayingSong = m_FilteredOrder[iOrder];
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetSelected
// Description: N/A
// ----------------------------------------------------------------
void APlaylist::SetSelected(int iOrder)
{
	m_iSelectedOrder = FClamp(iOrder, 0, m_FilteredOrder.GetNum() - 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		AMoudlePlayer
// Description: N/A
// ----------------------------------------------------------------
class AMoudlePlayer : public FConsoleApplication
{
public:
	virtual bool Initialize(int nArgs, const char** ppArgs) override;
	virtual void Finalize() override;
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) override;

	bool PlaySong();
	bool PlayFirstSong();
	bool PlayNextSong();

	void PrintHeading(bool bEndScreen, bool bClearScreen);
	void PrintPlaylist();
	void PrintPlayback();

	void RunRegressionTests();
	void RunLoadTests();

private:
	void ReadStarredSongs();
	void WriteStarredSongs();

	static void RenderingThreadMain(FThread*, void*);

	FCommandLine m_CommandLine;
	FPath m_WorkingDirectory;
	APlaylist m_Playlist;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FUniquePtr<FModuleAudioPlayer> m_Player;
	FModuleSong m_Song;
	FModuleInfo m_Info;
	FString m_FindFilter;
	FUniqueArray<FPath> m_StarredSongs;

	FThread m_RenderingThread;
	FMutex m_RenderingMutex;

	int8 m_LastPrintedPan[32];
	int8 m_LastPrintedVolume[32];

	bool m_bRenderPlaybackFrame;
	bool m_bBackwardJump;
	bool m_bFinding;
};

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool AMoudlePlayer::Initialize(int nArgs, const char** ppArgs)
{
	const bool bParseSuccessful = m_CommandLine.Parse(nArgs, ppArgs, g_CommandLineDecl);
	const bool bLoadStarred = m_CommandLine.GetSwitch(SWITCH_LOAD_STARRED);
	const bool bLoadPlaylist = m_CommandLine.GetSwitch(SWITCH_LOAD_PLAYLIST);

	FArray<FStaticString> Arguments;
	m_CommandLine.GetExecutableArguments(Arguments);

	if (!bParseSuccessful ||
		bLoadStarred && bLoadPlaylist ||
		Arguments.GetNum() < 1 && !bLoadStarred ||
		Arguments.GetNum() != 0 && bLoadStarred ||
		Arguments.GetNum() != 1 && bLoadPlaylist)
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

		return false;
	}

	const FPath& WorkingDirectory = FPath::DirectoryConstruct(FFileSystem::DirectoryGetCurrent());

	FThreadLogger LogSupress(LogSuppressFlags);
	FScopeLog LogSupressScope(&LogSupress);

	PrintHeading(true, false);
	printf("\nLoading...");

	// Initialize
	m_bFinding = false;
	m_bBackwardJump = m_CommandLine.GetSwitch(SWITCH_BACKWARD_JUMP);

	// Read starred songs
	ReadStarredSongs();

	if (bLoadStarred)
	{
		// Load playlist with starred songs
		m_Playlist.Load(m_StarredSongs.GetPtr(), m_StarredSongs.GetNum());
	}
	else if (bLoadPlaylist)
	{
		// Load playlist from text file
		m_Playlist.Load(Arguments[0]);
		m_Playlist.FinishLoad(WorkingDirectory);
	}
	else
	{
		// Load playlist using all file filters
		for (int i = 0; i < Arguments.GetNum(); i++)
			m_Playlist.Load(Arguments[i].GetPtr(), m_CommandLine.GetSwitch(SWITCH_RECURSIVE));

		m_Playlist.FinishLoad(WorkingDirectory);
	}

	// Exit if there are not files to play
	if (m_Playlist.IsEmpty())
	{
		print("\rNo files in playlist, exiting\n");
		return false;
	}

	// Shuffle
	if (m_CommandLine.GetSwitch(SWITCH_SHUFFLE))
		m_Playlist.Shuffle();

	// Check if we should run some tests
	if (m_CommandLine.GetSwitch(SWITCH_REGRESSION_TEST))
	{
		RunRegressionTests();
		return false;
	}

	if (m_CommandLine.GetSwitch(SWITCH_LOAD_TEST))
	{
		RunLoadTests();
		return false;
	}

	// Create audio device
	FString SuggestedLatency = "0";
	m_CommandLine.GetSwitch(SWITCH_LATENCY, &SuggestedLatency);
	m_AudioDriver = FClassFactory::Create("PortAudioDrv");
	if (!m_AudioDriver || !m_AudioDriver->Install(FAudioFormat::STEREO, SuggestedLatency.ParseInt32()))
	{
		print("\rFailed to initialize audio device, exiting\n");
		return false;
	}

	// Set mixing headroom
	{
		fp32 Headroom = 9.0f;
		FString HeadroomStr;
		if (m_CommandLine.GetSwitch(SWITCH_HEADROOM, &HeadroomStr))
			Headroom = HeadroomStr.ParseFloat();

		m_AudioDriver->GetMixer().GetMasterSubmixVoice().SetGain(-Headroom);
	}

	// Create player
	uint PlayerFlags = 0;
	if (m_CommandLine.GetSwitch(SWITCH_MONO))
		PlayerFlags |= FModuleAudioPlayer::FLAG_MONO;

	m_Player.Reset(new FModuleAudioPlayer(m_AudioDriver, PlayerFlags));

	// Play first song
	PlayFirstSong();

	// Create rendering thread
	m_RenderingThread.Create("RenderingThread", RenderingThreadMain, this);

	return true;
}

// ----------------------------------------------------------------
// Function:	Finalize
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::Finalize()
{
	// Wait for rendering thread to exit
	m_RenderingThread.Wait();

	// Destroy player
	m_Player.Reset();
	// Destroy audio driver
	m_AudioDriver.Reset();

	PrintHeading(true, true);

	FTerminalUtil::Reset();
}

// ----------------------------------------------------------------
// Function:	HandleInputEvent
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::OnInputEvent(const FInputState& State, const FInputEvent& Event)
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
			if (m_AudioDriver->IsStopped())
				m_AudioDriver->Start();
			else
				m_AudioDriver->Stop();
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
			if (iPlaying < m_Playlist.GetNum())
			{
				const FPath& Song = m_Playlist.GetSong(iPlaying);
				if (m_StarredSongs.Exists(Song))
					m_StarredSongs.Remove(Song);
				else
					m_StarredSongs.Insert(Song);

				WriteStarredSongs();
				PrintPlaylist();
			}
		}
		else if (Char == 'q')
		{
			GetSystem().BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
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
			FTerminalUtil::SetCursorPosition(0, 0);
			printf("%80s", "");
			FTerminalUtil::SetCursorPosition(0, 1);
			printf("%80s", "");

			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
			FTerminalUtil::SetCursorPosition(0, 0);
			print("Type to find song in playlist. [ENTER] Play, [ESC] Abort");
			FTerminalUtil::SetCursorPosition(0, 1);
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
			print("> ");

			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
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
// Function:	ReadStarredSongs
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::ReadStarredSongs()
{
	FBlockFileReader File(AAMP_FILE_STARRED);
	if (File.IsReady())
	{
		FString Line;
		while (!File.IsEOF())
		{
			FStreamUtil::ReadLine(File, Line);
			m_StarredSongs.Insert(FPath::FilenameConstruct(Line));
		}
	}
}

// ----------------------------------------------------------------
// Function:	WriteStarredSongs
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::WriteStarredSongs()
{
	if (m_StarredSongs.IsNonEmpty())
	{
		FBlockFileWriter File(AAMP_FILE_STARRED);
		if (File.IsReady())
		{
			for (const auto& Song : m_StarredSongs)
				FStreamUtil::WriteLine(File, Song);
		}
	}
	else
		FFileSystem::FileDelete(AAMP_FILE_STARRED);
}

// ----------------------------------------------------------------
// Function:	RenderingThreadMain
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::RenderingThreadMain(FThread*, void* pData)
{
	AMoudlePlayer* pModulePlayer = (AMoudlePlayer*)pData;

	while (!pModulePlayer->IsTerminating())
	{
		// Sleep some
		FSystem::ThreadSleep(66.0f / 1000.0f);

		pModulePlayer->PrintPlayback();

		// Auto play next song
		{
			F_CRITICAL_SECTION_SCOPE(pModulePlayer->m_RenderingMutex);

			if (!pModulePlayer->m_Player->IsPlaying())
			{
				const bool bPlayNext = pModulePlayer->PlayNextSong();
				if (!bPlayNext)
					pModulePlayer->GetSystem().BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	PlaySong
// Description: N/A
// ----------------------------------------------------------------
bool AMoudlePlayer::PlaySong()
{
	FThreadLogger ThreadLogger(LogSuppressFlags);
	FScopeLog ScopeThreadLogger(&ThreadLogger);

	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	const int iPlayingOrder = m_Playlist.GetPlaying();

	if (m_Playlist.GetStatus(iPlayingOrder) == APlaylist::STATUS_LOAD_FAILED)
		return false;

	m_Player->Stop();

	FBlockFileReader Reader(m_Playlist.GetSong(iPlayingOrder));

	// Try load
	if (m_Song.Load(Reader, &m_Info))
	{
		m_Playlist.SetSelected(iPlayingOrder);

		// Clear cached volumes
		FMemory::Fill(m_LastPrintedPan, sizeof(m_LastPrintedPan), 255);
		FMemory::Fill(m_LastPrintedVolume, sizeof(m_LastPrintedVolume), 255);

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
		m_Player->Play(&m_Song, m_bBackwardJump ? 0 : F_MOD_FLOWFLAG_NOJUMPBACK, m_AudioDriver->GetMixer().GetMasterSubmixVoice());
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
// Description: N/A
// ----------------------------------------------------------------
bool AMoudlePlayer::PlayFirstSong()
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
// Description: N/A
// ----------------------------------------------------------------
bool AMoudlePlayer::PlayNextSong()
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
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PrintHeading(bool bEndScreen, bool bClearScreen)
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	if (bClearScreen)
	{
		FTerminalUtil::Clear();
		FTerminalUtil::HideCursor();
	}

	FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);

	if (bEndScreen)
	{
		printf("aamp (An Accurate Module Player), %s\n", AAMP_VERSION);
		printf("built %s by %s\n", AAMP_DATE, AAMP_AUTHOR);
	}
	else
	{
		FTerminalUtil::SetCursorPosition(0, 0);
		printf("aamp, %s, by %s\n", AAMP_VERSION, AAMP_AUTHOR);
		print("[UP/DOWN] Select, [ENTER] Play, [f] Find, [s] Shuffle, [*] Star, [q] Quit\n");
	}
}

// ----------------------------------------------------------------
// Function:	PrintPlaylist
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PrintPlaylist()
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	const int nMaxVisibleSongs = 18;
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

	int Row = RowStart;

	FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
	FTerminalUtil::SetCursorPosition(Column, Row++);
	printf("Playlist (%i)    ", nSongs);

	for (int iOrder = iFirst; iOrder < iLast; iOrder++)
	{
		const FPath& Song = m_Playlist.GetSong(iOrder);

		// Clear
		FTerminalUtil::SetCursorPosition(Column, Row);
		print("                    ");
		FTerminalUtil::SetCursorPosition(Column, Row);

		// Print number
		if (iOrder == iPlayingOrder || iOrder == iSelectedOrder)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DYELLOW);

		printf("%i", iOrder + 1);

		// Starred
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_CYAN);
		print(m_StarredSongs.Exists(Song) ? "*" : " ");

		// Print song name
		if (iOrder == iPlayingOrder)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		else if (m_Playlist.GetStatus(iOrder) == APlaylist::STATUS_LOAD_FAILED)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
		else if (m_Playlist.GetStatus(iOrder) == APlaylist::STATUS_LOAD_WITH_WARNINGS)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DGREEN);
		else if (m_Playlist.GetStatus(iOrder) == APlaylist::STATUS_LOAD_OK)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);

		if (iOrder == iFirst && iFirst > 0 || iOrder == iLast - 1 && iLast < nSongs)
		{
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
			print("<more>");
		}
		else
		{
			const int MaxFilenameLength = 18 - FMath::Log10(iOrder + 1);
			FString Filename = FPath::FilenameConstruct(Song).GetFilename();
			TruncateFilename(Filename, MaxFilenameLength);
			print(Filename.GetPtr());
		}

		Row++;
	}

	// Clear remaining rows
	while (Row < RowEnd)
	{
		FTerminalUtil::SetCursorPosition(Column, Row++);
		print("                    ");
	}
}

// ----------------------------------------------------------------
// Function:	PrintPlayback
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PrintPlayback()
{
	F_CRITICAL_SECTION_SCOPE(m_RenderingMutex);

	if (!m_Player->IsPlaying())
		return;

	const int nVolumeScales = 11;
	const int nPanScales = 12;
	const int nFracValues = 3;

	const FTerminalUtil::LColor FractionToColor[nFracValues] = { FTerminalUtil::COLOR_WHITE, FTerminalUtil::COLOR_DWHITE, FTerminalUtil::COLOR_GRAY };

#ifdef F_PLATFORM_WINDOWS
	const uint8 FractionToChar[nFracValues] = { 0xB1, 0xB1, 0xB1 }; // Extended ASCII
#else
	const uint8 FractionToChar[nFracValues] = { '+', '+', '+' }; // Normal ASCII
#endif

	// Render max 32 channels
	const int nChannels = FMin(32, m_Song.GetNumChannels());

	if (m_bRenderPlaybackFrame)
	{
		const int iPlaying = m_Playlist.GetPlaying();
		const FString& PlayingSongPath = m_Playlist.GetSong(iPlaying);
		FString PlayingSongFilename = FPath::FilenameConstruct(PlayingSongPath).GetFilename();
		TruncateFilename(PlayingSongFilename, 60);

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
		FTerminalUtil::SetCursorPosition(0, 3);
		print("Filename");
		FTerminalUtil::SetCursorPosition(0, 4);
		print("Name");

		FTerminalUtil::SetCursorPosition(38, 4);
		print("Tracker");

		FTerminalUtil::SetCursorPosition(0, 5);
		print("Row     Pos       Pattern    Speed    Tempo    ");

		for (int i = (nChannels+15)/16; i--;)
		{
			FTerminalUtil::SetCursorPosition(i*30, 7);
			print("Ch    Volume       Panning");
		}

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FTerminalUtil::SetCursorPosition(9, 3);
		print(PlayingSongFilename.GetPtr());

		FTerminalUtil::SetCursorPosition(5, 4);
		print(m_Info.m_Name.GetPtr());

		FTerminalUtil::SetCursorPosition(46, 4);
		print(m_Info.m_TrackerName.GetPtr());

		m_bRenderPlaybackFrame = false;
	}

	// Flow statistics
	{
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);

		const FModuleFlowState& FlowState = m_Player->GetFlow();
		const int Row = FlowState.GetPlayingRow();
		const int Pos = FlowState.GetOrder();
		const int Speed = FlowState.GetSpeed();
		const int Tempo = FlowState.GetTempo();
		const int Pattern = FlowState.GetPattern();

		FTerminalUtil::SetCursorPosition(4, 5);
		printf("%.3X", Row);

		FTerminalUtil::SetCursorPosition(12, 5);
		printf("%.2X/%.2X", Pos, m_Song.GetNumOrders());

		FTerminalUtil::SetCursorPosition(26, 5);
		printf("%.2X", Pattern);

		FTerminalUtil::SetCursorPosition(35, 5);
		printf("%.2X", Speed);

		FTerminalUtil::SetCursorPosition(44, 5);
		printf("%d ", Tempo);

#ifdef F_ENABLE_PROFILE
		const auto CounterFrequency = FSystem::GetPerformanceFrequency();
		const auto ProfileCounter = m_AudioDriver->GetMixer().GetProfileCounter();
		FTerminalUtil::SetCursorPosition(38, 3);
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
		print("Profile ");
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		printf("%ius    ", int(1000000 * ProfileCounter / CounterFrequency));
#endif
	}

	const int StartingRow = 8;

	for (int iChannel = 0; iChannel < nChannels; iChannel++)
	{
		// Voice pan and volume from 0 to 128
		int VoicePan128;
		int VoiceVolume128;

		// Lock player to get voice info
		m_Player->Lock();
		{
			if (!m_Player->IsPlaying())
			{
				// Song stopped playing during this rendering loop, abort
				m_Player->Unlock();
				return;
			}

			// Voice pan and volume from 0 to 128
			const auto ChannelInfo = m_Player->GetChannelInfo(iChannel);
			VoicePan128 = ChannelInfo.m_Panning + 64;
			VoiceVolume128 = ChannelInfo.m_pVoice != nullptr ? (ChannelInfo.m_Volume >> 5) : 0;
		}
		m_Player->Unlock();

		// Calculate panning and fraction
		const int VoicePanScaled = VoicePan128 * nPanScales + nPanScales/2;
		const int VoicePanFrac = (VoicePanScaled & 127) * nFracValues >> 7;
		const int VoicePan = VoicePanScaled >> 7;

		// Calculate volume and fraction
		const int VoiceVolumeScaled = VoiceVolume128 * nVolumeScales + nVolumeScales/2;
		const int VoiceVolumeFrac = (VoiceVolumeScaled & 127) * nFracValues >> 7;
		const int VoiceVolume = VoiceVolumeScaled >> 7;

		// Compute the "printed" value so we can see if it's changed from the last frame
		const int PrintedVoicePan = VoicePan*nFracValues + VoicePanFrac;
		const int PrintedVoiceVolume = VoiceVolume*nFracValues + VoiceVolumeFrac;

		const int StartingColumn = iChannel < 16 ? 0 : 30;
		const int Row = StartingRow + (iChannel & 0xF);

		// Channel and volume
		if (m_LastPrintedVolume[iChannel] != PrintedVoiceVolume)
		{
			int Column = StartingColumn;

			FTerminalUtil::SetCursorPosition(Column, Row);

			if (VoiceVolume128 > 0)
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
			else
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_DYELLOW);
			printf("%.02i ", iChannel + 1);

			Column += 3;

			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
			print("------------");

			FTerminalUtil::SetCursorPosition(Column + VoiceVolume, Row);
			FTerminalUtil::SetColor(FractionToColor[VoiceVolumeFrac]);
			print(FractionToChar[VoiceVolumeFrac]);

			if (VoiceVolumeFrac > 0)
			{
				FTerminalUtil::SetColor(FractionToColor[nFracValues - VoiceVolumeFrac]);
				print(FractionToChar[nFracValues - VoiceVolumeFrac]);
			}

			m_LastPrintedVolume[iChannel] = PrintedVoiceVolume;
		}

		// Panning
		if (m_LastPrintedPan[iChannel] != PrintedVoicePan)
		{
			const int Column = StartingColumn + 13 + 3;

			FTerminalUtil::SetCursorPosition(Column, Row);
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
			print("-------------");

			FTerminalUtil::SetCursorPosition(Column + VoicePan, Row);
			FTerminalUtil::SetColor(FractionToColor[VoicePanFrac]);

			print(FractionToChar[VoicePanFrac]);
			if (VoicePanFrac > 0)
			{
				FTerminalUtil::SetColor(FractionToColor[nFracValues - VoicePanFrac]);
				print(FractionToChar[nFracValues - VoicePanFrac]);
			}

			m_LastPrintedPan[iChannel] = PrintedVoicePan;
		}
	}

	FTerminalUtil::Flush();
}

// ----------------------------------------------------------------
// Function:	RunRegressionTests
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::RunRegressionTests()
{
	struct LTestChannel
	{
		LTestChannel() : m_bPlaying(false), m_bCanResume(false), m_Rate(-1), m_Volume(-1), m_Panning(-1), m_iInstrument(-1), m_iSample(-1), m_Tick(-1) { }

		bool m_bPlaying;
		bool m_bCanResume;
		int m_Rate;
		int m_Volume;
		int m_Panning;
		int m_iInstrument;
		int m_iSample;
		int m_Tick;
	};

	FModuleInfo Info;
	FModuleFrame Frame;
	FModuleReplayer Replayer;
	FArrayPOD<LTestChannel> Channels;
	FString Log;
	int nFailed = 0;

	FTerminalUtil::Clear();

	for (int i = 0; i < m_Playlist.GetNum(); i++)
	{
		const FPath& Filename = m_Playlist.GetSong(i);
		FString LogFilename = Filename;
		LogFilename += ".log";

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FLog::Print("[");

		bool bSongLoaded;
		FModuleSong Song;
		FThreadLogger LoadLog(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING | FThreadLogger::SUPRESS_ERROR);
		{
			FScopeLog ScopeLog(&LoadLog);
			FBlockFileReader File(Filename);
			bSongLoaded = Song.Load(File, &Info);
		}

		if (bSongLoaded)
		{
			Channels.Clear();
			Channels.SetNum(Song.GetNumChannels());

			Log.Clear();
			Replayer.Load(&Song, F_MOD_FLOWFLAG_NOJUMPBACK);

			const FModuleFlowState& FlowState = Frame.m_FlowState;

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
						Channels[Event.m_iChannel].m_Volume = Event.m_Parameter0 >> 5;
						break;
					case FModuleEvent::PANNING:
						Channels[Event.m_iChannel].m_Panning = Event.m_Parameter0;
						break;
					default:
						F_BREAKPOINT;
					}
				}

				Log += FStringFormat("ROW:%.2X ORD:%.2X PAT:%.2X SPD:%.2i BPM:%.3i", FlowState.GetPlayingRow(), FlowState.GetOrder(), FlowState.GetPattern(), FlowState.GetSpeed(), FlowState.GetTempo());

				for (int iChannel = 0; iChannel < Channels.GetNum(); iChannel++)
				{
					LTestChannel& rChannel = Channels[iChannel];

					if (rChannel.m_bPlaying)
					{
						Log += FStringFormat(" | CH:%.2i I:%i S:%i V:%.2X P:%.2X R:%i T:%i",
							iChannel,
							rChannel.m_iInstrument,
							rChannel.m_iSample,
							rChannel.m_Volume,
							rChannel.m_Panning,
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

		if (!FFileSystem::FileExist(LogFilename) || FFileSystem::FileTimestamp(Filename) > FFileSystem::FileTimestamp(LogFilename))
		{
			// Generate new log file
			FBlockFileWriter LogFile(LogFilename);
			LogFile.Write(Log.GetPtr(), Log.GetLength());

			FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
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
				FFileSystem::FileDelete(FailLogFilename);

				FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
				FLog::Print("PASS");
			}
			else
			{
				FBlockFileWriter LogFile(FailLogFilename);
				LogFile.Write(Log.GetPtr(), Log.GetLength());

				FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
				FLog::Print("FAIL");
				nFailed++;
			}
		}

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FLog::Print("] %s (%s)\n", Filename.GetFilename().GetPtr(), Info.m_Name.GetPtr());
	}

	if (nFailed > 0)
	{
		FLog::Print("\n%i tests failed!\n", nFailed);
		F_BREAKPOINT;
	}
}

// ----------------------------------------------------------------
// Function:	RunLoadTests
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::RunLoadTests()
{
	FBlockFileWriter LogFile("load_test.log");
	FScopeLogTimer Timer(nullptr, "Finished in %s\n");

	FModuleInfo Info;
	FModuleSong Song;

	int LastProgress = -1;

	for (int i = 0; i < m_Playlist.GetNum(); i++)
	{
		const FPath& Filename = m_Playlist.GetSong(i);

		bool bSongLoaded;
		FThreadLogger LoadLog(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING | FThreadLogger::SUPRESS_ERROR);
		{
			FScopeLog ScopeLog(&LoadLog);
			FBlockFileReader File(Filename);
			bSongLoaded = Song.Load(File, &Info);
		}

		if (bSongLoaded)
		{
			// Dig out used effects
			FUniqueArray<uint8> UsedEffects;
			const int nPatterns = Song.GetNumPatterns();
			for (int i = 0; i < nPatterns; i++)
			{
				const FModulePattern& Pattern = Song.GetPattern(i);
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
			FStreamUtil::WriteLine(LogFile, FStringFormat("[LOAD FAILED] %s", Filename.GetPtr()));

		// Print load warnings
		FStreamUtil::WriteLine(LogFile, LoadLog.GetLog());

		// Print progress
		const int Progress = 100 * i / (m_Playlist.GetNum() - 1);
		if (Progress != LastProgress)
		{
			printf("\rRunning load test: %i%%", Progress);
			LastProgress = Progress;
		}
	}
}

// ----------------------------------------------------------------
// Function:	FMain
// Description: N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	static AMoudlePlayer ModulePlayer;
	return ModulePlayer.Main(nArgs, ppArgs);
}
