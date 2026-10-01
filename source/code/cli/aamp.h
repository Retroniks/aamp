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

class FAudioDriver;
class FFileLogger;
class ASongFileRenderer;

// ----------------------------------------------------------------
// Class:		AMoudlePlayerConsoleApp
// Description:	N/A
// ----------------------------------------------------------------
class AMoudlePlayerConsoleApp : public FConsoleApplication
{
	F_CLASS_DECLARE(AMoudlePlayerConsoleApp, FConsoleApplication);

public:
	AMoudlePlayerConsoleApp() = default;
	~AMoudlePlayerConsoleApp();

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
	// Render every module in the playlist to a wav file in the directory
	int RenderFiles(const FString& Directory, ASongFileRenderer& rRenderer, bool bOverwrite);

private:
	static void RenderingThreadMain(FThread*, void*);

	FCommandLine m_CommandLine;
	FUniquePtr<FFileLogger> m_FileLogger;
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
