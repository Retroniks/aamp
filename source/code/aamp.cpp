#include <cstdio>
#include <framework/base/stream/file.h>
#include <framework/base/system/system.h>
#include <framework/base/random/random.h>
#include <framework/base/container/path.h>
#include <framework/base/container/string.h>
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

#define AAMP_VERSION "version 1.0.5, " AAMP_ARCH
#define AAMP_AUTHOR "Markus Buretorp (markus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

enum
{
	SWITCH_LATENCY,
	SWITCH_SHUFFLE,
	SWITCH_RECURSIVE,
	SWITCH_ALLOWBACKWARDJUMPS,
};

const FCommandLine::LSwitchDeclaration g_aSwitchDecls[] =
{
	{ true,  'l', "latency",		"Audio latency in milliseconds" },
	{ false, 's', "shuffle",		"Shuffle playlist after load" },
	{ false, 'r', "recursive",		"Collect files recursively" },
	{ false, 'j', "backward-jumps",	"Allow backward jumps (possibly endless loops)" },
};

const FCommandLine::LDeclaration g_CommandLineDecl =
{
	nullptr, 0,
	g_aSwitchDecls, F_STATICARRAYLENGTH(g_aSwitchDecls)
};

inline void print(const char Char) { fputc(Char, stdout); }
inline void print(const char* pString) { fputs(pString, stdout); }

// ----------------------------------------------------------------
// Class:		AModuleCollectWalker
// Description: N/A
// ----------------------------------------------------------------
class AModuleCollectWalker : public FFileCollectWalker
{
public:
	AModuleCollectWalker() : FFileCollectWalker(true, 512) { }

	void OnWalkFile(const FPath& ParentDirectory, const FPath& Name)
	{
		const FString FileExt = Name.GetFileExtension().GetLowerCase();
		if (FileExt == "xm" ||
			FileExt == "s3m" ||
			FileExt == "mtm" ||
			FileExt == "mod")
		{
			FFileCollectWalker::OnWalkFile(ParentDirectory, Name);
		}
	}
};

// ----------------------------------------------------------------
// Class:		AModulePlaylist
// Description: N/A
// ----------------------------------------------------------------
class AModulePlaylist
{
	enum
	{
		LOADSTATUS_OK = 1,
		LOADSTATUS_BROKEN = 2,
	};

public:
	AModulePlaylist() : m_iCurrentOrder(0) { }

	bool Load(const char* pFilter, bool bRecursive);
	void Shuffle(bool bPreserveCurrent);

	void MarkCurrentAsOK() { m_LoadStatus[m_OrderTable[m_iCurrentOrder]] = LOADSTATUS_OK; }
	void MarkCurrentAsBroken() { m_LoadStatus[m_OrderTable[m_iCurrentOrder]] = LOADSTATUS_BROKEN; }

	bool FirstSong(FString& rFile);
	bool NextSong(FString& rFile);
	bool PreviousSong(FString& rFile);

	int GetCurrent() const { return m_iCurrentOrder; }
	int GetNumSongs() const { return m_Songs.GetNum(); }
	const FString& GetSong(int iSong) const { return m_Songs[m_OrderTable[iSong]]; }

	bool IsEmpty() const { return m_Songs.IsEmpty(); }
	bool IsMarkedAsOK(int iSong) const { return m_LoadStatus[m_OrderTable[iSong]] == LOADSTATUS_OK; }
	bool IsMarkedAsBroken(int iSong) const { return m_LoadStatus[m_OrderTable[iSong]] == LOADSTATUS_BROKEN; }

private:
	FArray<FString> m_Songs;
	FArray<int16> m_OrderTable;
	FArray<int8> m_LoadStatus;
	int m_iCurrentOrder;
};

// ----------------------------------------------------------------
// Function:	Load
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlaylist::Load(const char* pFilter, bool bRecursive)
{
	AModuleCollectWalker ModuleCollector;
	FFileSystem::Walk(FPath::FilenameConstruct(pFilter), bRecursive, &ModuleCollector);

	m_Songs.Reserve(m_Songs.GetNum() + ModuleCollector.GetNumFiles());

	for (int i = ModuleCollector.GetNumFiles(); i--;)
		m_Songs.PushBack(ModuleCollector.GetFile(i));

	int nSongs = m_Songs.GetNum();

	m_OrderTable.SetNum(nSongs);
	m_LoadStatus.SetNum(nSongs);

	FMemory::Zero(m_LoadStatus.GetPtr(), sizeof(int8)*nSongs);

	for (int i = 0; i < nSongs; i++)
		m_OrderTable[i] = i;

	return nSongs > 0;
}

// ----------------------------------------------------------------
// Function:	Shuffle
// Description: N/A
// ----------------------------------------------------------------
void AModulePlaylist::Shuffle(bool bPreserveCurrent)
{
	FArray<int16> NewOrderTable;
	NewOrderTable.Reserve(m_OrderTable.GetNum());

	int iCurrentSong = m_OrderTable[m_iCurrentOrder];
	int iCurrentOrderNew = 0;

	while (m_OrderTable.GetNum() > 0)
	{
		int iRandom = FRandom::ms_Global.RandomUInt32(m_OrderTable.GetNum() - 1);

		if (m_OrderTable[iRandom] == iCurrentSong)
			iCurrentOrderNew = NewOrderTable.GetNum();

		NewOrderTable.PushBack(m_OrderTable[iRandom]);
		m_OrderTable.RemoveAt(iRandom);
	}

	if (bPreserveCurrent)
	{
		// Preserve current song in the order table
		NewOrderTable.Swap(m_iCurrentOrder, iCurrentOrderNew);
	}

	m_OrderTable = NewOrderTable;
}

// ----------------------------------------------------------------
// Function:	FirstSong
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlaylist::FirstSong(FString& rFile)
{
	for (m_iCurrentOrder = 0; m_iCurrentOrder < m_Songs.GetNum(); m_iCurrentOrder++)
	{
		if (!IsMarkedAsBroken(m_iCurrentOrder))
		{
			rFile = m_Songs[m_OrderTable[m_iCurrentOrder]];
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	NextSong
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlaylist::NextSong(FString& rFile)
{
	for (int i = 0; i < m_Songs.GetNum() - 1; i++)
	{
		++m_iCurrentOrder;
		m_iCurrentOrder %= m_Songs.GetNum();

		if (!IsMarkedAsBroken(m_iCurrentOrder))
		{
			rFile = m_Songs[m_OrderTable[m_iCurrentOrder]];
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	PreviousSong
// Description: N/A
// ----------------------------------------------------------------
bool AModulePlaylist::PreviousSong(FString& rFile)
{
	for (int i = 0; i < m_Songs.GetNum() - 1; i++)
	{
		if (--m_iCurrentOrder < 0)
			m_iCurrentOrder = m_Songs.GetNum() - 1;

		if (!IsMarkedAsBroken(m_iCurrentOrder))
		{
			rFile = m_Songs[m_OrderTable[m_iCurrentOrder]];
			return true;
		}
	}

	return false;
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

	bool PlaySong(const FString& File);
	void PlayFirstSong();
	void PlayNextSong();
	void PlayPreviousSong();

	void PrintHeader(bool bEndScreen, bool bClearScreen);
	void PrintPlaylist();
	void PrintPlayback();

private:
	static void RenderingThreadMain(FThread*, void*);

	FCommandLine m_CommandLine;
	AModulePlaylist m_Playlist;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FUniquePtr<FMODReplayer> m_Replayer;
	FMODSong m_Song;
	FMODInfo m_Info;

	FThread m_RenderingThread;
	FMutex m_RenderingMutex;

	int8 m_LastPrintedPan[32];
	int8 m_LastPrintedVolume[32];

	bool m_bRenderPlaybackFrame;
	bool m_bAllowBackwardJumps;
};

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool AMoudlePlayer::Initialize(int nArgs, const char** ppArgs)
{
	const bool bParseSuccessful = m_CommandLine.Parse(nArgs, ppArgs, g_CommandLineDecl);

	FArray<FStaticString> Arguments;
	m_CommandLine.GetExecutableArguments(Arguments);

	if (!bParseSuccessful || Arguments.GetNum() < 1)
	{
		if (bParseSuccessful)
			PrintHeader(true, false);
		else
			print("\n");

		print("Usage: aamp [<switches>] <file selection>\n\n");
		print("File Formats:\n");
		printf("  %-30sFastTracker 2 module\n",		"*.XM");
		printf("  %-30sScream Tracker 3 module\n",	"*.S3M");
		printf("  %-30sMulti Track module\n",		"*.MTM");
		printf("  %-30sProtracker module\n\n",		"*.MOD");

		m_CommandLine.PrintHelp();

		return false;
	}

	PrintHeader(true, false);
	printf("Loading...");

	// Handle switches
	m_bAllowBackwardJumps = m_CommandLine.GetSwitch(SWITCH_ALLOWBACKWARDJUMPS);

	// Load playlist from all file filters
	for (int i = 0; i < Arguments.GetNum(); i++)
		m_Playlist.Load(Arguments[i].GetPtr(), m_CommandLine.GetSwitch(SWITCH_RECURSIVE));

	// Exit if there are not files to play
	if (m_Playlist.IsEmpty())
	{
		print("\rNo files selected, exiting\n");
		return false;
	}

	// Shuffle
	if (m_CommandLine.GetSwitch(SWITCH_SHUFFLE))
		m_Playlist.Shuffle(false);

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

	PrintHeader(true, true);

	FTerminalUtil::Reset();
}

// ----------------------------------------------------------------
// Function:	HandleInputEvent
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::OnInputEvent(const FInputState& State, const FInputEvent& Event)
{
	const char Char = FStringTools::ToLower( Event.GetTextEvent().GetText()[0] );

	if (Char == 'n')
	{
		PlayNextSong();
	}
	else if (Char == 'p')
	{
		PlayPreviousSong();
	}
	else if (Char == 's')
	{
		m_Playlist.Shuffle(true);
		PrintPlaylist();
	}
	//else if (Char == 'T')
	//{
	//	m_Replayer->PlaybackPause();
	//}
	else if (Char == 'q')
	{
		GetSystem().BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
	}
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
				pModulePlayer->PlayNextSong();
		}
	}
}

// ----------------------------------------------------------------
// Function:	PlaySong
// Description: N/A
// ----------------------------------------------------------------
bool AMoudlePlayer::PlaySong(const FString& File)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	m_Replayer->PlaybackStop();

	FBlockFileReader Reader(File);

	// Try load
	if (m_Song.Load(Reader, &m_Info))
	{
		// Clear cached volumes
		FMemory::Fill(m_LastPrintedPan, sizeof(m_LastPrintedPan), 255);
		FMemory::Fill(m_LastPrintedVolume, sizeof(m_LastPrintedVolume), 255);

		// Clear screen
		PrintHeader(false, true);
		PrintPlaylist();
		m_bRenderPlaybackFrame = true;

		// And play
		m_Playlist.MarkCurrentAsOK();
		m_Replayer->PlaybackStart(&m_Song, m_bAllowBackwardJumps ? 0 : MOD_FLOWFLAG_NOJUMPBACK);

		return true;
	}
	else
	{
		// Broken file
		m_Playlist.MarkCurrentAsBroken();
		return false;
	}
}

// ----------------------------------------------------------------
// Function:	PlayFirstSong
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PlayFirstSong()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	FString File;

	// Get next file until a song is loaded correctly
	while (m_Playlist.FirstSong(File) && !PlaySong(File));
}

// ----------------------------------------------------------------
// Function:	PlayNextSong
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PlayNextSong()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	FString File;

	// Get next file until a song is loaded correctly
	while (m_Playlist.NextSong(File) && !PlaySong(File));

	// TEST
	if (!IsTerminating() && !m_Replayer->IsPlaying())
		GetSystem().BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
}

// ----------------------------------------------------------------
// Function:	PlayPreviousSong
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PlayPreviousSong()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	FString File;

	// Get previous file until a song is loaded correctly
	while (m_Playlist.PreviousSong(File) && !PlaySong(File));
}

// ----------------------------------------------------------------
// Function:	PrintHeader
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PrintHeader(bool bEndScreen, bool bClearScreen)
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	if (bClearScreen)
	{
		FTerminalUtil::Clear();
		FTerminalUtil::HideCursor();

		FTerminalUtil::SetCursorPosition(0, 0);
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
	}

	if (bEndScreen)
	{
		printf("aamp (An Accurate Module Player), %s\n", AAMP_VERSION);
		printf("built %s by %s\n\n", AAMP_DATE, AAMP_AUTHOR);
	}
	else
	{
		printf("aamp, %s, by %s\n\n", AAMP_VERSION, AAMP_AUTHOR);
		print("[n] Next song, [p] Previous song, [s] Shuffle playlist, [q] Quit\n");
	}
}

// ----------------------------------------------------------------
// Function:	PrintPlaylist
// Description: N/A
// ----------------------------------------------------------------
void AMoudlePlayer::PrintPlaylist()
{
	F_CRITICAL_SECTION_SCOPE(FMutex, m_RenderingMutex);

	const int nSongs = m_Playlist.GetNumSongs();
	const int nVisible = FMin(nSongs, 18);
	const int iCurrent = m_Playlist.GetCurrent();

	const int Offset = FClamp(iCurrent - nVisible/2, 0, FMax(0, nSongs - nVisible));
	const int iLast = FMin(nVisible + Offset, nSongs);
	const int iFirst = FMin(Offset, iLast);

	int Row = 5;

	FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
	FTerminalUtil::SetCursorPosition(60, Row++);
	printf("Playlist (%i)", m_Playlist.GetNumSongs());

	for (int iSong = iFirst; iSong < iLast; iSong++, Row++)
	{
		const FString& Song = m_Playlist.GetSong(iSong);
		const int MaxFilenameLength = 18 - FMath::Log10(iSong + 1);

		// Clear
		FTerminalUtil::SetCursorPosition(60, Row);
		print("                     ");
		FTerminalUtil::SetCursorPosition(60, Row);

		if (iSong == iCurrent)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DYELLOW);

		printf("%i ", iSong + 1);
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);

		if (iSong == iCurrent)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		else if (m_Playlist.IsMarkedAsBroken(iSong))
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
		else if (m_Playlist.IsMarkedAsOK(iSong))
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);

		if (iSong == iFirst && iFirst > 0 || iSong == iLast - 1 && iLast < nSongs)
		{
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
			print("<more>");
		}
		else
		{
			FString Filename = FPath::FilenameConstruct(Song).GetFilename();

			if (Filename.GetLength() > MaxFilenameLength)
			{
				Filename = Filename.GetSubstring(0, MaxFilenameLength - 2);
				Filename += "..";
			}

			print(Filename.GetPtr());
		}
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
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
		FTerminalUtil::SetCursorPosition(5, 4);
		print(m_Info.m_Name.GetPtr());

		FTerminalUtil::SetCursorPosition(45, 4);
		print(m_Info.m_TrackerName.GetPtr());

		FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
		FTerminalUtil::SetCursorPosition(0, 4);
		print("Name");

		FTerminalUtil::SetCursorPosition(37, 4);
		print("Tracker");

		FTerminalUtil::SetCursorPosition(0, 5);
		print("Row    Pos       Pattern    Speed    Tempo    ");

		for (int i = (nTracks+15)/16; i--;)
		{
			FTerminalUtil::SetCursorPosition(i*30, 7);
			print("Ch    Volume       Panning");
		}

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
		printf("%.2X", Row);

		FTerminalUtil::SetCursorPosition(11, 5);
		printf("%.2X/%.2X", Pos, m_Song.GetNumOrders());

		FTerminalUtil::SetCursorPosition(25, 5);
		printf("%.2X", Pattern);

		FTerminalUtil::SetCursorPosition(34, 5);
		printf("%.2X", Speed);

		FTerminalUtil::SetCursorPosition(43, 5);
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
// Function:	FMain
// Description: N/A
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	AMoudlePlayer ModulePlayer;
	return ModulePlayer.Main(nArgs, ppArgs);
}
