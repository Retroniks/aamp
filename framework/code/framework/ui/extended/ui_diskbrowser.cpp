// ----------------------------------------------------------------
// File: ui_diskbrowser.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/platform/filesystem.h>
#include <framework/base/container/propertyutil.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/io/virtualfilesystem.h>
#include <framework/input/inputdrv.h>
#include <framework/ui/widget/ui_button.h>
#include <framework/ui/widget/ui_textbox.h>
#include <framework/ui/widget/ui_combobox.h>
#include <framework/ui/widget/ui_listview.h>
#include <framework/ui/widget/ui_listwidgets.h>
#include <framework/ui/widget/ui_selectablewidget.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui.h>
#include "ui_diskbrowser.h"

F_CLASS_REGISTER(FDiskBrowser);

static constexpr FHashKey FILE_ICON = "FDISKBROWSER.ICON.FILE";
static constexpr FHashKey DIRECTORY_ICON = "FDISKBROWSER.ICON.DIRECTORY";

// ----------------------------------------------------------------
// Function:	FFileListingJob
// Description:	N/A
// ----------------------------------------------------------------
class FFileListingJob : public FJob, public FFileSystemWalker
{
public:
	FFileListingJob(const FPath& Path, const FArray<FString>& ListFileTypes, bool bUseVirtualFileSystem)
		: m_Path(Path)
		, m_ListFileTypes(ListFileTypes)
		, m_bUseVirtualFileSystem(bUseVirtualFileSystem)
	{
	}

	virtual void operator() ()
	{
		if (m_bUseVirtualFileSystem)
			FVirtualFileSystem::Walk(m_Path, "*", false, *this);
		else
			FFileSystem::Walk(m_Path, "*", false, *this);

		m_FinishedCallback(this);
	}

	virtual void OnWalkFile(const FPath& /*BasePath*/, const FPath& FilePath)
	{
		if (m_ListFileTypes.IsNonEmpty())
		{
			FString FileExtension = FilePath.GetFileExtension();
			FileExtension.MakeLowerCase();

			// Only list files with a type that can be found in m_ListFileTypes
			for (int i = 0; i < m_ListFileTypes.GetNum(); i++)
			{
				if (FileExtension == m_ListFileTypes[i])
				{
					// Found
					m_Files.PushBack(FilePath);
					break;
				}
			}
		}
		else
		{
			// List every file
			m_Files.PushBack(FilePath);
		}
	}

	virtual void OnEnterDirectory(const FPath& /*BasePath*/, const FPath& DirectoryPath)
	{
		m_Subdirectories.PushBack(DirectoryPath);
	}

	FPath m_Path;
	FArray<FString> m_ListFileTypes;
	bool m_bUseVirtualFileSystem;
	FArray<FString> m_Files;
	FArray<FString> m_Subdirectories;
	FDelegate<void(FJob*)> m_FinishedCallback;
};

// ----------------------------------------------------------------
// Class:		FFileListWidget
// Description:	N/A
// ----------------------------------------------------------------
class FFileListWidget : public FIconStringListWidget
{
	F_CLASS_DECLARE(FFileListWidget, FIconStringListWidget);

public:
	virtual void OnSelect(FSelectableWidgetGroup*) override
	{
		InvokeEvent("FDiskBrowser:OnSelect", new FWidgetEvent);
	}

	virtual void OnDeselect(FSelectableWidgetGroup*) override
	{
		InvokeEvent("FDiskBrowser:OnDeselect", new FWidgetEvent);
	}

	virtual bool OnMouseDoubleClick(const FInputState&, int Button) override
	{
		if (Button == F_INPUT_MOUSE_0)
			InvokeEvent("FDiskBrowser:OnDoubleClick", new FWidgetEvent);

		return true;
	}

	virtual bool OnKeyboardScanCode(const FInputState& InputState, const FInputEvent& InputEvent, const FInputEventScanCode& InputScanCode) override
	{
		if (InputScanCode.IsPress() && InputScanCode.GetScanCode() == F_INPUT_KEY_RETURN)
		{
			InvokeEvent("FDiskBrowser:OnDoubleClick", new FWidgetEvent);
			return true;
		}

		return LSuperClass::OnKeyboardScanCode(InputState, InputEvent, InputScanCode);
	}
};

// ----------------------------------------------------------------
// Function:	FDiskBrowser
// Description:	N/A
// ----------------------------------------------------------------
FDiskBrowser::FDiskBrowser()
{
}

// ----------------------------------------------------------------
// Function:	~FDiskBrowser
// Description:	N/A
// ----------------------------------------------------------------
FDiskBrowser::~FDiskBrowser()
{
}

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	// Find widgets
	m_pPathWidget = FSafeCast<FTextBox>(FindChildChecked("FDiskBrowser.Path"));
	m_pDriveWidget = FSafeCast<FComboBox>(FindChildChecked("FDiskBrowser.Drive"));
	m_pFileListWidget = FSafeCast<FListView>(FindChildChecked("FDiskBrowser.FileList"));
	m_pSelectionGroup = FSafeCast<FSelectableWidgetGroup>(FindChildChecked("FDiskBrowser.SelectionGroup"));

	// Register events
	m_EventHandler.Register("FDiskBrowser:OnOK", FDelegateFactory::Create<&LThisClass::Event_OnOK>(this));
	m_EventHandler.Register("FDiskBrowser:OnCancel", FDelegateFactory::Create<&LThisClass::Event_OnCancel>(this));
	m_EventHandler.Register("FDiskBrowser:OnSelect", FDelegateFactory::Create<&LThisClass::Event_OnSelect>(this));
	m_EventHandler.Register("FDiskBrowser:OnDeselect", FDelegateFactory::Create<&LThisClass::Event_OnDeselect>(this));
	m_EventHandler.Register("FDiskBrowser:OnDoubleClick", FDelegateFactory::Create<&LThisClass::Event_OnDoubleClick>(this));
	m_EventHandler.Register("FDiskBrowser:OnTypePath", FDelegateFactory::Create<&LThisClass::Event_OnTypePath>(this));
	m_EventHandler.Register("FDiskBrowser:OnSetDrive", FDelegateFactory::Create<&LThisClass::Event_OnSetDrive>(this));

	return true;
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::OnKeyboardScanCode(const FInputState& InputState, const FInputEvent& InputEvent, const FInputEventScanCode& InputScanCode)
{
	if (InputScanCode.IsPress())
	{
		switch (InputScanCode.GetScanCode())
		{
		case F_INPUT_KEY_UP:
		case F_INPUT_KEY_DOWN:
			if (m_pFileListWidget->GetNumListItems() > 0)
			{
				// Select first
				FSharedPtr<FSelectableWidget> ListItem = m_pFileListWidget->GetListItem(0);
				ListItem->Select(F_WIDGET_SELECT_MODE_SET);
			}
			return true;
		default:
			break;
		}
	}

	return LSuperClass::OnKeyboardScanCode(InputState, InputEvent, InputScanCode);
}

// ----------------------------------------------------------------
// Function:	OpenHelper
// Description:	N/A
// ----------------------------------------------------------------
FDiskBrowser::LReturnCode FDiskBrowser::OpenHelper(FUserInterface* pUI, const LParams& ParamsIn, LResult& rParamsOut)
{
	m_pUserInterface = pUI;
	m_pThreadPool = pUI->GetThreadPool();
	m_ParamsIn = ParamsIn;
	m_ListFileTypes = ParamsIn.m_ListFileTypes;
	m_RootPath = FFileSystem::GetCurrentDirectory();

	if (IsLockedRoot())
	{
		F_ASSERT(ParamsIn.m_InitialPath.IsRelative());

		if (ParamsIn.m_bUseVirtualFileSystem)
			m_RootPath = ParamsIn.m_LockedRootPath;
		else if (ParamsIn.m_LockedRootPath.IsRelative())
			m_RootPath += ParamsIn.m_LockedRootPath;
		else
			m_RootPath = ParamsIn.m_LockedRootPath;

		m_RootPath.Normalize();
		m_CurrentPath = ParamsIn.m_InitialPath;
	}
	else
	{
		m_CurrentPath = ParamsIn.m_InitialPath;
		m_CurrentPath.Normalize();

		if (m_CurrentPath.IsEmpty())
			m_CurrentPath = m_RootPath;
	}

	// Add drives
	if (IsLockedRoot())
	{
		m_Drives = { m_RootPath };
		m_pDriveWidget->SetValues({ m_RootPath });
		m_pDriveWidget->SetSelected(0);
	}
	else
	{
		m_Drives = FFileSystem::EnumerateDrives();

		if (m_Drives.IsEmpty())
			m_pDriveWidget->SetHidden(true);
		else
			m_pDriveWidget->SetValues(FArray<FString>(m_Drives));
	}

	m_pSelectionGroup->SetMultiSelect(IsMultiSelect());

	// Schedule initial listing
	ScheduleListingJob();

	// Open window and wait until closed
	OpenWindow(ParamsIn.m_LayerLayout, ParamsIn.m_AlignRelative, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_ANIMATE | FLayer::FLAG_DIM_BACKGROUND, true);

	const LReturnCode ReturnCode = GetReturnCode();

	// Return selected paths. In multi-select mode they were collected before closing
	if (ReturnCode == RETURNCODE_OK && !IsMultiSelect())
		m_SelectedPaths = { m_CurrentPath };

	rParamsOut.m_Paths = m_SelectedPaths;

	return ReturnCode;
}

// ----------------------------------------------------------------
// Function:	IsLockedRoot
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::IsLockedRoot() const
{
	return m_ParamsIn.m_LockedRootPath.IsEmpty() == false;
}

// ----------------------------------------------------------------
// Function:	DirectoryExists
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::DirectoryExists(const FPath& Path) const
{
	if (m_ParamsIn.m_bUseVirtualFileSystem)
		return FVirtualFileSystem::DirectoryExists(Path);
	else
		return FFileSystem::DirectoryExists(Path);
}

// ----------------------------------------------------------------
// Function:	WaitListingJob
// Description:	N/A
// ----------------------------------------------------------------
void FDiskBrowser::WaitListingJob()
{
	F_ASSERT(m_pThreadPool != nullptr);
	m_pThreadPool->WaitJob(m_hListingJob);
	m_hListingJob.Invalidate();
}

// ----------------------------------------------------------------
// Function:	ScheduleListingJob
// Description:	N/A
// ----------------------------------------------------------------
void FDiskBrowser::ScheduleListingJob()
{
	F_ASSERT(m_pThreadPool != nullptr);

	WaitListingJob();

	if (m_ParamsIn.m_Mode == LMode::OPEN_DIRECTORY)
		m_CurrentPath.StripFilename();

	if (IsLockedRoot())
	{
		// If root path is locked m_CurrentPath should always be relative, and it is not allowed to escape the locked root
		if (m_CurrentPath.IsEscaping())
			m_CurrentPath.Clear();
	}
	else
	{
		// If path is not locked m_CurrentPath should be absolute
		if (m_CurrentPath.IsRelative())
		{
			m_CurrentPath = m_RootPath + m_CurrentPath;
			m_CurrentPath.Normalize();
		}

		if (!SetDriveFromPath())
			m_CurrentPath.Clear();
	}

	// Ensure path is normalized
	m_CurrentPath.Normalize();

	// Erase non-existing directories from path
	if (!m_CurrentPath.IsNetworkPath())
	{
		while (m_CurrentPath.GetNumDirectories() > 0 && !DirectoryExists(m_CurrentPath.GetAbsolute(m_RootPath).GetDirectories()))
			m_CurrentPath.PopDirectory();
	}

	// Update widgets
	m_pUserInterface->LockMutex();
	m_pSelectionGroup->SelectNone(false);
	m_pFileListWidget->ClearList();

	// Add ".."
	if (m_CurrentPath.GetNumDirectories() > 0)
	{
		FSharedPtr<FFileListWidget> Item = New<FFileListWidget>();
		Item->SetText("..");
		Item->SetIcon(DIRECTORY_ICON);

		m_pFileListWidget->AddListItem(Item);
	}

	m_pPathWidget->SetText(m_CurrentPath);
	m_pUserInterface->UnlockMutex();

	// Schedule job
	FFileListingJob* pJob = new FFileListingJob(m_CurrentPath.GetAbsolute(m_RootPath).GetDirectories(), m_ListFileTypes, m_ParamsIn.m_bUseVirtualFileSystem);
	pJob->m_FinishedCallback = FDelegateFactory::Create<&LThisClass::OnListingFinished>(GetThis());

	m_hListingJob = m_pThreadPool->Schedule(pJob);
}

// ----------------------------------------------------------------
// Function:	OnListingFinished
// Description:	N/A
// ----------------------------------------------------------------
void FDiskBrowser::OnListingFinished(FJob* pJob)
{
	const auto ComparePath = [](const FString& a, const FString& b, void*) { return a.CompareCaseInsensitive(b) < 0; };
	const bool bAddFiles = m_ParamsIn.m_Mode != LMode::OPEN_DIRECTORY;

	FFileListingJob* pListingJob = (FFileListingJob*)pJob;

	// Sort
	pListingJob->m_Subdirectories.Sort(ComparePath);
	if (bAddFiles)
		pListingJob->m_Files.Sort(ComparePath);

	m_pUserInterface->LockMutex();

	// Add directories
	for (int i = 0; i < pListingJob->m_Subdirectories.GetNum(); i++)
	{
		FSharedPtr<FFileListWidget> Item = New<FFileListWidget>();
		Item->SetText(pListingJob->m_Subdirectories[i]);
		Item->SetIcon(DIRECTORY_ICON);

		m_pFileListWidget->AddListItem(Item);
	}

	// Add files
	if (bAddFiles)
	{
		for (int i = 0; i < pListingJob->m_Files.GetNum(); i++)
		{
			FSharedPtr<FFileListWidget> Item = New<FFileListWidget>();
			Item->SetText(pListingJob->m_Files[i]);
			Item->SetIcon(FILE_ICON);

			m_pFileListWidget->AddListItem(Item);
		}
	}

	m_pUserInterface->UnlockMutex();
}

// ----------------------------------------------------------------
// Function:	SetDriveFromPath
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::SetDriveFromPath()
{
	F_ASSERT(IsLockedRoot() == false);

	if (m_CurrentPath.IsNetworkPath())
	{
		m_pDriveWidget->SetSelected(-1);
		return true;
	}

	const FPath Drive = m_CurrentPath.GetDrive();
	for (int i = m_Drives.GetNum(); i--;)
	{
		if (Drive == m_Drives[i])
		{
			m_pDriveWidget->SetSelected(i);
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	IsMultiSelect
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::IsMultiSelect() const
{
	return m_ParamsIn.m_bMultiSelect && m_ParamsIn.m_Mode == LMode::OPEN_FILE;
}

// ----------------------------------------------------------------
// Function:	CollectSelection
// Description:	Must be called before closing the window
// ----------------------------------------------------------------
void FDiskBrowser::CollectSelection()
{
	m_SelectedPaths.Clear();

	// Walk the list to get the files in list order
	for (int i = 0; i < m_pFileListWidget->GetNumListItems(); i++)
	{
		const FSharedPtr<FFileListWidget> Item = m_pFileListWidget->GetListItem(i);
		if (!Item->IsSelected() || Item->GetIcon() != FILE_ICON)
			continue;

		FPath Path = m_CurrentPath;
		Path.StripFilename();
		Path += FPath::ConstructFilename(Item->GetText());
		m_SelectedPaths.PushBack(Path);
	}

	// Nothing selected in the list, so use the typed filename
	if (m_SelectedPaths.IsEmpty() && m_CurrentPath.IsFilePath())
		m_SelectedPaths.PushBack(m_CurrentPath);
}

// ----------------------------------------------------------------
// Function:	Event_OnOK
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnOK(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
//	m_CurrentPath = m_pPathWidget->GetText();

	if (IsMultiSelect())
		CollectSelection();

	if (m_ParamsIn.m_Mode == LMode::OPEN_DIRECTORY && m_CurrentPath.IsFilePath())
	{
		// In directory mode we have to convert the filename, which actually is a directory name, to a directory path object
		const FString Filename = m_CurrentPath.GetFilename();
		m_CurrentPath.StripFilename();
		m_CurrentPath += FPath::ConstructDirectory(Filename);
	}

	CloseWindow(RETURNCODE_OK);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnCancel
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	CloseWindow(RETURNCODE_DISMISS);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnSelect
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnSelect(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pThreadPool->TryWaitJob(m_hListingJob))
	{
		const FSharedPtr<FFileListWidget> Item = Event->GetSource();
		const bool bDirectory = Item->GetIcon() == DIRECTORY_ICON;

		if ((bDirectory && m_ParamsIn.m_Mode == LMode::OPEN_DIRECTORY) || (!bDirectory && m_ParamsIn.m_Mode != LMode::OPEN_DIRECTORY))
		{
			m_CurrentPath.StripFilename();
			m_CurrentPath += FPath::ConstructFilename(Item->GetText());
			m_pPathWidget->SetText(m_CurrentPath);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnDeselect
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnDeselect(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnDoubleClick
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnDoubleClick(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pThreadPool->TryWaitJob(m_hListingJob))
	{
		const FSharedPtr<FFileListWidget> Item = Event->GetSource();
		const bool bDirectory = Item->GetIcon() == DIRECTORY_ICON;

		if (bDirectory)
		{
			m_CurrentPath.StripFilename();
			m_CurrentPath += FPath::ConstructDirectory(Item->GetText());

			ScheduleListingJob();
		}
		else if (m_ParamsIn.m_Mode == LMode::OPEN_FILE)
		{
			if (IsMultiSelect())
				CollectSelection();

			CloseWindow(RETURNCODE_OK);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnTypePath
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnTypePath(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FInputEvent& InputEvent = FSafeCast<FWidgetEvent_Input>(Event)->GetInputEvent();

	if (InputEvent.IsTextEvent() || (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().IsPress()))
	{
		const FString& Text = m_pPathWidget->GetText();
		const FPath Path = FPath::ConstructAuto(Text);

		if (Path.IsDirectoryPath() || DirectoryExists(Path.GetAbsolute(m_RootPath)))
			m_CurrentPath = FPath::ConstructDirectory(Text);
		else
			m_CurrentPath = FPath::ConstructFilename(Text);
	}

	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().IsPress() && InputEvent.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_RETURN)
		ScheduleListingJob();

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnSetDrive
// Description:	N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnSetDrive(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FComboBox> ComboBox = Event->GetSource();
	const FString& Drive = ComboBox->GetSelectedValue();

	m_CurrentPath = FPath::ConstructDirectory(Drive);

	ScheduleListingJob();

	return true;
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
FDiskBrowser::LReturnCode FDiskBrowser::Open(FUserInterface* pUI, const LParams& ParamsIn, LResult& rParamsOut)
{
	F_ASSERT(ParamsIn.m_LayerLayout != nullptr);

	FSharedPtr<FDiskBrowser> DiskBrowser = pUI->InstanceLayout("ui_diskbrowser");
	return DiskBrowser->OpenHelper(pUI, ParamsIn, rParamsOut);
}
