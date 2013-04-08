// ----------------------------------------------------------------
// File: ui_diskbrowser.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/adt/path.h>
#include <framework/ui/layouts/ui_layerlayout.h>
#include <framework/ui/widgets/ui_window.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_event.h>

class FTextBox;
class FListView;
class FThreadPool;
class FThreadPoolJob;

// ----------------------------------------------------------------
// Class:		FDiskBrowser
// Description: N/A
// ----------------------------------------------------------------
class FDiskBrowser : public FWindow
{
	F_CLASS_DECLARE(FDiskBrowser, FWindow);

	struct LListingResult
	{
		LListingResult() : m_bFresh(false) { }

		FArray<FString> m_Subdirectories;
		FArray<FString> m_Files;
		bool m_bFresh;
	};

public:
	FDiskBrowser();
	~FDiskBrowser() { }

	// Arrange
	virtual void OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget);
	// Called when widget loses focus
	virtual void OnFocusLost();
	// Called when a child widget loses focus
	virtual void OnChildFocusLost();
	// Called when removed from user-interface
	virtual void OnRemoved(FUserInterface*);
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() { return &m_EventHandler; }

public:
	enum LResult
	{
		RESULT_OK,			// OK was pressed
		RESULT_CANCEL,		// Cancel was pressed
		RESULT_REMOVED		// User-interface was destroyed
	};

	struct LOpenParamsIn
	{
		// Parent widget
		FSharedPtr<FLayerLayout> m_Layer;
		// Align relative to
		FSharedPtr<FWidget> m_AlignRelative;
		// Root path
		FPath m_RootPath;
		// Initial path relative to root
		FPath m_InitialPathRelative;
	};

	struct LOpenParamsOut
	{
		// Close result
		LResult m_Result;
		// File or directory that was selected
		FPath m_Path;
	};

	// Opens a file browser. Returns true if successful or false if the user canceled. This is a blocking call.
	static LResult Open(FUserInterface*, const LOpenParamsIn&, LOpenParamsOut&);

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
	// Root path
	FPath m_RootPath;
	// Current relative path
	FPath m_RelativePath;
	// Event signaled when closed
	FEvent m_CloseEvent;
	// Path widget
	FTextBox* m_pPathWidget;
	// File list widget
	FListView* m_pFileListWidget;
	// User-interface thread pool
	FThreadPool* m_pThreadPool;
	// Event handler
	FWidgetEventHandler m_EventHandler;
	
	// Mutex for listing job
	FMutexReentrant m_ListingMutex;
	// Result from last listing
	LListingResult m_ListingResult;
	// Current listing job
	int32 m_hListingJob;
	// True if a new listing is needed
	bool m_bNeedRefresh;

	// Output parameters
	LOpenParamsOut m_ParamsOut;
};
