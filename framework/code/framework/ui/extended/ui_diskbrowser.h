// ----------------------------------------------------------------
// File: ui_diskbrowser.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/path.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/ui/layout/ui_layerlayout.h>
#include <framework/ui/widget/ui_popupwindow.h>
#include <framework/ui/ui_compoundwidget.h>
#include <framework/ui/ui_event.h>

class FJob;
class FTextBox;
class FComboBox;
class FListView;
class FSelectableWidgetGroup;
class FThreadPool;

// ----------------------------------------------------------------
// Class:		FDiskBrowser
// Description:	N/A
// ----------------------------------------------------------------
class FDiskBrowser : public FPopupWindow
{
	F_CLASS_DECLARE(FDiskBrowser, FPopupWindow);

public:
	enum class LMode
	{
		OPEN_FILE,
		OPEN_DIRECTORY,
		SAVE_FILE
	};

	struct LParams
	{
		// Parent widget
		FSharedPtr<FLayerLayout> m_LayerLayout;
		// Align relative to
		FSharedPtr<FWidget> m_AlignRelative;
		// Optional locked root path
		FPath m_LockedRootPath;
		// Initial path
		FPath m_InitialPath;
		// Only show these file types unless empty
		FArray<FString> m_ListFileTypes;
		// Mode
		LMode m_Mode = LMode::OPEN_FILE;
		// Use FVirtualFileSystem instead of FFileSystem
		bool m_bUseVirtualFileSystem = false;
		// Allow selecting multiple files
		bool m_bMultiSelect = false;
	};

	struct LResult
	{
		// Selected files or directory in list order. Empty unless the user accepted. One entry unless multi-select is enabled
		FArray<FPath> m_Paths;
	};

	FDiskBrowser();
	~FDiskBrowser();

	// Setup
	virtual bool Setup(const FPropertyMapStringKey&) override;
	// Called when a key is pressed which is not considered as text input. Returns true if event is handled
	virtual bool OnKeyboardScanCode(const FInputState&, const FInputEvent&, const FInputEventScanCode&) override;
	// Returns the event handler
	virtual FWidgetEventHandler* GetEventHandler() override { return &m_EventHandler; }

	// Opens a file browser. Returns true if successful or false if the user canceled. This is a blocking call.
	static LReturnCode Open(FUserInterface*, const LParams&, LResult&);

private:
	// Open window
	LReturnCode OpenHelper(FUserInterface*, const LParams&, LResult&);
	// Returns true if m_LockedRootPath is set
	bool IsLockedRoot() const;
	// Returns true if the directory exists
	bool DirectoryExists(const FPath&) const;

	// Wait for listing job
	void WaitListingJob();
	// Schedule a new listing job
	void ScheduleListingJob();
	// Callback when listing is finished
	void OnListingFinished(FJob* pJob);

	// Helper function
	bool SetDriveFromPath();
	// Returns true if multiple files can be selected
	bool IsMultiSelect() const;
	// Store the selected files in m_SelectedPaths
	void CollectSelection();

	// Pressing OK
	bool Event_OnOK(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Pressing Cancel
	bool Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When selecting a item in the list view
	bool Event_OnSelect(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When de-selecting a item in the list view
	bool Event_OnDeselect(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When double clicking a item in the list view
	bool Event_OnDoubleClick(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// When typing in path textbox
	bool Event_OnTypePath(FUserInterface*, const FSharedPtr<FWidgetEvent>&);
	// Set drive
	bool Event_OnSetDrive(FUserInterface*, const FSharedPtr<FWidgetEvent>&);

private:
	// Root path for all relative paths
	FPath m_RootPath;
	// Current path
	FPath m_CurrentPath;
	// Selected files when multi-select is enabled
	FArray<FPath> m_SelectedPaths;
	// Enumerated drives
	FArray<FPath> m_Drives;
	// Only show these file types unless empty
	FArray<FString> m_ListFileTypes;

	// Path widget
	FTextBox* m_pPathWidget = nullptr;
	// Drive widget
	FComboBox* m_pDriveWidget = nullptr;
	// File list widget
	FListView* m_pFileListWidget = nullptr;
	// Selection group around the file list
	FSelectableWidgetGroup* m_pSelectionGroup = nullptr;
	// User-interface thread pool
	FThreadPool* m_pThreadPool = nullptr;
	// Owning User interace
	FUserInterface* m_pUserInterface = nullptr;
	// Event handler
	FWidgetEventHandler m_EventHandler;

	// Current listing job
	FJobHandle m_hListingJob;

	// Input parameters
	LParams m_ParamsIn;
};
