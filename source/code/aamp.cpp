#include <cstdio>
#include <framework/base/log/threadlogger.h>
#include <framework/base/stream/file.h>
#include <framework/base/stream/streamutil.h>
#include <framework/base/system/system.h>
#include <framework/base/random/random.h>
#include <framework/base/container/path.h>
#include <framework/base/container/string.h>
#include <framework/base/container/uniquearray.h>
#include <framework/base/concurrency/thread.h>
#include <framework/app/commandline.h>
#include <framework/input/inputdrv.h>
#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/mod/mod.h>
#include <framework/audio/mod/mod_track.h>
#include <framework/audio/mod/mod_replayer.h>
#include <framework/terminal/terminalutil.h>
#include <framework/app/consoleapplication.h>

F_CLASS_LINK(FAudioDriver_Stub);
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

#define AAMP_VERSION "version 1.1.1, " AAMP_ARCH
#define AAMP_AUTHOR "Markus Buretorp (markus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

#ifdef F_PLATFORM_WINDOWS
const FString AAMP_FILE_STARRED = FStringTools::ExpandEnvironmentVariables("%USERPROFILE%/aamp-starred.m3u");
#else
const char * AAMP_FILE_STARRED = "~/aamp-starred.m3u";
#endif

enum
{
	SWITCH_LATENCY,
	SWITCH_SHUFFLE,
	SWITCH_RECURSIVE,
	SWITCH_BACKWARD_JUMP,
	SWITCH_LOAD_STARRED,
	SWITCH_LOAD_PLAYLIST,
	SWITCH_TEST_MODE,
};

const FCommandLine::LSwitchDeclaration g_aSwitchDecls[] =
{
	{ 'l', "latency",		"Audio latency hint in milliseconds", FCommandLine::SWITCHFLAG_REQUIRE_VALUE },
	{ 's', "shuffle",		"Shuffle playlist", 0 },
	{ 'r', "recursive",		"Collect files recursively", 0 },
	{ 'j', "backward-jump",	"Allow backward jump (endless loop)", 0 },
	{ 0,   "load-starred",	"Load starred songs", 0 },
	{ 0,   "load-playlist",	"Load songs from text file", 0 },
	{ 0,   "test-mode",		"", FCommandLine::SWITCHFLAG_HIDDEN },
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
	enum
	{
		STATUS_OK = 1,
		STATUS_BROKEN = 2,
	};

public:
	APlaylist() : m_iPlayingSong(-1), m_iSelectedOrder(-1) { }

	void Load(const char* pFilter, bool bRecursive);
	void Load(const FString& PlaylistFilename);
	void Load(const FPath* pSongs, int nSongs);
	void Filter(const FString& Filter);
	void Shuffle();
	void FinishLoad(const FPath& WorkingDirectory);

	void MarkAsOK(int iOrder) { m_SongStatus[m_FilteredOrder[iOrder]] = STATUS_OK; }
	void MarkAsBroken(int iOrder) { m_SongStatus[m_FilteredOrder[iOrder]] = STATUS_BROKEN; }

	bool SetNextPlaying();
	bool SetPlaying(int iOrder);
	void SetSelected(int iOrder);
	int GetPlaying() const { return m_FilteredOrder.Find(m_iPlayingSong); }
	int GetSelected() const { return m_iSelectedOrder; }

	int GetNum() const { return m_FilteredOrder.GetNum(); }
	const FPath& GetSong(int iSong) const { return m_Songs[m_FilteredOrder[iSong]]; }

	bool IsEmpty() const { return m_FilteredOrder.IsEmpty(); }
	bool IsMarkedAsOK(int iSong) const { return m_SongStatus[m_FilteredOrder[iSong]] == STATUS_OK; }
	bool IsMarkedAsBroken(int iSong) const { return m_SongStatus[m_FilteredOrder[iSong]] == STATUS_BROKEN; }

private:
	FArray<FPath> m_Songs;
	FArray<uint8> m_SongStatus;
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
	m_SongStatus.SetNum(nSongsAfter, 0);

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
		int iPlayingOrder = m_FilteredOrder.Find(m_iPlayingSong);
		iPlayingOrder = FMin(iPlayingOrder + 1, m_FilteredOrder.GetNum() - 1);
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

	void RunTestMode();

private:
	void ReadStarredSongs();
	void WriteStarredSongs();

	static void RenderingThreadMain(FThread*, void*);

	FCommandLine m_CommandLine;
	FPath m_WorkingDirectory;
	APlaylist m_Playlist;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FUniquePtr<FMODReplayer> m_Replayer;
	FMODSong m_Song;
	FMODInfo m_Info;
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

	FThreadLogger LogSupress(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING);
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

	if (m_CommandLine.GetSwitch(SWITCH_TEST_MODE))
	{
		RunTestMode();
		return false;
	}

	// Create audio device
	FString SuggestedLatency = "0";
	m_CommandLine.GetSwitch(SWITCH_LATENCY, &SuggestedLatency);
	m_AudioDriver = FClassFactory::Create("PortAudioDrv");
	if (!m_AudioDriver || !m_AudioDriver->Install(F_AUDIO_FMT_STEREO, SuggestedLatency.ParseInt32()))
	{
		print("\rFailed to initialize audio device, exiting\n");
		return false;
	}

	m_Replayer.Reset(new FMODReplayer(m_AudioDriver));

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
	m_Replayer.Reset();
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
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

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
		else if (ScanCode == F_INPUT_KEY_BACKSPACE)
		{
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
			F_CRITICAL_SECTION_SCOPE(FMutex, pModulePlayer->m_RenderingMutex);

			if (!pModulePlayer->m_Replayer->IsPlaying())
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
	FThreadLogger LogSupress(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING);
	FScopeLog LogSupressScope(&LogSupress);

	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	const int iPlayingOrder = m_Playlist.GetPlaying();

	if (m_Playlist.IsMarkedAsBroken(iPlayingOrder))
		return false;

	m_Replayer->PlaybackStop();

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

		// And play
		m_Playlist.MarkAsOK(iPlayingOrder);
		m_Replayer->PlaybackStart(&m_Song, m_bBackwardJump ? 0 : MOD_FLOWFLAG_NOJUMPBACK);

		return true;
	}
	else
	{
		// Broken file
		m_Playlist.MarkAsBroken(iPlayingOrder);
		return false;
	}
}

// ----------------------------------------------------------------
// Function:	PlayFirstSong
// Description: N/A
// ----------------------------------------------------------------
bool AMoudlePlayer::PlayFirstSong()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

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
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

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
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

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
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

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
		else if (m_Playlist.IsMarkedAsBroken(iOrder))
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
		else if (m_Playlist.IsMarkedAsOK(iOrder))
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
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	if (!m_Replayer->IsPlaying())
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

	const int nTracks = m_Song.GetNumTracks();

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

		for (int i = (nTracks+15)/16; i--;)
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

		const FMODFlow* pFlow = m_Replayer->GetFlow();
		const int Row = pFlow->GetRow();
		const int Pos = pFlow->GetOrder();
		const int Speed = pFlow->GetSpeed();
		const int Tempo = pFlow->GetBPM();
		const int Pattern = pFlow->GetPattern();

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
	}

	const int StartingRow = 8;

	for (int iTrack = 0; iTrack < nTracks; iTrack++)
	{
		// Voice pan and volume from 0 to 128
		int VoicePan128;
		int VoiceVolume128;	

		// Lock player to get voice info
		m_Replayer->Lock();
		{
			const FMODTrack* pTrack = m_Replayer->GetTrack(iTrack);
			if (!pTrack)
			{
				// Song stopped playing during this rendering loop, abort
				m_Replayer->Unlock();
				return;
			}

			const FVoice* pVoice = pTrack->GetMixerVoice();
			bool bVoiceEnabled = pVoice->IsEnabled();

			// Voice pan and volume from 0 to 128
			VoicePan128 = pVoice->GetPan() + 64;
			VoiceVolume128 = bVoiceEnabled ? pVoice->GetVolume() : 0;
		}
		m_Replayer->Unlock();

		// Fraction from [0, nFracValues)
		const int VoicePanFrac = (VoicePan128 * nPanScales & 127) * nFracValues >> 7;
		const int VoiceVolumeFrac = (VoiceVolume128 * nVolumeScales & 127) * nFracValues >> 7;

		// Rescale volume and pan from 0 to 128 to the desired scale
		const int VoicePan = VoicePan128 * nPanScales >> 7;
		const int VoiceVolume = VoiceVolume128 * nVolumeScales >> 7;

		// Compute the "printed" value so we can see if it's changed from the last frame
		const int PrintedVoicePan = VoicePan*nFracValues + VoicePanFrac;
		const int PrintedVoiceVolume = VoiceVolume*nFracValues + VoiceVolumeFrac;

		const int StartingColumn = iTrack < 16 ? 0 : 30;
		const int Row = StartingRow + (iTrack & 0xF);

		// Channel and volume
		if (m_LastPrintedVolume[iTrack] != PrintedVoiceVolume)
		{
			int Column = StartingColumn;

			FTerminalUtil::SetCursorPosition(Column, Row);

			if (VoiceVolume128 > 0)
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
			else
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_DYELLOW);
			printf("%.02i ", iTrack + 1);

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

			m_LastPrintedVolume[iTrack] = PrintedVoiceVolume;
		}

		// Panning
		if (m_LastPrintedPan[iTrack] != PrintedVoicePan)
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

			m_LastPrintedPan[iTrack] = PrintedVoicePan;
		}
	}

	FTerminalUtil::Flush();
}

// ----------------------------------------------------------------
// Function:	RunTestMode
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::RunTestMode()
{
	struct LTestChannel
	{
		LTestChannel() : m_bPlaying(false), m_Rate(-1), m_Volume(-1), m_Panning(-1), m_iInstrument(-1), m_iSample(-1), m_Tick(-1) { }

		bool m_bPlaying;
		int m_Rate;
		int m_Volume;
		int m_Panning;
		int m_iInstrument;
		int m_iSample;
		int m_Tick;
	};

	FSharedPtr<FAudioDriver> StubAudioDriver = FClassFactory::Create("StubAudioDrv");
	FMODReplayer Replayer(StubAudioDriver);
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
		FMODSong Song;
		FThreadLogger LoadLog(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING | FThreadLogger::SUPRESS_ERROR);
		{
			FScopeLog ScopeLog(&LoadLog);
			FBlockFileReader File(Filename);
			bSongLoaded = Song.Load(File);
		}

		if (bSongLoaded)
		{
			Channels.Clear();
			Channels.SetNum(Song.GetNumTracks());

			Log.Clear();
			Replayer.PlaybackStart(&Song, MOD_FLOWFLAG_NOJUMPBACK);

			const FMODFlow* pFlow = Replayer.GetFlow();

			while (true)
			{
				Replayer.Tick();

				if (Replayer.IsPlaying())
				{
					for (const FModuleEvent& Event : pFlow->GetEvents())
					{
						switch (Event.m_Type)
						{
						case FModuleEvent::START:
							Channels[Event.m_iChannel].m_bPlaying = true;
							Channels[Event.m_iChannel].m_Tick = Event.m_Parameter0;
							break;
						case FModuleEvent::STOP:
							Channels[Event.m_iChannel].m_bPlaying = false;
							break;
						case FModuleEvent::RATE:
							Channels[Event.m_iChannel].m_Rate = Event.m_Parameter0;
							break;
						case FModuleEvent::SAMPLE:
							Channels[Event.m_iChannel].m_iInstrument = Event.m_Parameter0;
							Channels[Event.m_iChannel].m_iSample = Event.m_Parameter1;
							break;
						case FModuleEvent::VOLUME:
							Channels[Event.m_iChannel].m_Volume = Event.m_Parameter0;
							break;
						case FModuleEvent::PANNING:
							Channels[Event.m_iChannel].m_Panning = Event.m_Parameter0;
							break;
						default:
							F_BREAKPOINT;
						}
					}

					Log += FStringFormat("ROW:%.2X ORD:%.2X PAT:%.2X SPD:%.2i BPM:%.3i", pFlow->GetPlayingRow(), pFlow->GetOrder(), pFlow->GetPattern(), pFlow->GetSpeed(), pFlow->GetBPM());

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
						}

						++rChannel.m_Tick;
					}

					Log += '\n';
				}
				else
					break;
			}
		}
		else
			Log = LoadLog.GetLog();

		if (!FFileSystem::FileExist(LogFilename))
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
			FFileReader LogFile(LogFilename);
			FStreamUtil::ReadStream(LogFile, OldLog);

			if (Log == OldLog)
			{
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
				FLog::Print("PASS");
			}
			else
			{
				FBlockFileWriter LogFile(LogFilename + ".fail");
				LogFile.Write(Log.GetPtr(), Log.GetLength());

				FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
				FLog::Print("FAIL");
				nFailed++;
			}
		}
	
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FLog::Print("] %s\n", Filename.GetPtr());
	}

	if (nFailed > 0)
	{
		FLog::Print("\n%i tests failed!\n", nFailed);
		F_BREAKPOINT;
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
