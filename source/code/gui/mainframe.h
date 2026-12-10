// ----------------------------------------------------------------
// File: mainframe.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/layout/ui_filllayout.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/base/time/time.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/mod/replayer/mod_replayer.h>
#include "../common/playlist.h"
#include "../common/starred.h"
#include "sectionjob.h"
#include "songwidgetcache.h"

class FLabel;
class FSlider;
class FTextBox;
class FListView;
class FTabLayout;
class FPopupWindow;
class FWidget_Brush;
class FSelectableWidgetGroup;
class FAudioDecoderVoice;
class FModuleAudioPlayer;
class FGpuContext;
class FGpuGeometry;
class FRenderContext;
class FStepInfo;
class APatternView;
class ASectionWidget;
class APlaylistSongWidget;
class AModulePlayerGuiApp;
class FLayerLayout;
struct ARenderWavParams;

// ----------------------------------------------------------------
// Class:		AMainFrame
// Description:	N/A
// ----------------------------------------------------------------
class AMainFrame : public FFillLayout
{
	F_CLASS_DECLARE(AMainFrame, FFillLayout);

	// Play state of a playlist item
	enum class LPlayState
	{
		NONE,
		STOPPED,
		PLAYING
	};

public:
	AMainFrame();
	~AMainFrame();

	// Set up widget
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Paint this widget
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;
	// Handle a file dropped by the OS
	virtual bool OnSystemDropFile(const FPath&) override;
	// Handle a key that is not text input, returns true if handled
	virtual bool OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&) override;
	// Returns the event handler if any
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Initialize with application pointer
	void Initialize(AModulePlayerGuiApp* pApp);
	// Update playback state once per frame
	void UpdateApp(const FStepInfo&);

	// Attach audio driver and player
	void OnInitializeAudio(FAudioDriver* pAudioDriver, FModuleAudioPlayer* pPlayer, FAudioDecoderVoice* pDecoderVoice, const FString& ApiName);
	// Show GPU info
	void OnInitializeGPU(FGpuContext* pGpuContext);
	// Release GPU resources
	void OnShutdownGPU();
	// Stop and detach audio
	void OnShutdownAudio();
	// Render off-screen passes
	void RenderOffscreen(FRenderContext* pRC, int iPass, const FGpuGeometry* pUnitQuad);

	// Show the reduced volume after clipping
	void NotifyAudioClipping(float32 NewVolume);

	// Set playlist directory levels to display
	void SetDisplayDirectoryLevels(int nLevels);
	// Set default open path
	void SetDefaultOpenPath(const FString& Path ) { m_DefaultOpenPath = FPath::ConstructDirectory(Path); }
	// Returns the default open path
	const FString& GetDefaultOpenPath() const { return m_DefaultOpenPath; }
	// Returns the playlist
	const APlaylist& GetPlaylist() const { return m_Playlist; }
	// Returns the pattern view
	APatternView* GetPatternView() const { return m_PatternView.GetPtr(); }

private:
	void ClearFilter();
	void RefreshSongWidgets();
	void RefreshPlaylistWidget();
	void RefreshSectionWidgets(const FModuleState& State);
	void ClearSectionWidget();

	void OpenPopup(const FString&);
	void ClosePopup();
	void ShowMessage(const FString& Caption, const FString& Message);
	void ShowWelcomeScreen();

	void SetItemPlayState(const FSharedPtr<APlaylistSongWidget>&, LPlayState State);
	void SetItemStarred(const FSharedPtr<APlaylistSongWidget>&, bool bStarred);
	FSharedPtr<APlaylistSongWidget> GetPlayingListItem();

	void OpenDirectory(const FPath& Path, bool bAppend);
	bool OpenFiles(const FArray<FPath>& Paths, bool bAppend);
	bool BrowseDirectory(FUserInterface* pUI, bool bAppend);
	bool BrowseFiles(FUserInterface* pUI, bool bAppend);
	void RemoveSelected();
	void FocusPlaylist();
	bool RenderWavFiles(FUserInterface* pUI, const ARenderWavParams& Settings, const FArray<FPath>& Songs, const FArray<FPath>& OutputFilenames, int& rnRendered, int& rnFailed);
	bool TakeScreenshot();

	void Play(bool bScrollTo);
	void Stop();
	void Pause();
	void Next();
	void Previous();
	bool CanSeekRow() const;
	void SeekRow(int nRows);

	bool IsPlaying() { return m_bPlaying; }
	bool IsPaused() { return m_bPaused; }
	bool IsStarred() { return m_bStarred; }

	bool Event_Playlist_Open(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_OpenDirectory(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_OpenStarred(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_Add(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_AddDirectory(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_SaveAs(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_SaveFilteredAs(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_Clear(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_RemoveSelected(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_Shuffle(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_SortByName(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_SortByFormat(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_ExportZip(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Playlist_RenderWav(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Help_FileFormats(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Help_About(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_FilterClear(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_FilterType(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Play(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Pause(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Stop(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Previous(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Next(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Star(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_OnPreferencesCreated(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_OnPreferencesRestored(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_OnGpuDriverChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_DropFile(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_ScreenshotTaken(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_ChangeVolume(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_ChangePosition(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_ChangeSection(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	AModulePlayerGuiApp* m_pApp = nullptr;
	FWidgetEventHandler m_EventHandler;
	FSharedPtr<APatternView> m_PatternView;
	FSharedPtr<FSelectableWidgetGroup> m_PlaylistSelectionGroup;
	FSharedPtr<FPopupWindow> m_Popup;
	FSharedPtr<FTabLayout> m_TabLayout;
	FSharedPtr<FLayerLayout> m_LayerLayout;
	FSharedPtr<FTextBox> m_PlaylistFilterWidget;
	FSharedPtr<FTextBox> m_PlaybackInfoWidget;
	FSharedPtr<FTextBox> m_AudioDeviceInfoWidget;
	FSharedPtr<FTextBox> m_GPUDeviceInfoWidget;
	FSharedPtr<FTextBox> m_TrackerNameWidget;
	FSharedPtr<FTextBox> m_ModuleNameWidget;
	FSharedPtr<FListView> m_PlaylistWidget;
	FSharedPtr<FListView> m_DetailsWidget;
	FSharedPtr<FListView> m_InstrumentsWidget;
	FSharedPtr<FSlider> m_VolumeWidget;
	FSharedPtr<FSlider> m_PositionWidget;
	FSharedPtr<ASectionWidget> m_SectionWidget;
	FSharedPtr<FWidget_Brush> m_VolumeIconWidget;
	FSharedPtr<FLabel> m_CommentWidget;
	APlaylist m_Playlist;
	ASongWidgetCache m_SongWidgetCache;
	AStarredSongs m_Starred;

	FAudioDriver* m_pAudioDriver = nullptr;
	FAudioDecoderVoice* m_pDecoderVoice = nullptr;
	FModuleAudioPlayer* m_pPlayer = nullptr;
	FUniquePtr<FModuleSong> m_Song;
	FModuleInfo m_Info;
	FTime m_LastClipTime;

	FMutex m_OpenMutex;

	FPath m_LastSongPath;
	FPath m_DefaultOpenPath;
	fint m_LastSongSize = 0;

	bool m_bPlaying = false;
	bool m_bPaused = false;
	bool m_bStarred = false;

	ASectionJob m_SectionJob;
	FJobHandle m_hSectionJob;
	FModuleSections m_Sections;
};
