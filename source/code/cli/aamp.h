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
// Class:		AMoudlePlayerConsoleApp
// Description:	N/A
// ----------------------------------------------------------------
class AMoudlePlayerConsoleApp : public FConsoleApplication
{
	F_CLASS_DECLARE(AMoudlePlayerConsoleApp, FConsoleApplication);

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
	AMoudlePlayerConsoleApp() = default;
	~AMoudlePlayerConsoleApp();

	// Parse the command line, load the playlist then run a test or render mode or start the audio driver and playback
	virtual int Initialize(int nArgs, const char** ppArgs) override;
	// Stop the rendering thread and release the player and the audio driver
	virtual void Finalize() override;
	// Handle the playlist navigation, find and playback keys
	virtual void OnInputEvent(const FInputState&, const FInputEvent&) override;
	// Redraw the whole screen when the console size changes
	virtual void OnSystemMessage(const FSystemMessage&) override;

private:
	// Parse the command line into the options and print the usage if it is not valid
	bool ParseCommandLine(int nArgs, const char** ppArgs, LOptions& rOptions);
	// Print the usage with the supported file formats and the switches
	void PrintUsage(bool bPrintHeading);
	// Open the log file of the log switch and add it to the log
	bool OpenLogFile();
	// Load the playlist from the options and shuffle it if requested, returns false if it is empty
	bool LoadPlaylist(const LOptions& Options);
	// Create the audio driver and the limiter of the master submix
	bool CreateAudioDriver(int SampleRate);
	// Create the audio player from the switches
	void CreatePlayer(FModuleLoopMode LoopMode);

	// Load and play the playing song of the playlist
	bool PlaySong();
	// Play the first song that loads
	bool PlayFirstSong();
	// Play the next song that loads
	bool PlayNextSong();

	// Print the program heading or the end screen and optionally clear the screen first
	void PrintHeading(bool bEndScreen, bool bClearScreen);
	// Print the visible part of the playlist with the load status of each song
	void PrintPlaylist();
	// Print the playback state and the channels
	void PrintPlayback();

	// Play every module in the playlist and compare the player state with the stored regression logs
	int RunRegressionTests();
	// Load every module in the playlist without playing it and report the result, optionally with the song sections
	int RunLoadTests(bool bPrintSections);
	// Render every module in the playlist to a wav file in the directory, several at a time
	int RenderFiles(const FString& Directory, const LOptions& Options);

	// Print the playback at a fixed rate and start the next song when the current one ends
	static void RenderingThreadMain(FThread*, void*);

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

	FThread m_RenderingThread;
	FMutex m_RenderingMutex;

	int m_aLastPrintedPan[32] = {};
	int m_aLastPrintedVolume[32] = {};

	bool m_bRenderPlaybackFrame = false;
	bool m_bFinding = false;
};
