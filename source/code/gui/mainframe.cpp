// ----------------------------------------------------------------
// File: mainframe.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>
#include <framework/ui/ui.h>
#include <framework/ui/widget/ui_textbox.h>
#include <framework/ui/widget/ui_listview.h>
#include <framework/ui/widget/ui_listwidgets.h>
#include <framework/ui/extended/ui_diskbrowser.h>
#include "mainframe.h"

F_CLASS_REGISTER(AMainFrame);

// ----------------------------------------------------------------
// Function:	AMainFrame
// Description: N/A
// ----------------------------------------------------------------
AMainFrame::AMainFrame()
{
	m_EventHandler.Register("MainFrame:Clear", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_Clear>(this));
	m_EventHandler.Register("MainFrame:AddFiles", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_AddFiles>(this), true);
	m_EventHandler.Register("MainFrame:AddDirectory", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_AddDirectory>(this), true);
	m_EventHandler.Register("MainFrame:AddStarred", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_AddStarred>(this));
	m_EventHandler.Register("MainFrame:Shuffle", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_Shuffle>(this));
	m_EventHandler.Register("MainFrame:SortByName", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SortByName>(this));
	m_EventHandler.Register("MainFrame:SortByFormat", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_SortByFormat>(this));
	m_EventHandler.Register("MainFrame.PlaylistFilter:Type", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_FilterType>(this));
}

// ----------------------------------------------------------------
// Function:	~AMainFrame
// Description: N/A
// ----------------------------------------------------------------
AMainFrame::~AMainFrame()
{
}

// ----------------------------------------------------------------
// Function:	HandleInputEvent
// Description: N/A
// ----------------------------------------------------------------
void AMainFrame::HandleInputEvent(const FInputState& State, const FInputEvent& Event)
{
	if (Event.IsScanCodeEvent())
	{
		const bool bCtrl = State.IsDown(F_INPUT_KEY_LCTRL);

		switch (Event.GetScanCodeEvent().GetScanCode())
		{
		case F_INPUT_KEY_F:
			if (bCtrl)
				GetUserInterface()->SetFocusedWidget(FindChild("MainFrame.PlaylistFilter"));
			break;
		default:
			break;
		}
	}
}

// ----------------------------------------------------------------
// Function:	Event_Clear
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Clear(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.Clear();
	RefreshPlaylistView();
	return true;
}
#include <framework/base/system/system.h>
// ----------------------------------------------------------------
// Function:	Event_AddFiles
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_AddFiles(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	FDiskBrowser::LOpenParamsIn Parameters;
	FDiskBrowser::LOpenParamsOut Result;

	FPath ExePath = FSystem::GetInstance().GetInfo().m_ExeDirectoryPath;

	Parameters.m_Layer = FindChild("MainFrame.LayerLayout");
	Parameters.m_RootPath = ExePath;//FPath::DirectoryConstruct("");
	//Parameters.m_InitialPathRelative = ;
	Parameters.m_ListFileTypes.PushBack(".m3u");
	Parameters.m_ListFileTypes.PushBack(".mod");
	Parameters.m_ListFileTypes.PushBack(".mtm");
	Parameters.m_ListFileTypes.PushBack(".s3m");
	Parameters.m_ListFileTypes.PushBack(".xm");

	// Open dialog
	if (FDiskBrowser::Open(pUI, Parameters, Result) == FDiskBrowser::RETURNCODE_OK && Result.m_RelativePath.IsFilePath())
	{
		m_Playlist.Load(Result.m_Path, false);
		RefreshPlaylistView();
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_AddDirectory
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_AddDirectory(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>&)
{
	FDiskBrowser::LOpenParamsIn Parameters;
	FDiskBrowser::LOpenParamsOut Result;

	Parameters.m_Layer = FindChild("MainFrame.LayerLayout");
	Parameters.m_ListFileTypes.PushBack(".m3u");
	Parameters.m_ListFileTypes.PushBack(".mod");
	Parameters.m_ListFileTypes.PushBack(".mtm");
	Parameters.m_ListFileTypes.PushBack(".s3m");
	Parameters.m_ListFileTypes.PushBack(".xm");
	Parameters.m_bBrowseDirectories = true;

	// Open dialog
	if (FDiskBrowser::Open(pUI, Parameters, Result) == FDiskBrowser::RETURNCODE_OK && Result.m_RelativePath.IsDirectoryPath())
	{
		FPath Pattern = Result.m_Path;
		Pattern.SetFilename("*.*");
		m_Playlist.Load(Pattern, true);
		RefreshPlaylistView();
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_AddStarred
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_AddStarred(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.LoadStarred();
	RefreshPlaylistView();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_Shuffle
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_Shuffle(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.Shuffle();
	RefreshPlaylistView();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_SortByName
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_SortByName(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.SortByName();
	RefreshPlaylistView();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_SortByFormat
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_SortByFormat(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	m_Playlist.SortByFormat();
	RefreshPlaylistView();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_FilterType
// Description: N/A
// ----------------------------------------------------------------
bool AMainFrame::Event_FilterType(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	FSharedPtr<FTextBox> FilterTextBox = Event->GetSource();
	m_Playlist.Filter(FilterTextBox->GetText());
	RefreshPlaylistView();
	return true;
}

// ----------------------------------------------------------------
// Function:	RefreshPlaylistView
// Description: N/A
// ----------------------------------------------------------------
void AMainFrame::RefreshPlaylistView()
{
	FSharedPtr<FListView> PlaylistWidget = FindChild("MainFrame.Playlist");
	PlaylistWidget->ClearList();

	const int nSongs = m_Playlist.GetNum();
	for (int i = 0; i < nSongs; i++)
	{
		FPath Filename = m_Playlist.GetSong(i).GetFilename();
		Filename.MakeLowerCase();

		FString Extension = Filename.GetFileExtension();
		Filename.StripFileExtension();

		FSharedPtr<FIconStringListWidget> Item = FClassFactory::Create<FIconStringListWidget>();
		Item->SetText(Filename);

		if (Extension == "mod")
			Item->SetIcon("ICON.MOD");
		else if (Extension == "mtm")
			Item->SetIcon("ICON.MTM");
		else if (Extension == "s3m")
			Item->SetIcon("ICON.S3M");
		else if (Extension == "xm")
			Item->SetIcon("ICON.XM");

		PlaylistWidget->AddListItem(Item);
	}
}
