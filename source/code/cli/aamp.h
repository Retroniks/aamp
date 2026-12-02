// ----------------------------------------------------------------
// File: aamp.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/concurrency/thread.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/text/commandline.h>
#include <framework/consoleapp/consoleapplication.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include "../common/playlist.h"
#include "../common/starred.h"

class FAudioDriver;
class FFileLogger;

// ----------------------------------------------------------------
// Class:		AModulePlayerConsoleApp
// Description:	N/A
// ----------------------------------------------------------------
class AModulePlayerConsoleApp : public FConsoleApplication
{
	F_CLASS_DECLARE(AModulePlayerConsoleApp, FConsoleApplication);

	struct LOptions
	{
		FArray<FStaticString> m_Arguments;
		float32 m_NormalizeLUFS = 0.0f;
		float32 m_LimiterCeilingDB = 0.0f;
		int32 m_SampleRate = 0;
		FModuleLoopMode m_LoopMode = FModuleLoopMode::NEVER;
		bool m_bNormalize = false;
		bool m_bLoadStarred = false;
		bool m_bLoadPlaylist = false;
	};

public:
	AModulePlayerConsoleApp() = default;
	~AModulePlayerConsoleApp();

	// Initialize module player console application
	virtual int Initialize(int nArgs, const char** ppArgs) override;
	// Finalize module player console application
	virtual void Finalize() override;
	// Handle the playlist navigation, find and playback keys
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) override;
	// Redraw whole screen when the console size changes
	virtual void OnSystemMessage(const FSystemMessage&) override;

private:
	// Parse command line into options and print usage if it is not valid
	bool ParseCommandLine(int nArgs, const char** ppArgs, LOptions& rOptions);
	// Print usage with supported file formats and switches
	void PrintUsage(bool bPrintHeading);
	// Open log file of log switch and add it to the log
	bool OpenLogFile();
	// Load playlist from the options and shuffle it if requested, returns false if it is empty
	bool LoadPlaylist(const LOptions& Options);
	// Create audio driver and limiter of the master submix
	bool CreateAudioDriver(int SampleRate);
	// Create audio player from the switches
	void CreatePlayer(FModuleLoopMode LoopMode);

	// Play current song in the playlist
	bool PlaySong();
	// Play first song in the playlist
	bool PlayFirstSong();
	// Play next song in the playlist
	bool PlayNextSong();

	// Print program heading or end screen and optionally clear the screen first
	void PrintHeading(bool bEndScreen, bool bClearScreen);
	// Print visible part of the playlist with load status of each song
	void PrintPlaylist();
	// Print playback state and channels
	void PrintPlayback();

	// Play every module in the playlist and compare player state with stored regression logs
	int RunRegressionTests();
	// Load every module in the playlist without playing it and report result, optionally with sections
	int RunLoadTests(bool bPrintSections);
	// Render every module in the playlist to WAV files, several at a time
	int RenderFiles(const FString& Directory, const LOptions& Options);

	// Print playback at a fixed rate and start next song when the current one ends
	static void RenderThreadMain(FThread*, void*);

private:
	FCommandLine m_CommandLine;
	FUniquePtr<FFileLogger> m_FileLogger;
	FPath m_WorkingDirectory;
	APlaylist m_Playlist;
	AStarredSongs m_Starred;

	FSharedPtr<FAudioDriver> m_AudioDriver;
	FUniquePtr<FModuleAudioPlayer> m_Player;
	FModuleVisFrame m_FrameVis;
	FUniquePtr<FModuleSong> m_Song;
	FModuleInfo m_Info;
	FModulePreferences m_ModulePreferences;
	FString m_FindFilter;

	FThread m_RenderThread;
	FMutex m_RenderMutex;

	int m_aLastPrintedPan[32] = {};
	int m_aLastPrintedVolume[32] = {};

	bool m_bRenderPlaybackFrame = false;
	bool m_bFinding = false;
};
