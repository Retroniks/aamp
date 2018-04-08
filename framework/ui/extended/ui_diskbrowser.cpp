// ----------------------------------------------------------------
// File: ui_diskbrowser.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/system/filesystem.h>
#include <framework/base/container/propertyutil.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/input/inputdrv.h>
#include <framework/ui/widget/ui_button.h>
#include <framework/ui/widget/ui_textbox.h>
#include <framework/ui/widget/ui_combobox.h>
#include <framework/ui/widget/ui_listview.h>
#include <framework/ui/widget/ui_listwidgets.h>
#include <framework/ui/ui_commonevents.h>
#include <framework/ui/ui.h>
#include "ui_diskbrowser.h"

F_CLASS_REGISTER(FDiskBrowser);

const FHashKey FileIcon			= "FDISKBROWSER.ICON.FILE";
const FHashKey DirectoryIcon	= "FDISKBROWSER.ICON.DIRECTORY";

// ----------------------------------------------------------------
// Function:	FFileListingJob
// Description: N/A
// ----------------------------------------------------------------
class FFileListingJob : public FJob, public FFileSystemWalker
{
public:
	FFileListingJob(const FPath& Path, const FArray<FString>& ListFileTypes) : m_Path(Path), m_ListFileTypes(ListFileTypes)
	{
	}

	virtual void operator() ()
	{
		FFileSystem::Walk(m_Path, "*", false, this);

		m_FinishedCallback(this);
	}

	virtual void OnWalkFile(const FPath& BasePath, const FPath& FilePath)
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
					//m_OnListFile(Name);
					break;
				}
			}
		}
		else
		{
			// List every file
			m_Files.PushBack(FilePath);
			//m_OnListFile(Name);
		}
	}

	virtual void OnEnterDirectory(const FPath& BasePath, const FPath& DirectoryPath)
	{
		m_Subdirectories.PushBack(DirectoryPath);
		//m_OnListDirectory(Name);
	}

	FPath m_Path;
	FArray<FString> m_ListFileTypes;
	FArray<FString> m_Files;
	FArray<FString> m_Subdirectories;
	FDelegate1<FJob*> m_FinishedCallback;
};

// ----------------------------------------------------------------
// Class:		FFileListWidget
// Description: N/A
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

	virtual bool OnMouseDoubleClick(const FInputState& InputState, int Button) override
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
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::FDiskBrowser()
{
	m_pPathWidget = nullptr;
	m_pDriveWidget = nullptr;
	m_pFileListWidget = nullptr;
	m_pThreadPool = nullptr;
	m_pUserInterface = nullptr;
	m_hListingJob = F_THREADPOOL_INVALID_JOB;
}

// ----------------------------------------------------------------
// Function:	~FDiskBrowser
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::~FDiskBrowser()
{
}

// ----------------------------------------------------------------
// Function:	Setup
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	// Find widgets
	m_pPathWidget = FSafeCast<FTextBox>(FindChild("FDiskBrowser.Path"));
	m_pDriveWidget = FSafeCast<FComboBox>(FindChild("FDiskBrowser.Drive"));
	m_pFileListWidget = FSafeCast<FListView>(FindChild("FDiskBrowser.FileList"));

	// Register events
	m_EventHandler.Register("FDiskBrowser:OnOK", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnOK>(this));
	m_EventHandler.Register("FDiskBrowser:OnCancel", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnCancel>(this));
	m_EventHandler.Register("FDiskBrowser:OnSelect", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnSelect>(this));
	m_EventHandler.Register("FDiskBrowser:OnDeselect", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnDeselect>(this));
	m_EventHandler.Register("FDiskBrowser:OnDoubleClick", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnDoubleClick>(this));
	m_EventHandler.Register("FDiskBrowser:OnTypePath", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnTypePath>(this));
	m_EventHandler.Register("FDiskBrowser:OnSetDrive", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnSetDrive>(this));

	return true;
}

// ----------------------------------------------------------------
// Function:	OnKeyboardScanCode
// Description: N/A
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
// Function:	WaitListingJob
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::WaitListingJob()
{
	F_ASSERT(m_pThreadPool != nullptr);
	m_pThreadPool->WaitJob(m_hListingJob);
	m_hListingJob = F_THREADPOOL_INVALID_JOB;
}

// ----------------------------------------------------------------
// Function:	ScheduleListingJob
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::ScheduleListingJob()
{
	F_ASSERT(m_pThreadPool != nullptr);

	WaitListingJob();

	const FPath Filename = m_CurrentPath.GetFilename();

	m_CurrentPath.StripFilename();

	if (!SetDriveFromPath())
	{
		if (!m_CurrentPath.IsRelative())
			m_CurrentPath.Clear();

		// Resolve a relative path
		m_CurrentPath = FPath::ConstructDirectory(FFileSystem::DirectoryGetCurrent()) + m_CurrentPath;
		F_VERIFY(SetDriveFromPath());
	}

	m_CurrentPath.CleanUp();

	while (m_CurrentPath.GetNumDirectories() > 0 && !FFileSystem::DirectoryExists(m_CurrentPath))
		m_CurrentPath.PopDirectory();

	m_pFileListWidget->ClearList();

	// Add ".."
	if (m_CurrentPath.GetNumDirectories() > 1)
	{
		FSharedPtr<FFileListWidget> Item = New<FFileListWidget>();
		Item->SetText("..");
		Item->SetIcon(DirectoryIcon);

		m_pFileListWidget->AddListItem(Item);
	}

	if (m_ParamsIn.m_Mode == LMode::OPEN_FILE || m_ParamsIn.m_Mode == LMode::SAVE_FILE)
		m_CurrentPath.SetFilename(Filename);

	m_pPathWidget->SetText(m_CurrentPath);

	// Schedule job
	FFileListingJob* pJob = new FFileListingJob(m_CurrentPath.GetDirectories(), m_ListFileTypes);
	pJob->m_FinishedCallback = FDelegate1<FJob*>::MemberConstruct<LThisClass, &LThisClass::OnListingFinished>(GetThis());

	m_hListingJob = m_pThreadPool->ScheduleJob(pJob);
}

// ----------------------------------------------------------------
// Function:	OnListingFinished
// Description: N/A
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
		Item->SetIcon(DirectoryIcon);

		m_pFileListWidget->AddListItem(Item);
	}

	// Add files
	if (bAddFiles)
	{
		for (int i = 0; i < pListingJob->m_Files.GetNum(); i++)
		{
			FSharedPtr<FFileListWidget> Item = New<FFileListWidget>();
			Item->SetText(pListingJob->m_Files[i]);
			Item->SetIcon(FileIcon);

			m_pFileListWidget->AddListItem(Item);
		}
	}

	m_pUserInterface->UnlockMutex();
}

// ----------------------------------------------------------------
// Function:	SetDriveFromPath
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::SetDriveFromPath()
{
	const auto& Drives = m_pDriveWidget->GetValues();
	for (int i = Drives.GetNum(); i--;)
	{
		if (m_CurrentPath.GetString().BeginsWith(Drives[i], false))
		{
			m_pDriveWidget->SetSelected(i);
			return true;
		}
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_OnOK
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnOK(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
//	m_CurrentPath = m_pPathWidget->GetText();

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
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnCancel(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	CloseWindow(RETURNCODE_DISMISS);

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnSelect
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnSelect(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pThreadPool->TryWaitJob(m_hListingJob))
	{
		const FSharedPtr<FFileListWidget> Item = Event->GetSource();
		const bool bDirectory = Item->GetIcon() == DirectoryIcon;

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
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnDeselect(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnDoubleClick
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnDoubleClick(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pThreadPool->TryWaitJob(m_hListingJob))
	{
		const FSharedPtr<FFileListWidget> Item = Event->GetSource();
		const bool bDirectory = Item->GetIcon() == DirectoryIcon;

		if (bDirectory)
		{
			m_CurrentPath.StripFilename();
			m_CurrentPath += FPath::ConstructDirectory(Item->GetText());

			ScheduleListingJob();
		}
		else if (m_ParamsIn.m_Mode == LMode::OPEN_FILE)
			CloseWindow(RETURNCODE_OK);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnTypePath
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnTypePath(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FInputEvent& InputEvent = FSafeCast<FWidgetEvent_Input>(Event)->GetInputEvent();

	if (InputEvent.IsTextEvent() || (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().IsPress()))
	{
		const FString& Text = m_pPathWidget->GetText();
		const FPath Path = FPath::ConstructAuto(Text);

		if (Path.IsDirectoryPath() || FFileSystem::DirectoryExists(Path))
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
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::LReturnCode FDiskBrowser::Open(FUserInterface* pUI, const LParams& ParamsIn, LResult& rParamsOut)
{
	F_ASSERT(ParamsIn.m_LayerLayout != nullptr);

	FSharedPtr<FDiskBrowser> DiskBrowser = pUI->InstanceLayout("ui_diskbrowser");
	return DiskBrowser->OpenHelper(pUI, ParamsIn, rParamsOut);
}

// ----------------------------------------------------------------
// Function:	OpenHelper
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::LReturnCode FDiskBrowser::OpenHelper(FUserInterface* pUI, const LParams& ParamsIn, LResult& rParamsOut)
{
	m_ParamsIn = ParamsIn;
	m_CurrentPath = ParamsIn.m_InitialPath;
	m_ListFileTypes = ParamsIn.m_ListFileTypes;
	m_pThreadPool = pUI->GetThreadPool();
	m_pUserInterface = pUI;

	if (m_CurrentPath.IsEmpty())
		m_CurrentPath = FPath::ConstructDirectory(FFileSystem::DirectoryGetCurrent());

	// Add drives
	const FArray<FString>& Drives = FFileSystem::EnumerateDrives();
	if (Drives.IsEmpty())
		m_pDriveWidget->SetStyle("HIDDEN");
	else
		m_pDriveWidget->SetValues(Drives);

	ScheduleListingJob();

	// Open window and wait until closed
	OpenWindow(ParamsIn.m_LayerLayout, ParamsIn.m_AlignRelative, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_ANIMATE | FLayer::FLAG_DIM_BACKGROUND, true);

	rParamsOut.m_Path = m_CurrentPath;

	return GetReturnCode();
}
