// ----------------------------------------------------------------
// File: ui_filebrowser.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/path.h>
#include <framework/ui/layouts/ui_layout.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/ui_event.h>

class FTextBox;
class FListView;
class FThreadPool;
class FThreadPoolJob;

// ----------------------------------------------------------------
// Class:		FFileBrowser
// Description: N/A
// ----------------------------------------------------------------
class FFileBrowser : public FFillLayout
{
	F_CLASS_DECLARE(FFileBrowser, FFillLayout);

	struct LListingResult
	{
		LListingResult() : m_bFresh(false) { }

		FArray<FString> m_Subdirectories;
		FArray<FString> m_Files;
		bool m_bFresh;
	};

public:
	FFileBrowser();
	~FFileBrowser() { }

	// Arrange
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Called when widget loses focus
	virtual void OnFocusLost();
	// Called when user-interface is destroyed
	virtual void OnUserInterfaceDestroyed(FUserInterface*);
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

public:
	enum LResult
	{
		RESULT_OK,			// OK was pressed
		RESULT_CANCEL,		// Cancel was pressed
		RESULT_DESTROYED	// User-interface was destroyed
	};

	struct LOpenParameters
	{
		// Parent widget
		FSharedPtr<FLayerLayout> m_Layer;
		// Initial path
		FPath m_InitialPath;
	};

	struct LOpenResult
	{
		// Close result
		LResult m_Result;
		// File or directory that was selected
		FPath m_Path;
	};

	// Opens a file browser. Returns true if successful or false if the user canceled. This is a blocking call.
	static bool Open(FUserInterface*, const LOpenParameters&, LOpenResult&);
	FEvent m_CloseEvent;

private:
	// Wait for listing job
	void WaitListingJob();
	// Schedule a new listing job
	void ScheduleListingJob();
	// Callback when listing is finished
	void OnListingFinished(FThreadPoolJob* pJob);
	// Builds item list from listing result
	void UpdateFromListingResult();

	// Pressing OK
	bool Event_OnOK(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);
	// Pressing Cancel
	bool Event_OnCancel(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);
	// When selecting a item in the list view
	bool Event_OnSelect(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);
	// When typing in path textbox
	bool Event_OnTypePath(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&);

private:
	FPath m_Path;
	FTextBox* m_pPathWidget;
	FListView* m_pFileListWidget;
	FThreadPool* m_pThreadPool;
	FWidgetEventHandler m_EventHandler;

	FMutexReentrant m_ListingMutex;
	LListingResult m_ListingResult;
	int32 m_hListingJob;
	bool m_bNeedRefresh;
};
