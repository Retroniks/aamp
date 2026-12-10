// ----------------------------------------------------------------
// File: mainframe.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/concurrency/threadpool.h>
#include <framework/base/platform/platform.h>
#include <framework/base/platform/filesystem.h>
#include <framework/base/system/system.h>
#include <framework/base/io/archive.h>
#include <framework/base/io/memorystream.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/input/inputdrv.h>
#include <framework/audio/base/mixer/mixer.h>
#include <framework/audio/mod/mod_audioplayer.h>
#include <framework/ui/ui.h>
#include <framework/ui/ui_stylesheet.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/widget/ui_label.h>
#include <framework/ui/widget/ui_button.h>
#include <framework/ui/widget/ui_textbox.h>
#include <framework/ui/widget/ui_listview.h>
#include <framework/ui/widget/ui_listwidgets.h>
#include <framework/ui/widget/ui_slider.h>
#include <framework/ui/widget/ui_widget_brush.h>
#include <framework/ui/layout/ui_tablayout.h>
#include <framework/ui/layout/ui_flowlayout.h>
#include <framework/ui/extended/ui_messagebox.h>
#include <framework/ui/extended/ui_diskbrowser.h>
#include <framework/graphics/text/textprocessor.h>
#include <framework/graphics/gpu/gpu_context.h>
#include "../common/common.h"
#include "../common/songarchiveloader.h"
#include "../common/songfilerenderer.h"
#include "patternview.h"
#include "sectionwidget.h"
#include "playlistsongwidget.h"
#include "mainframe.h"
#include "about.h"
#include "fileformatsdialog.h"
#include "renderwavdialog.h"
#include "renderwavprogress.h"
#include "aamp.h"

F_CLASS_REGISTER(AMainFrame);

constexpr FStaticString PLAYLIST_LAST = "save:/last.m3u";
constexpr FStaticString DEMO_SONGS_PATH = "demosongs.zip";

constexpr int ICON_INDEX_PLAYING = 0;
constexpr int ICON_INDEX_STARRED = 1;

// ----------------------------------------------------------------
// Function:	AMainFrame
// Description:	N/A
// ----------------------------------------------------------------
AMainFrame::AMainFrame()
{
	m_EventHandler.Register("MainFrame.Playlist:Open", FDelegateFactory::Create<&LThisClass::Event_Playlist_Open>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:OpenDirectory", FDelegateFactory::Create<&LThisClass::Event_Playlist_OpenDirectory>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:OpenStarred", FDelegateFactory::Create<&LThisClass::Event_Playlist_OpenStarred>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:Add", FDelegateFactory::Create<&LThisClass::Event_Playlist_Add>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:AddDirectory", FDelegateFactory::Create<&LThisClass::Event_Playlist_AddDirectory>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:SaveAs", FDelegateFactory::Create<&LThisClass::Event_Playlist_SaveAs>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:SaveFilteredAs", FDelegateFactory::Create<&LThisClass::Event_Playlist_SaveFilteredAs>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:Clear", FDelegateFactory::Create<&LThisClass::Event_Playlist_Clear>(this));
	m_EventHandler.Register("MainFrame.Playlist:RemoveSelected", FDelegateFactory::Create<&LThisClass::Event_Playlist_RemoveSelected>(this));
	m_EventHandler.Register("MainFrame.Playlist:Shuffle", FDelegateFactory::Create<&LThisClass::Event_Playlist_Shuffle>(this));
	m_EventHandler.Register("MainFrame.Playlist:SortByName", FDelegateFactory::Create<&LThisClass::Event_Playlist_SortByName>(this));
	m_EventHandler.Register("MainFrame.Playlist:SortByFormat", FDelegateFactory::Create<&LThisClass::Event_Playlist_SortByFormat>(this));
	m_EventHandler.Register("MainFrame.Playlist:ExportZip", FDelegateFactory::Create<&LThisClass::Event_Playlist_ExportZip>(this), true);
	m_EventHandler.Register("MainFrame.Playlist:RenderWav", FDelegateFactory::Create<&LThisClass::Event_Playlist_RenderWav>(this), true);
	m_EventHandler.Register("MainFrame.Help:FileFormats", FDelegateFactory::Create<&LThisClass::Event_Help_FileFormats>(this), true);
	m_EventHandler.Register("MainFrame.Help:About", FDelegateFactory::Create<&LThisClass::Event_Help_About>(this));
	m_EventHandler.Register("MainFrame.PlaylistFilter:Clear", FDelegateFactory::Create<&LThisClass::Event_FilterClear>(this));
	m_EventHandler.Register("MainFrame.PlaylistFilter:Type", FDelegateFactory::Create<&LThisClass::Event_FilterType>(this));
	m_EventHandler.Register("MainFrame:Play", FDelegateFactory::Create<&LThisClass::Event_Play>(this));
	m_EventHandler.Register("MainFrame:Pause", FDelegateFactory::Create<&LThisClass::Event_Pause>(this));
	m_EventHandler.Register("MainFrame:Stop", FDelegateFactory::Create<&LThisClass::Event_Stop>(this));
	m_EventHandler.Register("MainFrame:Previous", FDelegateFactory::Create<&LThisClass::Event_Previous>(this));
	m_EventHandler.Register("MainFrame:Next", FDelegateFactory::Create<&LThisClass::Event_Next>(this));
	m_EventHandler.Register("MainFrame:Star", FDelegateFactory::Create<&LThisClass::Event_Star>(this));
	m_EventHandler.Register("MainFrame:OnPreferencesCreated", FDelegateFactory::Create<&LThisClass::Event_OnPreferencesCreated>(this), true);
	m_EventHandler.Register("MainFrame:OnPreferencesRestored", FDelegateFactory::Create<&LThisClass::Event_OnPreferencesRestored>(this), true);
	m_EventHandler.Register("MainFrame:OnGpuDriverChanged", FDelegateFactory::Create<&LThisClass::Event_OnGpuDriverChanged>(this), true);
	m_EventHandler.Register("MainFrame:DropFile", FDelegateFactory::Create<&LThisClass::Event_DropFile>(this), true);
	m_EventHandler.Register("MainFrame:ScreenshotTaken", FDelegateFactory::Create<&LThisClass::Event_ScreenshotTaken>(this), true);
	m_EventHandler.Register("MainFrame:ChangeVolume", FDelegateFactory::Create<&LThisClass::Event_ChangeVolume>(this));
	m_EventHandler.Register("MainFrame:ChangePosition", FDelegateFactory::Create<&LThisClass::Event_ChangePosition>(this));
	m_EventHandler.Register("SectionWidget:OnChangeSection", FDelegateFactory::Create<&LThisClass::Event_ChangeSection>(this));

	// Load last playlist
	m_Playlist.LoadM3U(PLAYLIST_LAST);
}

// ----------------------------------------------------------------
// Function:	~AMainFrame
// Description:	N/A
// ----------------------------------------------------------------
AMainFrame::~AMainFrame()
{
	// Smoke test must not change what the user has saved
	if (m_pApp == nullptr || !m_pApp->IsSmokeTest())
		m_Playlist.SaveM3U(PLAYLIST_LAST, false);
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_PlaylistSelectionGroup = FindChildChecked("MainFrame.PlaylistSelectionGroup");
	m_PlaylistFilterWidget = FindChildChecked("MainFrame.PlaylistFilter");
	m_PlaybackInfoWidget = FindChildChecked("MainFrame.PlaybackInfo");
	m_AudioDeviceInfoWidget = FindChildChecked("MainFrame.AudioDeviceInfo");
	m_GPUDeviceInfoWidget = FindChildChecked("MainFrame.GPUDeviceInfo");
	m_InstrumentsWidget = FindChildChecked("MainFrame.Instruments");
	m_TrackerNameWidget = FindChildChecked("MainFrame.TrackerName");
	m_VolumeIconWidget = FindChildChecked("MainFrame.VolumeIcon");
	m_ModuleNameWidget = FindChildChecked("MainFrame.ModuleName");
	m_PlaylistWidget = FindChildChecked("MainFrame.Playlist");
	m_DetailsWidget = FindChildChecked("MainFrame.Details");
	m_CommentWidget = FindChildChecked("MainFrame.Comment");
	m_VolumeWidget = FindChildChecked("MainFrame.VolumeSlider");
	m_PositionWidget = FindChildChecked("MainFrame.PositionSlider");
	m_SectionWidget = FindChildChecked("MainFrame.Sections");
	m_PatternView = FindChildChecked("MainFrame.PatternView");
	m_TabLayout = FindChildChecked("MainFrame.TabLayout");
	m_LayerLayout = FindChildChecked("MainFrame.LayerLayout");

	m_SectionWidget->SetHidden(true);

	FSharedPtr<FButton> PlayButton = FindChildChecked("MainFrame.Play");
	PlayButton->m_IsTogglePressed = FDelegateFactory::Create<&LThisClass::IsPlaying>( GetThis() );

	FSharedPtr<FButton> PauseButton = FindChildChecked("MainFrame.Pause");
	PauseButton->m_IsTogglePressed = FDelegateFactory::Create<&LThisClass::IsPaused>( GetThis() );

	FSharedPtr<FButton> StarButton = FindChildChecked("MainFrame.Star");
	StarButton->m_IsTogglePressed = FDelegateFactory::Create<&LThisClass::IsStarred>( GetThis() );

	return true;
}

// ----------------------------------------------------------------
// Function:	Paint
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const
{
	const auto TimeSinceLastClip = float32((FPlatform::GetMonotonicTime() - m_LastClipTime).ToSecondsF64()) * 0.25f;
	if (TimeSinceLastClip < 1.0f)
	{
		const FColor128Linear ClipColorLinear = FColorTransfer::ToLinear(pStyleSheet->GetColor("ClipWarning"));
		const FColor128Linear WhiteLinear = FColorTransfer::ToLinear(F_COLOR_WHITE);
		const FColor32 ClipColor = FColorTransfer::ToSRGB8(FMath::Lerp(ClipColorLinear, WhiteLinear, TimeSinceLastClip));
		m_VolumeIconWidget->SetColor(ClipColor);
	}
	else
	{
		m_VolumeIconWidget->SetColor(F_COLOR_WHITE);
	}

	LSuperClass::Paint(pStyleSheet, pCanvas, Rect, PaintFlags);
}

// ----------------------------------------------------------------
// Function:	OnSystemDropFile
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::OnSystemDropFile(const FPath& Path)
{
	InvokeEvent("MainFrame:DropFile", new FWidgetEvent_Parameter<FPath>(Path));
	return true;
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::OnKeyboardScanCode(const FInputState& State, const FInputEvent& Event, const FInputEventScanCode& ScanCodeEvent)
{
	if (ScanCodeEvent.IsPress())
	{
		const bool bCtrl = State.IsDown(F_INPUT_KEY_LCTRL);

		switch (Event.GetScanCodeEvent().GetScanCode())
		{
		case F_INPUT_KEY_F:
			if (bCtrl)
				GetUserInterface()->SetFocusedWidget(m_PlaylistFilterWidget);
			break;
		case F_INPUT_KEY_S:
			if (bCtrl)
			{
				m_Playlist.Shuffle();
				RefreshPlaylistWidget();
			}
			break;
		case F_INPUT_KEY_N:
			if (bCtrl)
				Next();
			break;
		case F_INPUT_KEY_P:
			if (bCtrl)
				Previous();
			break;
		case F_INPUT_KEY_SPACE:
			Pause();
			break;
		case F_INPUT_KEY_UP:
		case F_INPUT_KEY_DOWN:
			if (CanSeekRow())
				SeekRow(Event.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_UP ? -1 : 1);
			return true;
		case F_INPUT_KEY_F1:
		case F_INPUT_KEY_F2:
		case F_INPUT_KEY_F3:
		case F_INPUT_KEY_F4:
			m_TabLayout->SetActiveTab(int(Event.GetScanCodeEvent().GetScanCode()) - int(F_INPUT_KEY_F1));
			break;
		case F_INPUT_KEY_F12:
			TakeScreenshot();
			break;
		case F_INPUT_KEY_DELETE:
			RemoveSelected();
			break;
		default:
			break;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::Initialize(AModulePlayerGuiApp* pApp)
{
	m_pApp = pApp;

	// Restore playlist settings from preferences
	const FPropertyMapStringKey& Preferences = pApp->GetPreferences();
	m_Playlist.SetDisplayDirectoryLevels(Preferences.ReturnPropertyValue<int>("DirectoryLevels", 1));
	m_Playlist.SetPlayingSong(FPath::ConstructFilename(Preferences.ReturnPropertyValue<FString>("PlayingSong", "")));
	m_Playlist.Filter(Preferences.ReturnPropertyValue<FString>("PlaylistFilter", ""));
	m_PlaylistFilterWidget->SetText(m_Playlist.GetFilter());

	// Refresh UI
	RefreshPlaylistWidget();
}

// ----------------------------------------------------------------
// Function:	UpdateApp
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::UpdateApp(const FStepInfo& StepInfo)
{
	if (m_pAudioDriver)
	{
		if (m_bPlaying && !m_pPlayer->IsPlaying() && !m_pDecoderVoice->IsPlaying())
			Next();

		m_PatternView->UpdatePlayerState(StepInfo);

		if (m_pPlayer->IsPlaying())
		{
			const FModuleState& State = m_PatternView->GetState();

			const char* pReplayerString = "";
			switch (m_pPlayer->GetSong()->GetTracker())
			{
				case FModuleTracker::PROTRACKER:
					pReplayerString = "PT";
					break;
				case FModuleTracker::SCREAM_TRACKER_3:
					pReplayerString = "ST3";
					break;
				case FModuleTracker::FASTTRACKER_2:
					pReplayerString = "FT2";
					break;
				case FModuleTracker::IMPULSE_TRACKER:
					pReplayerString = "IT";
					break;
				case FModuleTracker::MASI:
				case FModuleTracker::MASI_OLD:
					pReplayerString = "MASI";
					break;
				case FModuleTracker::SCREAM_TRACKER_2:
					pReplayerString = "ST2";
					break;
				case FModuleTracker::MULTI_TRACKER:
					pReplayerString = "MT";
					break;
				case FModuleTracker::COMPOSER_669:
					pReplayerString = "669";
					break;
				case FModuleTracker::POLY_TRACKER:
					pReplayerString = "PTM";
					break;
				case FModuleTracker::DIGITRAKKER:
					pReplayerString = "DT";
					break;
				case FModuleTracker::ULTRA_TRACKER:
					pReplayerString = "UT";
					break;
				case FModuleTracker::X_TRACKER:
					pReplayerString = "XT";
					break;
				default:
					F_ASSERT(false);
			}

			m_PlaybackInfoWidget->SetText(FStringFormat(
				"Order:%.2i/%.2i Pattern:%.2i/%.2i Speed:%.02X BPM:%i Replayer:%s",
				State.GetOrder(), m_Song->GetNumOrders() - 1,
				State.GetPattern(), m_Song->GetNumPatterns() - 1,
				State.GetSpeed(), State.GetTempo(),
				pReplayerString
			));

			RefreshSectionWidgets(State);
		}
		else
		{
			ClearSectionWidget();

			if (m_pDecoderVoice->IsPlaying())
			{
				m_PositionWidget->SetDisabled(false);
				m_PositionWidget->SetValue(m_pDecoderVoice->GetNormalizedPosition(), false);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	OnInitializeAudio
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::OnInitializeAudio(FAudioDriver* pAudioDriver, FModuleAudioPlayer* pPlayer, FAudioDecoderVoice* pDecoderVoice, const FString& ApiName)
{
	m_pAudioDriver = pAudioDriver;
	m_pPlayer = pPlayer;
	m_pDecoderVoice = pDecoderVoice;

	m_PatternView->Initialize(m_pAudioDriver, m_pPlayer, &m_Info);

	// Strip "FAudioDriver_" prefix to get friendly driver name
	const FString ClassName = m_pAudioDriver->GetClassName();
	const FString Prefix("FAudioDriver_");
	const FString FriendlyName = ClassName.BeginsWith(Prefix, true) ? ClassName.GetSubstring(Prefix.GetLength()) : ClassName;
	const int SampleRate = m_pAudioDriver->GetMixer().GetMixInfo().m_SampleRate;

	if (!ApiName.IsEmpty())
		m_AudioDeviceInfoWidget->SetText(FStringFormat("Audio: %s (%s) %i Hz", FriendlyName.GetPtr(), ApiName.GetPtr(), SampleRate));
	else
		m_AudioDeviceInfoWidget->SetText(FStringFormat("Audio: %s %i Hz", FriendlyName.GetPtr(), SampleRate));
}

// ----------------------------------------------------------------
// Function:	OnInitializeGPU
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::OnInitializeGPU(FGpuContext* pGpuContext)
{
	m_GPUDeviceInfoWidget->SetText(FStringFormat("Video: %s (%s)", pGpuContext->GetInfo().m_DisplayName.GetPtr(), pGpuContext->GetInfo().m_DeviceName.GetPtr()));
}

// ----------------------------------------------------------------
// Function:	OnShutdownGPU
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::OnShutdownGPU()
{
	m_PatternView->ReleaseGpuResources();
}

// ----------------------------------------------------------------
// Function:	OnShutdownAudio
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::OnShutdownAudio()
{
	Stop();

	m_pAudioDriver = nullptr;
	m_pPlayer = nullptr;
	m_pDecoderVoice = nullptr;

	m_PatternView->Finalize();

	m_AudioDeviceInfoWidget->SetText("");
}

// ----------------------------------------------------------------
// Function:	RenderOffscreen
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::RenderOffscreen(FRenderContext* pRC, int iPass, const FGpuGeometry* pUnitQuad)
{
	m_PatternView->RenderOffscreen(pRC, iPass, pUnitQuad);
}

// ----------------------------------------------------------------
// Function:	NotifyAudioClipping
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::NotifyAudioClipping(float32 NewVolume)
{
	m_LastClipTime = FPlatform::GetMonotonicTime();

	m_VolumeWidget->SetValue(NewVolume, false);
	m_VolumeIconWidget->Repaint();
}

// ----------------------------------------------------------------
// Function:	SetDisplayDirectoryLevels
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::SetDisplayDirectoryLevels(int nLevels)
{
	if (nLevels != m_Playlist.GetDisplayDirectoryLevels())
	{
		m_Playlist.SetDisplayDirectoryLevels(nLevels);
		RefreshPlaylistWidget();
	}
}

// ----------------------------------------------------------------
// Function:	ClearFilter
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::ClearFilter()
{
	GetUserInterface()->LockMutex();
	m_PlaylistFilterWidget->SetText("");
	GetUserInterface()->UnlockMutex();

	m_Playlist.Filter("");
}

// ----------------------------------------------------------------
// Function:	RefreshSongWidgets
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::RefreshSongWidgets()
{
	const auto AddDetail = [this](const FString& Key, const FString& Value)
	{
		FSharedPtr<FLabel> KeyLabel = New<FLabel>();
		FSharedPtr<FLabel> ValueLabel = New<FLabel>();
		FSharedPtr<FFlowLayoutHorizontal> Layout = New<FFlowLayoutHorizontal>();

		KeyLabel->SetText(Key);
		KeyLabel->SetStyle("MainFrame.Details.Key");

		ValueLabel->SetText(Value);
		ValueLabel->SetStyle("MainFrame.Details.Value");

		Layout->AddChild(KeyLabel);
		Layout->AddChild(ValueLabel);

		m_DetailsWidget->AddListItem(Layout);
	};

	GetUserInterface()->LockMutex();

	m_PatternView->Initialize(m_pAudioDriver, m_pPlayer, &m_Info);
	m_CommentWidget->SetText(m_Info.m_Comment);
	m_ModuleNameWidget->SetText(m_Info.m_Name);
	m_TrackerNameWidget->SetText(m_Info.m_TrackerName);
	m_PlaybackInfoWidget->SetText("");
	m_DetailsWidget->ClearList();
	m_InstrumentsWidget->ClearList();

	FString DateString = FFileSystem::GetLocalFileTime(m_LastSongPath, FFileSystem::LTime::MODIFIED);
	if (DateString.IsEmpty())
		DateString = "N/A";

	FString SizeString = FStringTools::FormatSizeAutomatic(m_LastSongSize);
	if (m_LastSongSize >= 1024)
	{
		SizeString += " (";
		SizeString += FStringTools::FormatThousands(m_LastSongSize);
		SizeString += " B)";
	}

	AddDetail("Directory", m_LastSongPath.GetDirectories().GetPtr());
	AddDetail("Filename", m_LastSongPath.GetFilename().GetPtr());
	AddDetail("Size", SizeString);
	AddDetail("Date", DateString);
	AddDetail("Format", m_Info.m_Format);
	AddDetail("Module Name", m_Info.m_Name);
	AddDetail("Created With", m_Info.m_TrackerName);

	if (m_Song != nullptr)
	{
		AddDetail("Orders", FStringFormat("%i", m_Song->GetNumOrders()));
		AddDetail("Patterns", FStringFormat("%i", m_Song->GetNumPatterns()));
		AddDetail("Channels", FStringFormat("%i", m_Song->GetNumChannels()));
		AddDetail("Instruments", FStringFormat("%i", m_Song->GetNumInstruments()));
	}

	for (int i = 0; i < m_Info.m_InstrumentNames.GetNum(); i++)
	{
		FSharedPtr<FIconStringListWidget> Item = New<FIconStringListWidget>();
		Item->SetText(FStringFormat("%.2X: ", i) + m_Info.m_InstrumentNames[i]);
		Item->SetStyle("MainFrame.InstrumentName");
		m_InstrumentsWidget->AddListItem(Item);
	}

	GetUserInterface()->UnlockMutex();
}

// ----------------------------------------------------------------
// Function:	RefreshPlaylistWidget
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::RefreshPlaylistWidget()
{
	GetUserInterface()->LockMutex();

	// Save selection
	int iSelectedSong = -1;
	{
		const FSharedPtr<APlaylistSongWidget>& Selected = m_PlaylistSelectionGroup->GetFirstSelected();
		if (Selected)
			iSelectedSong = Selected->GetSongIndex();
	}

	const int nSongs = m_Playlist.GetNum();
	const int iPlaying = m_Playlist.GetPlaying();

	m_SongWidgetCache.Sync(m_Playlist);

	FArray<FSharedPtr<FWidget>> Items;
	Items.Reserve(nSongs);

	FSharedPtr<APlaylistSongWidget> SelectedItem;

	for (int i = 0; i < nSongs; i++)
	{
		FSharedPtr<APlaylistSongWidget> Item = m_SongWidgetCache.Get(GetUserInterface(), m_Playlist, i);

		Item->SetOrder(i);

		const bool bStarred = m_Starred.IsStarred(m_Playlist.GetSong(i));
		if (bStarred != Item->GetPrefixIcon(ICON_INDEX_STARRED).IsValidKey())
			SetItemStarred(Item, bStarred);

		const LPlayState PlayState = i != iPlaying ? LPlayState::NONE : m_bPlaying ? LPlayState::PLAYING : LPlayState::STOPPED;
		SetItemPlayState(Item, PlayState);

		if (iSelectedSong != -1 && iSelectedSong == Item->GetSongIndex())
		{
			SelectedItem = Item;
			iSelectedSong = -1;
		}

		Items.PushBack(FMove(Item));
	}

	// Replace items in one go and keep the previous items to release them after unlocking
	m_PlaylistWidget->SwapListItems(Items);

	// Restore selection or clear it when the selected song is filtered out
	if (SelectedItem != nullptr)
		m_PlaylistSelectionGroup->Select(SelectedItem, F_WIDGET_SELECT_MODE_SET, false, false);
	else
		m_PlaylistSelectionGroup->SelectNone(false);

	// Update the filter suffix and usage text
	const FString SongCountSuffix = FStringFormat(" (%s %s)", FStringTools::FormatThousands(nSongs).GetPtr(), nSongs == 1 ? "song" : "songs");
	m_PlaylistFilterWidget->SetSuffix(SongCountSuffix);

	if (nSongs > 0)
		m_PlaylistFilterWidget->SetUsageText("Type to filter" + SongCountSuffix);
	else
		m_PlaylistFilterWidget->SetUsageText("");

	m_PlaylistFilterWidget->Repaint();

	GetUserInterface()->UnlockMutex();

	// Release the previous items
	Items.Clear();
}

// ----------------------------------------------------------------
// Function:	RefreshSectionWidgets
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::RefreshSectionWidgets(const FModuleState& State)
{
	const bool bSectionsChanged = m_hSectionJob.IsValid() && GetUserInterface()->GetThreadPool()->TryWaitJob(m_hSectionJob);
	if (bSectionsChanged)
	{
		m_Sections = FMove(m_SectionJob.GetSections());
		m_hSectionJob.Invalidate();
	}

	FDuration SectionLength;
	FDuration SectionTime;

	const int iSection = m_Sections.FindPlaying(State, SectionTime);
	if (iSection >= 0)
		SectionLength = m_Sections.GetLength(iSection);

	// Time passes the length when an order loops in AUTO loop mode
	const bool bValidLength = SectionLength.IsPositive();
	m_PositionWidget->SetValue(bValidLength ? float32((SectionTime % SectionLength).ToNanosecondsF64() / SectionLength.ToNanosecondsF64()) : 0.0f, false);
	m_PositionWidget->SetDisabled(!bValidLength);

	if (bSectionsChanged || iSection != m_SectionWidget->GetPlayingSection())
	{
		GetUserInterface()->LockMutex();

		if (bSectionsChanged)
			m_SectionWidget->SetSections(m_Sections);
		m_SectionWidget->SetPlayingSection(iSection);

		GetUserInterface()->UnlockMutex();
	}
}

// ----------------------------------------------------------------
// Function:	ClearSectionWidget
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::ClearSectionWidget()
{
	if (!m_SectionWidget->IsHidden())
	{
		GetUserInterface()->LockMutex();
		m_SectionWidget->SetSections(FModuleSections());
		GetUserInterface()->UnlockMutex();
	}
}

// ----------------------------------------------------------------
// Function:	OpenPopup
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::OpenPopup(const FString& Message)
{
	GetUserInterface()->LockMutex();

	m_Popup = GetUserInterface()->InstanceLayout("popup");
	FSafeCast<FLabel>(m_Popup->FindChildChecked("Popup.Message"))->SetText(Message);

	m_Popup->OpenWindow(m_LayerLayout, nullptr, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_MODAL | FLayer::FLAG_DIM_BACKGROUND | FLayer::FLAG_ANIMATE, false);

	GetUserInterface()->UnlockMutex();
}

// ----------------------------------------------------------------
// Function:	ClosePopup
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::ClosePopup()
{
	if (m_Popup)
	{
		GetUserInterface()->LockMutex();
		m_Popup->CloseWindow(FPopupWindow::RETURNCODE_OK);
		m_Popup.Reset();
		GetUserInterface()->UnlockMutex();
	}
}

// ----------------------------------------------------------------
// Function:	ShowMessage
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::ShowMessage(const FString& Caption, const FString& Message)
{
	FMessageBoxParams Parameters;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_Caption = Caption;
	Parameters.m_Message = Message;
	Parameters.m_Options.PushBack("Close");

	FMessageBox::Open(GetUserInterface(), Parameters);
}

// ----------------------------------------------------------------
// Function:	ShowWelcomeScreen
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::ShowWelcomeScreen()
{
	// Load the bundled demo songs on first start
	FPath DemoSongsPath;
	const bool bLoadedDemoSongs = FVirtualFileSystem::GetPhysicalPath(DEMO_SONGS_PATH, DemoSongsPath) && FFileSystem::FileExists(DemoSongsPath) && OpenFiles({ DemoSongsPath }, false);

	// Show welcome message
	FMessageBoxParams Parameters;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_Caption = FStringFormat("Welcome to aamp %s", A_VERSION);
	Parameters.m_Options.PushBack("Continue");

	if (bLoadedDemoSongs)
	{
		Parameters.m_Message = "A few demo songs have been added and play automatically.\n\n";
		InvokeEvent("MainFrame:Play", new FWidgetEvent);
	}

	Parameters.m_Message +=
		"Drag files, folders and .zip archives onto the window to add songs or use the Playlist menu.\n"
		"Double-click a song in the playlist to start playing it.";

	FMessageBox::Open(GetUserInterface(), Parameters);
}

// ----------------------------------------------------------------
// Function:	SetItemPlayState
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::SetItemPlayState(const FSharedPtr<APlaylistSongWidget>& Item, LPlayState State)
{
	if (Item != nullptr)
	{
		Item->SetStyle(State != LPlayState::NONE ? FHashKey("Playlist.Item.Playing") : FHashKey("Playlist.Item"));
		Item->SetPostfixIcon(ICON_INDEX_PLAYING, State == LPlayState::PLAYING ? FHashKey("Icon.Playing") : FHashKey());
	}
}

// ----------------------------------------------------------------
// Function:	SetItemStarred
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::SetItemStarred(const FSharedPtr<APlaylistSongWidget>& Item, bool bStarred)
{
	if (bStarred)
		Item->SetPrefixIcon(ICON_INDEX_STARRED, "Icon.Starred");
	else
		Item->SetPrefixIcon(ICON_INDEX_STARRED, FHashKey());

	Item->Repaint();
}

// ----------------------------------------------------------------
// Function:	GetPlayingListItem
// Description:	N/A
// ----------------------------------------------------------------
FSharedPtr<APlaylistSongWidget> AMainFrame::GetPlayingListItem()
{
	const int iPlaying = m_Playlist.GetPlaying();
	if (iPlaying != -1)
		return m_PlaylistWidget->GetListItem(iPlaying);

	return nullptr;
}

// ----------------------------------------------------------------
// Function:	OpenDirectory
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::OpenDirectory(const FPath& Path, bool bAppend)
{
	F_CRITICAL_SECTION_SCOPE(m_OpenMutex);

	OpenPopup(FStringFormat("Scanning %s", Path.GetPtr()));
	ClearFilter();

	if (!bAppend)
		m_Playlist.Clear();

	m_DefaultOpenPath = Path;

	FPath Pattern = Path;
	Pattern.SetFilename("**");
	m_Playlist.LoadPattern(Pattern);

	RefreshPlaylistWidget();
	ClosePopup();
}

// ----------------------------------------------------------------
// Function:	OpenFiles
// Description:	Returns true if any song was added
// ----------------------------------------------------------------
bool AMainFrame::OpenFiles(const FArray<FPath>& Paths, bool bAppend)
{
	if (Paths.IsEmpty())
		return false;

	F_CRITICAL_SECTION_SCOPE(m_OpenMutex);

	if (Paths.GetNum() == 1)
		OpenPopup(FStringFormat("Opening %s", Paths[0].GetPtr()));
	else
		OpenPopup(FStringFormat("Opening %d files", Paths.GetNum()));

	ClearFilter();

	if (!bAppend)
		m_Playlist.Clear();

	const int nSongsBefore = m_Playlist.GetNumSongs();

	m_DefaultOpenPath = Paths[0].GetDirectories();

	// Load files in one batch but flush before each m3u to keep the order
	FArray<FPath> Songs;
	for (int i = 0; i < Paths.GetNum(); i++)
	{
		if (Paths[i].GetFileExtension().CompareCaseInsensitive("m3u") == 0)
		{
			if (Songs.IsNonEmpty())
			{
				m_Playlist.Load(Songs);
				Songs.Clear();
			}

			m_Playlist.LoadM3U(Paths[i]);
		}
		else
		{
			Songs.PushBack(Paths[i]);
		}
	}

	if (Songs.IsNonEmpty())
		m_Playlist.Load(Songs);

	RefreshPlaylistWidget();
	ClosePopup();

	return m_Playlist.GetNumSongs() > nSongsBefore;
}

// ----------------------------------------------------------------
// Function:	BrowseDirectory
// Description:	Let the user pick a directory and open it
// ----------------------------------------------------------------
bool AMainFrame::BrowseDirectory(FUserInterface* pUI, bool bAppend)
{
	FDiskBrowser::LParams Parameters;
	FDiskBrowser::LResult Result;

	Parameters.m_Mode = FDiskBrowser::LMode::OPEN_DIRECTORY;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_InitialPath = m_DefaultOpenPath;

	// Open dialog
	if (FDiskBrowser::Open(pUI, Parameters, Result) == FDiskBrowser::RETURNCODE_OK && Result.m_Paths[0].IsDirectoryPath())
	{
		OpenDirectory(Result.m_Paths[0], bAppend);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	BrowseFiles
// Description:	Let the user pick files and open them
// ----------------------------------------------------------------
bool AMainFrame::BrowseFiles(FUserInterface* pUI, bool bAppend)
{
	FDiskBrowser::LParams Parameters;
	FDiskBrowser::LResult Result;

	Parameters.m_Mode = FDiskBrowser::LMode::OPEN_FILE;
	Parameters.m_bMultiSelect = true;
	Parameters.m_InitialPath = m_DefaultOpenPath;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_ListFileTypes.PushBack("m3u");
	Parameters.m_ListFileTypes.PushBack("zip");

	for (int i = 0; i < F_ARRAY_LENGTH(A_SUPPORTED_FILE_TYPES); i++)
		Parameters.m_ListFileTypes.PushBack(A_SUPPORTED_FILE_TYPES[i]);

	// Open dialog
	if (FDiskBrowser::Open(pUI, Parameters, Result) == FDiskBrowser::RETURNCODE_OK && Result.m_Paths.IsNonEmpty())
	{
		OpenFiles(Result.m_Paths, bAppend);
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	RemoveSelected
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::RemoveSelected()
{
	FArray<FSharedPtr<FSelectableWidget>> AllSelected = m_PlaylistSelectionGroup->GetAllSelected();
	if (AllSelected.IsEmpty())
		return;

	// Sort to remove highest song index first so indices remain valid
	AllSelected.Sort([](const FSharedPtr<FSelectableWidget>& A, const FSharedPtr<FSelectableWidget>& B, void*) -> bool
	{
		return FSafeCast<APlaylistSongWidget>(A)->GetSongIndex() > FSafeCast<APlaylistSongWidget>(B)->GetSongIndex();
	});

	for (auto Selected : AllSelected)
	{
		FSharedPtr<APlaylistSongWidget> SongWidget = Selected;
		m_Playlist.Remove(SongWidget->GetSongIndex());
	}

	RefreshPlaylistWidget();
}

// ----------------------------------------------------------------
// Function:	FocusPlaylist
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::FocusPlaylist()
{
	const FSharedPtr<FSelectableWidget> Selected = m_PlaylistSelectionGroup->GetFirstSelected();
	if (Selected != nullptr)
	{
		GetUserInterface()->SetFocusedWidget(Selected);
	}
	else if (m_PlaylistWidget->GetNumListItems() > 0)
	{
		const FSharedPtr<FSelectableWidget> ListItem = m_PlaylistWidget->GetListItem(0);
		ListItem->Select(F_WIDGET_SELECT_MODE_SET);
	}
}

// ----------------------------------------------------------------
// Function:	RenderWavFiles
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::RenderWavFiles(FUserInterface* pUI, const ARenderWavParams& Settings, const FArray<FPath>& Songs, const FArray<FPath>& OutputFilenames, int& rnRendered, int& rnFailed)
{
	const FModulePreferences ModulePreferences = m_pApp->GetModulePreferences();
	const int nSongs = Songs.GetNum();

	// Open progress popup, which cancels the renders through a flag
	const FSharedPtr<ARenderWavProgress> Progress = ARenderWavProgress::Open(pUI, m_LayerLayout);
	const std::atomic<bool>& Cancel = Progress->GetCancelFlag();

	std::atomic<int> nFinishedWorkers = 0;
	std::atomic<int> nRendered = 0;
	std::atomic<int> nFailed = 0;

	{
		FThreadPool ThreadPool("RenderWAV");

		// Each worker takes next song until the queue is empty or render is cancelled
		const auto Worker = [&](FJobIndexer& Indexer)
		{
			ASongArchiveLoader SongArchiveLoader;

			while (!Cancel.load(std::memory_order_relaxed) && Indexer.Next())
			{
				const int iSong = Indexer.GetIndex();
				const FUniquePtr<FModuleSong> Song = SongArchiveLoader.Load(Songs[iSong], ModulePreferences, true);
				if (Song == nullptr)
				{
					nFailed++;
					continue;
				}

				// Interpolate like the player does for tracker type
				ASongFileRenderer Renderer(Settings.m_SampleRate, Settings.m_SampleFormat, false, m_pApp->GetInterpolation(*Song), Settings.m_bNormalize, Settings.m_TargetLUFS, Settings.m_LimiterCeilingDB);
				Renderer.SetCancelFlag(&Cancel);

				bool bRendered;
				if (Settings.m_bSections)
					bRendered = Renderer.RenderSections(*Song, Settings.m_bStems, OutputFilenames[iSong]);
				else if (Settings.m_bStems)
					bRendered = Renderer.RenderStems(*Song, OutputFilenames[iSong]);
				else
					bRendered = Renderer.Render(*Song, OutputFilenames[iSong]);

				if (bRendered)
					nRendered++;
				else if (!Renderer.IsCancelled())
					nFailed++;
			}

			nFinishedWorkers++;
		};

		const FArray<FJobHandle> Handles = ThreadPool.ScheduleIndexed(nSongs, Worker);

		// Show progress from here, since setting the message can wait for user interface
		int nShown = -1;
		while (nFinishedWorkers.load() < Handles.GetNum())
		{
			const int nDone = nRendered.load() + nFailed.load();
			if (nDone != nShown)
			{
				Progress->SetMessage(FStringFormat("Rendered %i / %i", nDone, nSongs));
				nShown = nDone;
			}

			FPlatform::ThreadSleep(FDuration::FromMillisecondsI64(50));
		}

		ThreadPool.WaitJobs(Handles);
	}

	const bool bCancelled = Cancel.load();

	Progress->Close();

	rnRendered = nRendered.load();
	rnFailed = nFailed.load();

	return !bCancelled;
}

// ----------------------------------------------------------------
// Function:	TakeScreenshot
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::TakeScreenshot()
{
	constexpr int MAX_SCREENSHOTS = 1000;
	for (int i = 0; i < MAX_SCREENSHOTS; i++)
	{
		const FString Filename = FStringFormat("save:/screenshot/%03d.png", i);
		if (!FVirtualFileSystem::FileExists(Filename))
		{
			if (m_pApp->TakeScreenshot(Filename))
			{
				FPath FilenamePhysical;
				F_VERIFY(FVirtualFileSystem::GetPhysicalPath(Filename, FilenamePhysical));
				InvokeEvent("MainFrame:ScreenshotTaken", new FWidgetEvent_Parameter<FPath>(FilenamePhysical));
				return true;
			}
			break;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Play
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::Play(bool bScrollTo)
{
	F_ASSERT(!m_bPlaying);
	F_ASSERT(FSystem::IsMainThread());

	// Retry the audio driver if it failed at startup
	if (m_pAudioDriver == nullptr)
		m_pApp->ApplyPreferences();
	if (m_pAudioDriver == nullptr)
		return;

	const auto ModulePreferences = m_pApp->GetModulePreferences();
	const int iPlaying = m_Playlist.GetPlaying();

	m_bPlaying = true;
	m_bPaused = false;
	m_LastSongPath = m_Playlist.GetSong(iPlaying);
	m_LastSongSize = 0;

	ASongArchiveLoader SongArchiveLoader;
	FUniquePtr<FReader> Reader = SongArchiveLoader.Open(m_LastSongPath);

	if (Reader)
	{
		m_LastSongSize = Reader->GetSize();
		m_pPlayer->Unload();
		m_Song = FModuleSong::Load(*Reader, ModulePreferences, &m_Info);

		if (m_Song != nullptr)
		{
			m_Sections.Clear();
			m_pPlayer->Load(m_Song.GetPtr());
			m_pPlayer->Play();
			m_pApp->ApplyInterpolation();

			m_SectionJob.SetSong(m_Song.GetPtr());
			m_hSectionJob = GetUserInterface()->GetThreadPool()->Schedule(&m_SectionJob);
		}
		else
		{
			m_pDecoderVoice->Start(Reader);
		}

		m_PositionWidget->SetValue(0.0f, false);

		RefreshSongWidgets();

		m_pAudioDriver->Start();
		m_bStarred = m_Starred.IsStarred(m_LastSongPath);

		const auto Item = GetPlayingListItem();
		if (Item)
		{
			SetItemPlayState(Item, LPlayState::PLAYING);

			if (bScrollTo)
				m_PlaylistWidget->ScrollTo(Item);
		}
	}
	else
	{
		FLog::Error("[aamp] Failed to open song '%s'", m_LastSongPath.GetPtr());
	}
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::Stop()
{
	GetUserInterface()->LockMutex();
	SetItemPlayState(GetPlayingListItem(), LPlayState::STOPPED);

	// Stop audio
	if (m_pPlayer)
		m_pPlayer->Stop();
	if (m_pDecoderVoice)
		m_pDecoderVoice->Stop();
	if (m_pAudioDriver)
		m_pAudioDriver->Stop();

	// Next song reuses section job and replaces the song it reads
	GetUserInterface()->GetThreadPool()->WaitJob(m_hSectionJob);
	m_hSectionJob.Invalidate();

	// Clear song widgets
	m_CommentWidget->SetText("");
	m_ModuleNameWidget->SetText("");
	m_TrackerNameWidget->SetText("");
	m_PlaybackInfoWidget->SetText("");
	m_DetailsWidget->ClearList();
	m_InstrumentsWidget->ClearList();
	m_PositionWidget->SetValue(0.0f, false);
	m_PositionWidget->SetDisabled(true);

	// Update status
	m_bPlaying = false;
	m_bPaused = false;

	GetUserInterface()->UnlockMutex();
}

// ----------------------------------------------------------------
// Function:	Pause
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::Pause()
{
	if (m_bPlaying)
	{
		if (m_bPaused)
		{
			if (m_pAudioDriver)
				m_pAudioDriver->Start();
			m_bPaused = false;
		}
		else
		{
			if (m_pAudioDriver)
				m_pAudioDriver->Stop();
			m_bPaused = true;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Next
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::Next()
{
	if (m_bPlaying)
	{
		Stop();
		SetItemPlayState(GetPlayingListItem(), LPlayState::NONE);

		if (m_Playlist.GetNum() > 0)
		{
			if (m_Playlist.SetNextPlaying())
			{
				Play(true);
			}
			else if (m_pApp->GetPreferences().ReturnPropertyValue<bool>("bLoopPlaylist"))
			{
				m_Playlist.SetPlaying(0);
				Play(true);
			}
		}
	}
}

// ----------------------------------------------------------------
// Function:	Previous
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::Previous()
{
	if (m_bPlaying)
	{
		Stop();
		SetItemPlayState(GetPlayingListItem(), LPlayState::NONE);

		if (m_Playlist.SetPreviousPlaying())
			Play(true);
	}
}

// ----------------------------------------------------------------
// Function:	CanSeekRow
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::CanSeekRow() const
{
	// Pattern view is the first tab
	return m_bPaused && m_TabLayout->GetActiveTab() == 0 && m_pPlayer != nullptr && m_pPlayer->IsPlaying();
}

// ----------------------------------------------------------------
// Function:	SeekRow
// Description:	N/A
// ----------------------------------------------------------------
void AMainFrame::SeekRow(int nRows)
{
	FDuration SectionTime;
	const int iSection = m_Sections.FindPlaying(m_PatternView->GetState(), SectionTime);
	if (iSection >= 0)
		m_pPlayer->SeekRow(m_Sections, iSection, SectionTime, nRows);
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_Open
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_Open(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	return BrowseFiles(pUI, false);
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_OpenDirectory
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_OpenDirectory(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	return BrowseDirectory(pUI, false);
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_OpenStarred
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_OpenStarred(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	F_CRITICAL_SECTION_SCOPE(m_OpenMutex);

	ClearFilter();

	m_Playlist.Clear();
	m_Playlist.Load(m_Starred.GetSongs());

	RefreshPlaylistWidget();

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_Add
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_Add(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	return BrowseFiles(pUI, true);
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_AddDirectory
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_AddDirectory(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	return BrowseDirectory(pUI, true);
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_SaveAs
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_SaveAs(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	const char* pCaption = "Save As";

	if (m_Playlist.IsEmpty())
	{
		ShowMessage(pCaption, "Playlist is empty");
		return true;
	}

	FDiskBrowser::LParams Parameters;
	FDiskBrowser::LResult Result;

	Parameters.m_Mode = FDiskBrowser::LMode::SAVE_FILE;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_InitialPath = m_DefaultOpenPath;
	Parameters.m_ListFileTypes.PushBack("m3u");

	// Open dialog
	if (FDiskBrowser::Open(pUI, Parameters, Result) == FDiskBrowser::RETURNCODE_OK)
	{
		FPath Path = Result.m_Paths[0];
		if (!Path.IsFilePath())
		{
			ShowMessage(pCaption, FStringFormat("%s is not a valid filename", Path.GetPtr()));
			return true;
		}

		Path.SetFileExtension("m3u");
		if (!m_Playlist.SaveM3U(Path, false))
		{
			ShowMessage(pCaption, FStringFormat("Failed writing playlist to %s", Path.GetPtr()));
			return true;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_SaveFilteredAs
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_SaveFilteredAs(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	const char* pCaption = "Save Filtered As";

	if (m_Playlist.IsEmpty())
	{
		ShowMessage(pCaption, "Playlist is empty");
		return true;
	}

	FDiskBrowser::LParams Parameters;
	FDiskBrowser::LResult Result;

	Parameters.m_Mode = FDiskBrowser::LMode::SAVE_FILE;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_InitialPath = m_DefaultOpenPath;
	Parameters.m_ListFileTypes.PushBack("m3u");

	// Open dialog
	if (FDiskBrowser::Open(pUI, Parameters, Result) == FDiskBrowser::RETURNCODE_OK)
	{
		FPath Path = Result.m_Paths[0];
		if (!Path.IsFilePath())
		{
			ShowMessage(pCaption, FStringFormat("%s is not a valid filename", Path.GetPtr()));
			return true;
		}

		Path.SetFileExtension("m3u");
		if (!m_Playlist.SaveM3U(Path, true))
		{
			ShowMessage(pCaption, FStringFormat("Failed writing playlist to %s", Path.GetPtr()));
			return true;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_Clear
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_Clear(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.Clear();

	ClearFilter();
	RefreshPlaylistWidget();

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_RemoveSelected
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_RemoveSelected(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	RemoveSelected();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_Shuffle
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_Shuffle(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.Shuffle();
	RefreshPlaylistWidget();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_SortByName
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_SortByName(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.SortByName();
	RefreshPlaylistWidget();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_SortByFormat
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_SortByFormat(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.SortByFormat();
	RefreshPlaylistWidget();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_ExportZip
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_ExportZip(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	const char* pCaption = "Export playlist to ZIP";

	if (m_Playlist.IsEmpty())
	{
		ShowMessage(pCaption, "Playlist is empty");
		return true;
	}

	FDiskBrowser::LParams Parameters;
	FDiskBrowser::LResult Result;

	Parameters.m_Mode = FDiskBrowser::LMode::SAVE_FILE;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_InitialPath = m_DefaultOpenPath;
	Parameters.m_ListFileTypes.PushBack("zip");

	// Open dialog
	if (FDiskBrowser::Open(pUI, Parameters, Result) == FDiskBrowser::RETURNCODE_OK)
	{
		FPath Path = Result.m_Paths[0];
		if (!Path.IsFilePath())
		{
			ShowMessage(pCaption, FStringFormat("%s is not a valid filename", Path.GetPtr()));
			return true;
		}

		Path.SetFileExtension("zip");

		FArchiveWriter ArchiveWriter;
		if (!ArchiveWriter.Open(Path))
		{
			ShowMessage(pCaption, FStringFormat("Failed writing zip to %s", Path.GetPtr()));
			return true;
		}

		OpenPopup(FStringFormat("Writing %s", Path.GetPtr()));

		FMemoryWriter MemoryWriter;
		ASongArchiveLoader SongArchiveLoader;

		int nAdded = 0;
		int nFailed = 0;

		for (int i = 0; i < m_Playlist.GetNum(); i++)
		{
			const FPath& Song = m_Playlist.GetSong(i);
			FUniquePtr<FReader> SongReader = SongArchiveLoader.Open(Song);

			MemoryWriter.Clear();
			if (SongReader != nullptr)
				MemoryWriter << *SongReader;

			if (SongReader != nullptr && ArchiveWriter.AddFile(Song.GetFilename(), MemoryWriter.GetPtr(), MemoryWriter.GetSize()))
				nAdded++;
			else
				nFailed++;
		}

		ArchiveWriter.Close();

		ClosePopup();
		ShowMessage(pCaption, FStringFormat("%s\n%i files added\n%i files failed", Path.GetPtr(), nAdded, nFailed));
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Playlist_RenderWav
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Playlist_RenderWav(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	const char* pCaption = "Render to WAV";

	if (m_Playlist.IsEmpty())
	{
		ShowMessage(pCaption, "Playlist is empty");
		return true;
	}

	// Ask for the settings
	ARenderWavParams Settings;
	Settings.m_LayerLayout = m_LayerLayout;
	if (!ARenderWavDialog::Open(pUI, Settings))
		return true;

	FDiskBrowser::LParams Parameters;
	FDiskBrowser::LResult Result;

	Parameters.m_Mode = FDiskBrowser::LMode::OPEN_DIRECTORY;
	Parameters.m_LayerLayout = m_LayerLayout;
	Parameters.m_InitialPath = m_DefaultOpenPath;

	// Ask for the output directory
	if (FDiskBrowser::Open(pUI, Parameters, Result) != FDiskBrowser::RETURNCODE_OK || !Result.m_Paths[0].IsDirectoryPath())
		return true;

	const FPath OutputDirectory = Result.m_Paths[0];
	if (!OutputDirectory.CreateDirectoriesOnDisk())
	{
		ShowMessage(pCaption, FStringFormat("Failed creating directory %s", OutputDirectory.GetPtr()));
		return true;
	}

	// Copy the filtered playlist since it can change while rendering and skip existing files up front
	FArray<FPath> PlaylistSongs;
	for (int i = 0; i < m_Playlist.GetNum(); i++)
		PlaylistSongs.PushBack(m_Playlist.GetSong(i));

	const FArray<FPath> PlaylistFilenames = ASongFileRenderer::MakeOutputFilenames(OutputDirectory, PlaylistSongs, Settings.m_bStems);

	FArray<FPath> Songs;
	FArray<FPath> OutputFilenames;
	int nSkipped = 0;
	for (int i = 0; i < PlaylistSongs.GetNum(); i++)
	{
		if (!Settings.m_bOverwrite && ASongFileRenderer::IsRendered(PlaylistFilenames[i], Settings.m_bStems, Settings.m_bSections))
		{
			nSkipped++;
			continue;
		}

		Songs.PushBack(PlaylistSongs[i]);
		OutputFilenames.PushBack(PlaylistFilenames[i]);
	}

	int nRendered = 0;
	int nFailed = 0;
	bool bCompleted = true;
	if (Songs.IsNonEmpty())
		bCompleted = RenderWavFiles(pUI, Settings, Songs, OutputFilenames, nRendered, nFailed);

	ShowMessage(pCaption, FStringFormat("%s\n%s%i rendered\n%i skipped\n%i failed", OutputDirectory.GetPtr(), bCompleted ? "" : "Cancelled\n", nRendered, nSkipped, nFailed));

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Help_FileFormats
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Help_FileFormats(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	AFileFormatsDialog::Open(pUI, m_LayerLayout);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Help_About
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Help_About(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	AAbout::Open(pUI, m_LayerLayout);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_FilterClear
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_FilterClear(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	if (m_PlaylistFilterWidget->GetText().IsNonEmpty())
	{
		ClearFilter();
		RefreshPlaylistWidget();

		const auto FirstSelected = m_PlaylistSelectionGroup->GetFirstSelected();
		if (FirstSelected)
		{
			m_PlaylistWidget->ScrollTo(FirstSelected);
			pUI->SetFocusedWidget(FirstSelected);
		}
	}
	else
	{
		m_PlaylistSelectionGroup->SelectNone(false);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_FilterType
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_FilterType(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FWidgetEvent_Input> EventInput = Event;
	const FInputEvent& InputEvent = EventInput->GetInputEvent();
	const FString& Filter = m_PlaylistFilterWidget->GetText();

	if (Filter != m_Playlist.GetFilter())
	{
		m_Playlist.Filter(Filter);
		RefreshPlaylistWidget();
	}

	if (InputEvent.IsScanCodeEvent())
	{
		const FInputEventScanCode& ScanCode = InputEvent.GetScanCodeEvent();

		// Check if enter was pressed
		if (ScanCode.IsPress() && ScanCode.GetScanCode() == F_INPUT_KEY_RETURN)
		{
			if (m_PlaylistWidget->GetNumListItems() > 0)
			{
				m_PlaylistWidget->ScrollTo(0);
				m_PlaylistSelectionGroup->Select(m_PlaylistWidget->GetListItem(0), F_WIDGET_SELECT_MODE_SET, true, true);
			}
		}
		else if (ScanCode.IsPress() && ScanCode.GetScanCode() == F_INPUT_KEY_ESC)
		{
			if (Filter.IsNonEmpty())
			{
				ClearFilter();
				RefreshPlaylistWidget();
			}
			else
				pUI->SetFocusedWidget(nullptr);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Play
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Play(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<APlaylistSongWidget> Selected = m_PlaylistSelectionGroup->GetFirstSelected();

	if (!Selected)
		Selected = GetPlayingListItem();
	if (!Selected && m_PlaylistWidget->GetNumListItems() > 0)
		Selected = m_PlaylistWidget->GetListItem(0);

	if (Selected)
	{
		Stop();
		SetItemPlayState(GetPlayingListItem(), LPlayState::NONE);

		m_Playlist.SetPlaying(Selected->GetOrder());

		// Scroll to the song only when is sent from the Play button
		const FSharedPtr<FWidget>& Source = Event->GetSource();
		const bool bScrollTo = Source != nullptr && Source->GetName() == "MainFrame.Play";
		
		Play(bScrollTo);
	}

	m_PlaylistSelectionGroup->SelectNone(false);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Pause
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Pause(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	Pause();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Stop
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Stop(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	if (m_bPlaying)
	{
		Stop();
	}
	else
	{
		SetItemPlayState(GetPlayingListItem(), LPlayState::NONE);
		m_Playlist.ClearPlaying();
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Previous
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Previous(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	Previous();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Next
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Next(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	Next();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Star
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Star(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	if (m_bPlaying)
	{
		const int iPlaying = m_Playlist.GetPlaying();
		m_bStarred = iPlaying != -1 && m_Starred.Toggle(m_Playlist.GetSong(iPlaying));

		FSharedPtr<APlaylistSongWidget> Item = GetPlayingListItem();
		if (Item)
			SetItemStarred(Item, m_bStarred);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnPreferencesCreated
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_OnPreferencesCreated(FUserInterface* /*pUI*/, const FSharedPtr<FWidgetEvent>&)
{
	ShowWelcomeScreen();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnPreferencesRestored
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_OnPreferencesRestored(FUserInterface* /*pUI*/, const FSharedPtr<FWidgetEvent>&)
{
	ShowMessage("Notification", "Preferences restored");

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnGpuDriverChanged
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_OnGpuDriverChanged(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	ShowMessage("Notification", "A restart is required for the GPU driver change to take effect.");

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_DropFile
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_DropFile(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FPath& Path = FSafeCast<FWidgetEvent_Parameter<FPath>>(Event)->GetParameter();

	if (Path.IsDirectoryPath())
	{
		OpenDirectory(Path, true);
	}
	else
	{
		const bool bPlaylist = Path.GetFileExtension().CompareCaseInsensitive("m3u") == 0;
		OpenFiles({ Path }, bPlaylist == false);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_ScreenshotTaken
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_ScreenshotTaken(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FPath& Filename = FSafeCast<FWidgetEvent_Parameter<FPath>>(Event)->GetParameter();
	ShowMessage("Screenshot Saved", Filename.GetPosixString());

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_ChangeVolume
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_ChangeVolume(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const float32 Volume = FSafeCast<FWidgetEvent_Parameter<float32>>(Event)->GetParameter();
	m_pApp->SetVolume(Volume);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_ChangePosition
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_ChangePosition(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pPlayer && m_pPlayer->IsPlaying())
	{
		// Position covers section of the playing order
		FDuration SectionTime;
		const int iSection = m_Sections.FindPlaying(m_PatternView->GetState(), SectionTime);
		if (iSection >= 0)
		{
			const float32 Position = FSafeCast<FWidgetEvent_Parameter<float32>>(Event)->GetParameter();
			const FDuration Time = FDuration::FromNanosecondsI64(int64(Position * m_Sections.GetLength(iSection).ToNanosecondsF64()));
			m_pPlayer->Seek(m_Sections, iSection, Time);
		}
	}
	else if (m_pDecoderVoice != nullptr && m_pDecoderVoice->IsPlaying())
	{
		const float32 Position = FSafeCast<FWidgetEvent_Parameter<float32>>(Event)->GetParameter();
		m_pDecoderVoice->Seek(Position);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_ChangeSection
// Description:	N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_ChangeSection(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pPlayer && m_pPlayer->IsPlaying())
	{
		const int iSection = FSafeCast<FWidgetEvent_Parameter<int>>(Event)->GetParameter();
		if (m_Sections.IsValidIndex(iSection))
			m_pPlayer->Seek(m_Sections, iSection, FDuration());
	}

	return true;
}
