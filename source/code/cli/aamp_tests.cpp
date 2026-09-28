// ----------------------------------------------------------------
// File: aamp_tests.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/log/threadlogger.h>
#include <framework/base/time/timer.h>
#include <framework/base/system/system.h>
#include <framework/base/io/filestream.h>
#include <framework/base/io/streamutil.h>
#include <framework/base/container/hashmap.h>
#include "../common/songreaderutil.h"
#include "aamp.h"

// ----------------------------------------------------------------
// Function:	RunRegressionTests
// Description:	N/A
// ----------------------------------------------------------------
int AMoudlePlayerConsoleApp::RunRegressionTests()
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
		FLog::Print("> [");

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

		// Abort if user requested break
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
int AMoudlePlayerConsoleApp::RunLoadTests()
{
	FModuleInfo Info;
	FModuleSong Song;
	FModulePreferences Preferences;

	ASongReaderUtil SongReaderUtil;
	FHashMap<FString, int> FormatToCount;
	FTimer Timer;

	int nFailed = 0;
	int nLoadedWithErrors = 0;
	int nWarnings = 0;
	int nErrors = 0;

	// Start load timer
	Timer.Start();

	for (int i = 0; i < m_Playlist.GetNum(); i++)
	{
		const int Progress = 100 * (i + 1) / m_Playlist.GetNum();
		const FPath& Filename = m_Playlist.GetSong(i);

		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("> %3d%% [", Progress);

		// Load
		bool bLoaded = false;
		FThreadLogger LoadLog(FThreadLogger::SUPRESS_INFO | FThreadLogger::SUPRESS_WARNING | FThreadLogger::SUPRESS_ERROR);
		{
			FScopeLogger ScopeLogger(&LoadLog);
			FUniquePtr<FReader> Reader = SongReaderUtil.Open(Filename);
			if (Reader != nullptr)
				bLoaded = Song.Load(*Reader, Preferences, &Info);
			else
				FLog::Error("Failed to open file");
		}

		const bool bAnyErrors = LoadLog.GetNumErrors() > 0;
		const bool bAnyWarnings = LoadLog.GetNumWarnings() > 0;

		nWarnings += LoadLog.GetNumWarnings();
		nErrors += LoadLog.GetNumErrors();

		if (bLoaded)
		{
			if (!F_VERIFY_MSG(!bAnyErrors, "Loader returned true but with errors"))
			{
				SetCursorColor(FAnsiColor::RED);
				nLoadedWithErrors++;

				FLog::Print("ERROR");
			}
			else
			{
				if (bAnyWarnings)
					SetCursorColor(FAnsiColor::DYELLOW);
				else
					SetCursorColor(FAnsiColor::GREEN);

				FLog::Print("PASS");
			}

			FormatToCount[Info.m_Format]++;
		}
		else
		{
			SetCursorColor(FAnsiColor::RED);
			FLog::Print("FAIL");
			nFailed++;
		}

		SetCursorColor(FAnsiColor::DWHITE);
		FLog::Print("] %s\n", Filename.GetPtr());

		// Print load log if any errors or warnings, line by line since a print is truncated at 4096 chars
		if (bAnyErrors || bAnyWarnings)
		{
			const FString& Log = LoadLog.GetLog();
			FString Line;
			int iStart = 0;

			while (Log.GetSubstringBySeparator(iStart, '\n', Line))
				FLog::Print("%s\n", Line.GetPtr());
		}

		// Abort if user requested break
		if (FSystem::IsBreakRequested())
		{
			FLog::Print("Interrupted\n");
			return 1;
		}
	}

	// Stop load timer
	Timer.Stop();

	// Print summary
	FLog::Print("\n");
	FLog::Print("Load test finished in %s:\n", FStringTools::FormatDurationAutomatic(Timer.GetElapsed()).GetPtr());

	for (auto It = FormatToCount.GetIterator(); It.IsValid(); ++It)
		FLog::Print("  %s: %d loaded\n", It.GetKey().GetPtr(), *It);

	FLog::Print("  %d failed\n", nFailed);
	FLog::Print("  %d loaded with errors\n", nLoadedWithErrors);
	FLog::Print("  %d warnings logged\n", nWarnings);
	FLog::Print("  %d errors logged\n", nErrors);

	if (nLoadedWithErrors > 0)
		return 2;
	if (nFailed > 0)
		return 1;

	return 0;
}
