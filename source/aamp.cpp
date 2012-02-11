#include <cstdio>
#include <framework/base/libc.h>
#include <framework/base/random.h>
#include <framework/base/io/file.h>
#include <framework/base/adt/path.h>
#include <framework/base/adt/string.h>
#include <framework/base/sys/sys.h>
#include <framework/base/sys/thread.h>
#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/mod/mod.h>
#include <framework/audio/mod/mod_track.h>
#include <framework/audio/mod/mod_replayer.h>
#include <framework/terminal/terminalutil.h>
#include <framework/app/consoleapplication.h>
#include <windows.h>

F_CLASS_LINK(FAudioDriver_PortAudio);
F_CLASS_LINK(FInputDriver_WinConsole);

#if 0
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
	"-s",				"Set mixing sample rate (default 44100)",
	//"--pt2",			"Use Protracker 2.x emulation for .MOD files",
	//"--pt3",			"Use Protracker 3.x emulation for .MOD files",
	//"--ft2",			"Use FastTracker 2 emulation for .MOD files",
	0x0
};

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

	void Main(int nArgs, char** pArgs)
	{
		if (nArgs < 2)
		{
			PrintHeading();

			fputs("Usage: aamp <options> <file selection>\n\n");
			fputs("File Formats:\n");
			fputs("  *.XM          - FastTracker 2 module\n");
			fputs("  *.S3M         - Scream Tracker 3 module\n");
			fputs("  *.MTM         - Multi Track module\n");
			fputs("  *.MOD         - Protracker module\n\n");

			fputs("Options:\n");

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
#endif


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		XModulePlaylist
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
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
	void Shuffle();

	void MarkAsOK() { m_LoadStatus[m_OrderTable[m_iCurrentOrder]] = LOADSTATUS_OK; }
	void MarkAsBroken() { m_LoadStatus[m_OrderTable[m_iCurrentOrder]] = LOADSTATUS_BROKEN; }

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

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Load
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool XModulePlaylist::Load(const char* pFilter, bool bRecursive)
{
	FFileCollector FileCollector(true);
	FSystem::DirectoryTraverse(pFilter, bRecursive, &FileCollector);

	int nSongs = FileCollector.m_Files.GetLength();

	m_Songs = FileCollector.m_Files;

	m_OrderTable.SetLength(nSongs);
	m_LoadStatus.SetLength(nSongs);

	FMemZero(m_LoadStatus.GetPtr(), sizeof(int8)*nSongs);

	for (int i = 0; i < nSongs; i++)
		m_OrderTable[i] = i;

	return m_Songs.GetLength() > 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Shuffle
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XModulePlaylist::Shuffle()
{
	FArray<int16> NewOrderTable;
	NewOrderTable.Reserve(m_OrderTable.GetLength());

	int iCurrentSong = m_OrderTable[m_iCurrentOrder];
	int iCurrentOrderNew = 0;

	while (m_OrderTable.GetLength() > 0)
	{
		int iRandom = FRandom::ms_Global.RandomInt32(m_OrderTable.GetLength() - 1);

		if (m_OrderTable[iRandom] == iCurrentSong)
			iCurrentOrderNew = NewOrderTable.GetLength();

		NewOrderTable.PushBack(m_OrderTable[iRandom]);
		m_OrderTable.RemoveAt(iRandom);
	}

	// Preserve current song in the order table
	NewOrderTable.Swap(m_iCurrentOrder, iCurrentOrderNew);

	m_OrderTable = NewOrderTable;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetFirstSong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool XModulePlaylist::GetFirstSong(FString& rFile)
{
	while (m_iCurrentOrder < m_Songs.GetLength() - 1)
	{
		int iSong = m_OrderTable[m_iCurrentOrder];

		if (!IsMarkedAsBroken(iSong))
		{
			rFile = m_Songs[iSong];
			return true;
		}

		m_iCurrentOrder++;
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetNextSong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool XModulePlaylist::GetNextSong(FString& rFile)
{
	while (m_iCurrentOrder < m_Songs.GetLength() - 1)
	{
		int iSong = m_OrderTable[++m_iCurrentOrder];

		if (!IsMarkedAsBroken(iSong))
		{
			rFile = m_Songs[iSong];
			return true;
		}
	}

	return false;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetPreviousSong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool XModulePlaylist::GetPreviousSong(FString& rFile)
{
	while (m_iCurrentOrder > 0)
	{
		int iSong = m_OrderTable[--m_iCurrentOrder];

		if (!IsMarkedAsBroken(iSong))
		{
			rFile = m_Songs[iSong];
			return true;
		}
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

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

	bool PlaySong(const FString& File);
	void PlayFirstSong();
	void PlayNextSong();
	void PlayPreviousSong();

	void PrintLayout();
	void PrintPlaylist();
	void PrintPlayback();

private:
	static void RenderingThreadMain(void*);

	FMutex m_RenderingMutex;
	FThread m_RenderingThread;

	XModulePlaylist m_Playlist;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FScopePtr<FMODReplayer> m_Replayer;
	FMODSong m_Song;
	FMODInfo m_Info;

	int8 m_LastPrintedPan[32];
	int8 m_LastPrintedVolume[32];
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool XMoudlePlayer::Initialize(int nArgs, char** ppArgs)
{
	int SampleRate = 44100;

	// Load playlist
	if (!m_Playlist.Load(ppArgs[nArgs - 1], false))
	{
		printf("No files selected, exiting\n");
		return false;
	}

	// Create audio device
	m_AudioDriver = FClassFactory::Create("PortAudioDrv");
	if (!m_AudioDriver || !m_AudioDriver->Install(F_AUDIO_FMT_STEREO, SampleRate))
	{
		printf("Failed to initialize audio device\n");
		return false;
	}

	m_Replayer.Reset(FNew FMODReplayer(m_AudioDriver));

	// Play first song
	PlayFirstSong();

	// Create rendering thread
	m_RenderingThread.Create(RenderingThreadMain, this);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Finalize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::Finalize()
{
	// Wait for rendering thread to exit
	m_RenderingThread.Wait();

	// Destroy player
	m_Replayer.Reset();
	// Destroy audio driver
	m_AudioDriver.Reset();

	FTerminalUtil::Reset();
	FTerminalUtil::Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	HandleInputEvent
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::HandleInputEvent(const FInputState& State, const FInputEvent& Event)
{
	char Char = Event.GetCharEvent().GetChar();

	if (Char == 'N')
	{
		PlayNextSong();
	}
	else if (Char == 'P')
	{
		PlayPreviousSong();
	}
	else if (Char == 'S')
	{
		m_Playlist.Shuffle();
		PrintPlaylist();
	}
	else if (Char == 'T')
	{
		m_Replayer->PlaybackPause();
	}
	else if (Char == 'Q')
	{
		m_pSystem->BroadcastMessage(F_SYSTEM_MSG_TERMINATE);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RenderingThreadMain
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::RenderingThreadMain(void* pData)
{
	XMoudlePlayer* pModulePlayer = (XMoudlePlayer*)pData;

	while (!pModulePlayer->IsTerminating())
	{
		// Sleep some
		FSystem::ThreadSleep(66.0f / 1000.0f);

		pModulePlayer->PrintPlayback();

//		if (!pModulePlayer->m_Replayer->IsPlaying())
//			pModulePlayer->PlayNextSong();
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PlaySong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool XMoudlePlayer::PlaySong(const FString& File)
{
	// Need to lock so we don't change m_Song during rendering
	FMutexLock Lock(m_RenderingMutex);

	m_Replayer->PlaybackStop();

	FBlockFileReader Reader(File);

	// Try load
	if (m_Song.Load(Reader, &m_Info))
	{
		// Clear cached volumes
		FMemFill(m_LastPrintedPan, sizeof(m_LastPrintedPan), 255);
		FMemFill(m_LastPrintedVolume, sizeof(m_LastPrintedVolume), 255);

		// Clear screen
		PrintLayout();
		PrintPlaylist();

		// And play
		m_Playlist.MarkAsOK();
		m_Replayer->PlaybackStart(&m_Song);

		return true;
	}
	else
	{
		// Broken file
		m_Playlist.MarkAsBroken();
		return false;
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PlayFirstSong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::PlayFirstSong()
{
	FString File;

	// Get next file until a song is loaded correctly
	while (m_Playlist.GetFirstSong(File) && !PlaySong(File));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PlayNextSong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::PlayNextSong()
{
	FString File;

	// Get next file until a song is loaded correctly
	while (m_Playlist.GetNextSong(File) && !PlaySong(File));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PlayPreviousSong
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::PlayPreviousSong()
{
	FString File;

	// Get previous file until a song is loaded correctly
	while (m_Playlist.GetPreviousSong(File) && !PlaySong(File));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PrintLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::PrintLayout()
{
	FMutexLock Lock(m_RenderingMutex);

	FTerminalUtil::Clear();
	FTerminalUtil::HideCursor();

	FTerminalUtil::SetCursorPosition(0, 0);
	FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);

	printf("aamp - An Accurate Module Player, version %s, built %s\n", "1.0 beta", __DATE__ " " __TIME__);
	printf("       by Markus Buretorp (markus.buretorp@gmail.com)\n\n");
	printf(" [n] Next song, [p] Previous song, [s] Shuffle, [q] Quit\n");

	PrintPlaylist();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PrintPlaylist
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::PrintPlaylist()
{
	FMutexLock Lock(m_RenderingMutex);

	int nSongs = m_Playlist.GetNumSongs();
	int nVisible = FMin(nSongs, 19);
	int iCurrent = m_Playlist.GetCurrent();

	int Offset = FClamp(iCurrent - nVisible/2, 0, FMax(0, nSongs - nVisible));
	int iLast = FMin(nVisible + Offset, nSongs);
	int iFirst = FMin(Offset, iLast);

	int Row = 5;

	for (int iSong = iFirst; iSong < iLast; iSong++, Row++)
	{
		const FString& Song = m_Playlist.GetSong(iSong);

		FTerminalUtil::SetCursorPosition(60, Row);

		if (iSong == iCurrent)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DYELLOW);

		printf("%.03i", iSong + 1);
		FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		fputs(" ", stdout);

		if (iSong == iCurrent)
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_WHITE);
		else if (m_Playlist.IsMarkedAsBroken(iSong))
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_RED);
		else if (m_Playlist.IsMarkedAsOK(iSong))
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
		else
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);

		// Clear
		fputs("               ", stdout);
		FTerminalUtil::SetCursorPosition(64, Row);

		if (iSong == iFirst && iFirst > 0 || iSong == iLast-1 && iLast < nSongs)
		{
			fputs("<more>", stdout);
		}
		else
		{
			FString Filename = FPath(Song).GetFile();

			if (Filename.GetLength() > 15)
			{
				Filename = Filename.GetSubString(0, 13);
				Filename += "..";
			}

			fputs(Filename.GetPtr(), stdout);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PrintPlayback
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void XMoudlePlayer::PrintPlayback()
{
	FMutexLock Lock(m_RenderingMutex);

	int nTracks = m_Song.GetNumTracks();
	int nTracksMin16 = FMin(16, nTracks);

	int StartingRow = 8;

	for (int iTrack = 0; iTrack < nTracks; iTrack++)
	{
		const FVoice* pVoice = m_Replayer->GetTrack(iTrack)->GetMixerVoice();

		int VoiceEnabled = pVoice->IsEnabled();
		int VoicePan = pVoice->GetPan() + 64;
		int VoiceVolume = VoiceEnabled ? pVoice->GetVolume() : 0;																		

		VoicePan = (VoicePan + 6) * 12 / 128;
		VoiceVolume = (VoiceVolume + 6) * 11 / 128;

		int Column = iTrack < 16 ? 0 : 30;
		int Row = StartingRow + (iTrack & 0xF);

		if (m_LastPrintedVolume[iTrack] != VoiceVolume)
		{
			FTerminalUtil::SetCursorPosition(Column, Row);

			if (VoiceVolume > 0)
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_YELLOW);
			else
				FTerminalUtil::SetColor(FTerminalUtil::COLOR_DYELLOW);
			printf("%.02i ", iTrack + 1);

			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
			fputs("------------", stdout);

			int VolumeOffset = VoiceVolume + 3;
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GREEN);
			FTerminalUtil::SetCursorPosition(Column + VolumeOffset, Row);
			fputs(":", stdout);

			m_LastPrintedVolume[iTrack] = VoiceVolume;
		}

		if (m_LastPrintedPan[iTrack] != VoicePan)
		{
			FTerminalUtil::SetCursorPosition(Column + 13 + 3, Row);

			FTerminalUtil::SetColor(FTerminalUtil::COLOR_GRAY);
			fputs("-------------", stdout);

			int PanOffset = VoicePan + 3 + 13;
			FTerminalUtil::SetColor(FTerminalUtil::COLOR_DWHITE);
			FTerminalUtil::SetCursorPosition(Column + PanOffset, Row);
			fputs(":", stdout);

			m_LastPrintedPan[iTrack] = VoicePan;
		}
	}

	FTerminalUtil::Flush();
}

// Main entry
int main(int nArgs, char** ppArgs)
{
	XMoudlePlayer ModulePlayer;
	return ModulePlayer.Main(nArgs, ppArgs);
}
