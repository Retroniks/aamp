// ----------------------------------------------------------------
// File: ui_diskbrowser.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/widget/ui_popupwindow.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_event.h>

class FTextBox;
class FListView;
class FThreadPool;
class FJob;

// ----------------------------------------------------------------
// Class:		FDiskBrowser
// Description: N/A
// ----------------------------------------------------------------
class FDiskBrowser : public FPopupWindow
{
	F_CLASS_DECLARE(FDiskBrowser, FPopupWindow);

	struct LListingResult
	{
		LListingResult() : m_bFresh(false) { }

		FArray<FString> m_Subdirectories;
		FArray<FString> m_Files;
		bool m_bFresh;
	};

public:
	struct LOpenParamsIn
	{
		LOpenParamsIn() : m_bBrowseDirectories(false) { }

		// Parent widget
		FSharedPtr<FLayerLayout> m_Layer;
		// Align relative to
		FSharedPtr<FWidget> m_AlignRelative;
		// Root path
		FPath m_RootPath;
		// Initial path relative to root
		FPath m_InitialPathRelative;
		// Only show these file types unless empty
		FArray<FString> m_ListFileTypes;
		// Browse for directories as opposed to files
		bool m_bBrowseDirectories;
	};

	struct LOpenParamsOut
	{
		// File or directory that was selected
		FPath m_Path;
		// File or directory that was selected, relative to root input path
		FPath m_RelativePath;
	};

	FDiskBrowser();
	~FDiskBrowser();

	// Opens a file browser. Returns true if successful or false if the user canceled. This is a blocking call.
	static LReturnCode Open(FUserInterface*, const LOpenParamsIn&, LOpenParamsOut&);

	// Construct
	virtual bool Construct(const FPropertyMapStringKey&) override;
	// Arrange
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

private:
	// Wait for listing job
	void WaitListingJob();
	// Schedule a new listing job
	void ScheduleListingJob();
	// Callback when listing is finished
	void OnListingFinished(FJob* pJob);
	// Builds item list from listing result
	void UpdateFromListingResult();

	// Pressing OK
	bool Event_OnOK(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Pressing Cancel
	bool Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When selecting a item in the list view
	bool Event_OnSelect(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When de-selecting a item in the list view
	bool Event_OnDeselect(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When double clicking a item in the list view
	bool Event_OnDblClick(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When typing in path textbox
	bool Event_OnTypePath(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Set drive
	bool Event_OnSetDrive(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Root path
	FPath m_RootPath;
	// Current relative path
	FPath m_RelativePath;
	// Only show these file types unless empty
	FArray<FString> m_ListFileTypes;

	// Path widget
	FTextBox* m_pPathWidget;
	// File list widget
	FListView* m_pFileListWidget;
	// User-interface thread pool
	FThreadPool* m_pThreadPool;
	// Event handler
	FWidgetEventHandler m_EventHandler;

	// Mutex for listing job
	FMutex m_ListingMutex;
	// Result from last listing
	LListingResult m_ListingResult;
	// Current listing job
	int32 m_hListingJob;
	// True if a new listing is needed
	bool m_bNeedRefresh;

	// Input parameters
	LOpenParamsIn m_ParamsIn;
	// Output parameters
	LOpenParamsOut m_ParamsOut;
};
