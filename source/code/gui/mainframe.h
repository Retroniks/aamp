// ----------------------------------------------------------------
// File: mainframe.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/ui/ui_event.h>
#include <framework/ui/layout/ui_filllayout.h>
#include "../common/playlist.h"

// ----------------------------------------------------------------
// Class:		AMainFrame
// Description: N/A
// ----------------------------------------------------------------
class AMainFrame : public FFillLayout
{
	F_CLASS_DECLARE(AMainFrame, FFillLayout);

public:
	AMainFrame();
	~AMainFrame();

	void HandleInputEvent(const FInputState&, const FInputEvent&);

	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

private:
	bool Event_Clear(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_AddFiles(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_AddDirectory(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_AddStarred(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_Shuffle(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_SortByName(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_SortByFormat(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	bool Event_FilterType(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

	void RefreshPlaylistView();

private:
	FWidgetEventHandler m_EventHandler;
	APlaylist m_Playlist;
};
