#include <cstdio>
#include <framework/base/libc.h>
#include <framework/base/random.h>
#include <framework/base/io/file.h>
#include <framework/base/adt/path.h>
#include <framework/base/adt/string.h>
#include <framework/base/sys/sys.h>
#include <framework/base/conc/thread.h>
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
#	define AAMP_VERSION "version 1.0.1, 64-bit"
#else
#	define AAMP_VERSION "version 1.0.1, 32-bit"
#endif

#define AAMP_AUTHOR "Markus Buretorp (markus.buretorp@gmail.com)"
#define AAMP_DATE __DATE__ " " __TIME__

enum
{
	OPTION_RECURSIVE,
	OPTION_SAMPLERATE,
	OPTION_SHUFFLE,
	OPTION_ALLOWBACKWARDJUMPS,
	OPTION_FT2,
};

const char* g_pOptions[] =
{
	"-r",				"Collect files recursively",
	"-m",				"Set mixing sample rate (default -m=44100)",
	"-s",				"Shuffle playlist after load",
	"-j",				"Allow backward jumps (possibly endless loops)",
//	"--ft2",			"Use FastTracker 2 emulation for .MOD files",
	0x0
};

inline void print(const char Char) { fputc(Char, stdout); }
inline void print(const char* pString) { fputs(pString, stdout); }

// ----------------------------------------------------------------
// Class:		XModulePlaylist
// Description: N/A
// ----------------------------------------------------------------
class XModulePlaylist
{
	enum
	{
		LOADSTATUS_OK = 1,
		LOADSTATUS_BROKEN = 2,
	};

public:
	XModulePlaylist() : m_iCurrentOrder(0) { }

	bool Load(const char* pFilter, bool bRecursive);
	void Shuffle(bool bPreserveCurrent);

	void MarkCurrentAsOK() { m_LoadStatus[m_OrderTable[m_iCurrentOrder]] = LOADSTATUS_OK; }
	void MarkCurrentAsBroken() { m_LoadStatus[m_OrderTable[m_iCurrentOrder]] = LOADSTATUS_BROKEN; }

	bool GetFirstSong(FString& rFile);
	bool GetNextSong(FString& rFile);
	bool GetPreviousSong(FString& rFile);

	int GetCurrent() const { return m_iCurrentOrder; }
	int GetNumSongs() const { return m_Songs.GetLength(); }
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
bool XModulePlaylist::Load(const char* pFilter, bool bRecursive)
{
	FFileCollectWalker FileCollector(true, 100000);
	FFileSystem::Walk(FPath::FilenameConstruct(pFilter), bRecursive, &FileCollector);

	m_Songs.Reserve(FileCollector.GetNumFiles());

	for (int i = FileCollector.GetNumFiles(); i--;)
	{
		const FString& File = FileCollector.GetFile(i).GetLowerCase();
		FString FileLowerCase = File.GetLowerCase();

		if (FileLowerCase.EndsWith(".xm") ||
			FileLowerCase.EndsWith(".s3m") ||
			FileLowerCase.EndsWith(".mtm") ||
			FileLowerCase.EndsWith(".mod"))
			m_Songs.PushBack(File);
	}

	int nSongs = m_Songs.GetLength();

	m_OrderTable.SetLength(nSongs);
	m_LoadStatus.SetLength(nSongs);

	FMemZero(m_LoadStatus.GetPtr(), sizeof(int8)*nSongs);

	for (int i = 0; i < nSongs; i++)
		m_OrderTable[i] = i;

	return nSongs > 0;
}

// ----------------------------------------------------------------
// Function:	Shuffle
// Description: N/A
// ----------------------------------------------------------------
void XModulePlaylist::Shuffle(bool bPreserveCurrent)
{
	FArray<int16> NewOrderTable;
	NewOrderTable.Reserve(m_OrderTable.GetLength());

	int iCurrentSong = m_OrderTable[m_iCurrentOrder];
	int iCurrentOrderNew = 0;

	while (m_OrderTable.GetLength() > 0)
	{
		int iRandom = FRandom::ms_Global.RandomUInt32(m_OrderTable.GetLength() - 1);

		if (m_OrderTable[iRandom] == iCurrentSong)
			iCurrentOrderNew = NewOrderTable.GetLength();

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
// Function:	GetFirstSong
// Description: N/A
// ----------------------------------------------------------------
bool XModulePlaylist::GetFirstSong(FString& rFile)
{
	for (m_iCurrentOrder = 0; m_iCurrentOrder < m_Songs.GetLength(); m_iCurrentOrder++)
	{
		if (!IsMarkedAsBroken(m_iCurrentOrder))
		{
			int iSong = m_OrderTable[m_iCurrentOrder];
			rFile = m_Songs[iSong];
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetNextSong
// Description: N/A
// ----------------------------------------------------------------
bool XModulePlaylist::GetNextSong(FString& rFile)
{
	while (m_iCurrentOrder < m_Songs.GetLength() - 1)
	{
		if (!IsMarkedAsBroken(++m_iCurrentOrder))
		{
			int iSong = m_OrderTable[m_iCurrentOrder];
			rFile = m_Songs[iSong];
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	GetPreviousSong
// Description: N/A
// ----------------------------------------------------------------
bool XModulePlaylist::GetPreviousSong(FString& rFile)
{
	while (m_iCurrentOrder > 0)
	{
		if (!IsMarkedAsBroken(--m_iCurrentOrder))
		{
			int iSong = m_OrderTable[m_iCurrentOrder];
			rFile = m_Songs[iSong];
			return true;
		}
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Class:		XMoudlePlayer
// Description: N/A
// ----------------------------------------------------------------
class XMoudlePlayer : public FConsoleApplication
{
public:
	bool Initialize(int nArgs, const char** ppArgs);
	void Finalize();
	void HandleInputEvent(const FInputState&, const FInputEvent&);

	bool PlaySong(const FString& File);
	void PlayFirstSong();
	void PlayNextSong();
	void PlayPreviousSong();

	void PrintLayout(bool bEndScreen, bool bNoClear = false);
	void PrintPlaylist();
	void PrintPlayback();

private:
	bool TranslateOption(const char* pArg, const char** ppRetValue, int* piOption) const;
	static void RenderingThreadMain(FThread*, void*);

	XModulePlaylist m_Playlist;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FScopePtr<FMODReplayer> m_Replayer;
	FMODSong m_Song;
	FMODInfo m_Info;

	FThread m_RenderingThread;
	FMutexReentrant m_RenderingMutex;

	int8 m_LastPrintedPan[32];
	int8 m_LastPrintedVolume[32];

	bool m_bRenderPlaybackFrame;
	bool m_bAllowBackwardJumps;
};

// ----------------------------------------------------------------
// Function:	Initialize
// Description: N/A
// ----------------------------------------------------------------
bool XMoudlePlayer::Initialize(int nArgs, const char** ppArgs)
{
	if (nArgs < 2)
	{
		PrintLayout(true, true);

		print("Usage: aamp <options> <file selection>\n\n");
		print("File Formats:\n");
		print("  *.XM          - FastTracker 2 module\n");
		print("  *.S3M         - Scream Tracker 3 module\n");
		print("  *.MTM         - Multi Track module\n");
		print("  *.MOD         - Protracker module\n\n");

		print("Options:\n");

		const char** pOptions = g_pOptions;

		while (*pOptions)
		{
			FTerminalUtil::SetCursorColumn(2);
			printf("%s", *pOptions++);
			FTerminalUtil::SetCursorColumn(16);
			printf("- %s\n", *pOptions++);
		}

		return false;
	}

	PrintLayout(true, true);
	printf("Loading..");

	// Parse command line
	int SampleRate = 44100;
	bool bRecursive = false;
	bool bShuffleAfterLoad = false;

	m_bAllowBackwardJumps = false;

	for (int i = 1; i < nArgs - 1; i++)
	{
		const char* pValue = 0x0;
		int iOption;

		if (!TranslateOption(ppArgs[i], &pValue, &iOption))
		{
			print("\rSyntax error in command line, exiting\n");
			return false;
		}

		switch (iOption)
		{
		case OPTION_RECURSIVE:
			bRecursive = true;
			break;
		case OPTION_SAMPLERATE:
			SampleRate = FMax(8000, FStringTools::ParseInt(pValue));
			break;
		case OPTION_SHUFFLE:
			bShuffleAfterLoad = true;
			break;
		case OPTION_ALLOWBACKWARDJUMPS:
			m_bAllowBackwardJumps = true;
			break;
		}
	}

	// Load playlist
	if (!m_Playlist.Load(ppArgs[nArgs - 1], bRecursive))
	{
		print("\rNo files selected, exiting\n");
		return false;
	}

	if (bShuffleAfterLoad)
		m_Playlist.Shuffle(false);

	// Create audio device
	m_AudioDriver = FClassFactory::Create("PortAudioDrv");
	if (!m_AudioDriver || !m_AudioDriver->Install(F_AUDIO_FMT_STEREO, SampleRate))
	{
		print("\rFailed to initialize audio device, exiting\n");
		return false;
	}

	m_Replayer.Reset(FNew FMODReplayer(m_AudioDriver));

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
void XMoudlePlayer::Finalize()
{
	// Wait for rendering thread to exit
	m_RenderingThread.Wait();

	// Destroy player
	m_Replayer.Reset();
	// Destroy audio driver
	m_AudioDriver.Reset();

	PrintLayout(true);

	FTerminalUtil::Reset();
}

// ----------------------------------------------------------------
// Function:	TranslateOption
// Description: N/A
// ----------------------------------------------------------------
bool XMoudlePlayer::TranslateOption(const char* pArg, const char** ppRetValue, int* piOption) const
{
	const char** pOption = g_pOptions;
	int iOption = 0;

	while (*pOption)
	{
		if (FStringTools::Find(pArg, *pOption) != -1)
		{
			*piOption = iOption;
			*ppRetValue = pArg + FStringTools::Length(*pOption);
			if (**ppRetValue == '=')
				(*ppRetValue)++;
			return true;
		}

		iOption++;
		pOption += 2;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	HandleInputEvent
// Description: N/A
// ----------------------------------------------------------------
void XMoudlePlayer::HandleInputEvent(const FInputState& State, const FInputEvent& Event)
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
		m_pSystem->BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
	}
}

// ----------------------------------------------------------------
// Function:	RenderingThreadMain
// Description: N/A
// ----------------------------------------------------------------
void XMoudlePlayer::RenderingThreadMain(FThread*, void* pData)
{
	XMoudlePlayer* pModulePlayer = (XMoudlePlayer*)pData;

	while (!pModulePlayer->IsTerminating())
	{
		// Sleep some
		FSystem::ThreadSleep(66.0f / 1000.0f);

		pModulePlayer->PrintPlayback();

		// Auto play next song
		{
			F_SCOPE_LOCK_MUTEX(pModulePlayer->m_RenderingMutex);
			if (!pModulePlayer->m_Replayer->IsPlaying())
				pModulePlayer->PlayNextSong();
		}
	}
}

// ----------------------------------------------------------------
// Function:	PlaySong
// Description: N/A
// ----------------------------------------------------------------
bool XMoudlePlayer::PlaySong(const FString& File)
{
	// Need to lock so we don't change m_Song during rendering
	F_SCOPE_LOCK_MUTEX(m_RenderingMutex);

	m_Replayer->PlaybackStop();

	FBlockFileReader Reader(File);

	// Try load
	if (m_Song.Load(Reader, &m_Info))
	{
		// Clear cached volumes
		FMemFill(m_LastPrintedPan, sizeof(m_LastPrintedPan), 255);
		FMemFill(m_LastPrintedVolume, sizeof(m_LastPrintedVolume), 255);
		
		// Clear screen
		PrintLayout(false);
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
void XMoudlePlayer::PlayFirstSong()
{
	FString File;

	// Get next file until a song is loaded correctly
	while (m_Playlist.GetFirstSong(File) && !PlaySong(File));
}

// ----------------------------------------------------------------
// Function:	PlayNextSong
// Description: N/A
// ----------------------------------------------------------------
void XMoudlePlayer::PlayNextSong()
{
	FString File;

	// Get next file until a song is loaded correctly
	while (m_Playlist.GetNextSong(File) && !PlaySong(File));

	// TEST
	if (!IsTerminating() && !m_Replayer->IsPlaying())
		m_pSystem->BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
}

// ----------------------------------------------------------------
// Function:	PlayPreviousSong
// Description: N/A
// ----------------------------------------------------------------
void XMoudlePlayer::PlayPreviousSong()
{
	FString File;

	// Get previous file until a song is loaded correctly
	while (m_Playlist.GetPreviousSong(File) && !PlaySong(File));
}

// ----------------------------------------------------------------
// Function:	PrintLayout
// Description: N/A
// ----------------------------------------------------------------
void XMoudlePlayer::PrintLayout(bool bEndScreen, bool bNoClear)
{
	F_SCOPE_LOCK_MUTEX(m_RenderingMutex);

	if (!bNoClear)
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
void XMoudlePlayer::PrintPlaylist()
{
	F_SCOPE_LOCK_MUTEX(m_RenderingMutex);

	int nSongs = m_Playlist.GetNumSongs();
	int nVisible = FMin(nSongs, 18);
	int iCurrent = m_Playlist.GetCurrent();

	int Offset = FClamp(iCurrent - nVisible/2, 0, FMax(0, nSongs - nVisible));
	int iLast = FMin(nVisible + Offset, nSongs);
	int iFirst = FMin(Offset, iLast);

	int Row = 5;

	FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
	FTerminalUtil::SetCursorPosition(64, Row++);
	print("Playlist");

	for (int iSong = iFirst; iSong < iLast; iSong++, Row++)
	{
		const FString& Song = m_Playlist.GetSong(iSong);

		FTerminalUtil::SetCursorPosition(60, Row);

		if (iSong == iCurrent)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DYELLOW);

		printf("%.03i ", iSong + 1);
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);

		if (iSong == iCurrent)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		else if (m_Playlist.IsMarkedAsBroken(iSong))
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
		else if (m_Playlist.IsMarkedAsOK(iSong))
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);

		// Clear
		print("                 ");
		FTerminalUtil::SetCursorPosition(64, Row);

		if (iSong == iFirst && iFirst > 0 || iSong == iLast-1 && iLast < nSongs)
		{
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
			print("<more>");
		}
		else
		{
			FString Filename = FPath::FilenameConstruct(Song).GetFilename();

			if (Filename.GetLength() > 16)
				Filename = Filename.GetSubstring(0, 16);

			print(Filename.GetPtr());
		}
	}
}

// ----------------------------------------------------------------
// Function:	PrintPlayback
// Description: N/A
// ----------------------------------------------------------------
void XMoudlePlayer::PrintPlayback()
{
	F_SCOPE_LOCK_MUTEX(m_RenderingMutex);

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

	int nTracks = m_Song.GetNumTracks();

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
		int Row = pFlow->GetRow();
		int Pos = pFlow->GetOrder();
		int Speed = pFlow->GetSpeed();
		int Tempo = pFlow->GetBPM();
		int Pattern = pFlow->GetPattern();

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
		int VoicePanFrac = (VoicePan128 * nPanScales & 127) * nFracValues >> 7;
		int VoiceVolumeFrac = (VoiceVolume128 * nVolumeScales & 127) * nFracValues >> 7;

		// Rescale volume and pan from 0 to 128 to the desired scale
		int VoicePan = VoicePan128 * nPanScales >> 7;
		int VoiceVolume = VoiceVolume128 * nVolumeScales >> 7;

		// Compute the "printed" value so we can see if it's changed from the last frame
		int PrintedVoicePan = VoicePan*nFracValues + VoicePanFrac;
		int PrintedVoiceVolume = VoiceVolume*nFracValues + VoiceVolumeFrac;

		int StartingColumn = iTrack < 16 ? 0 : 30;
		int Row = StartingRow + (iTrack & 0xF);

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
			int Column = StartingColumn + 13 + 3;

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
	XMoudlePlayer ModulePlayer;
	return ModulePlayer.Main(nArgs, ppArgs);
}
