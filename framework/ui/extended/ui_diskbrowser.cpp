// ----------------------------------------------------------------
// File: ui_diskbrowser.cpp
//
// Copyright (C) Markus Buretorp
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

const FHashKey DriveIcon		= "FDISKBROWSER.ICON.DRIVE";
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
		FFileSystem::Walk(m_Path, false, this);
	}

	virtual void OnWalkFile(const FPath& ParentDirectory, const FPath& Name)
	{
		if (m_ListFileTypes.IsNonEmpty())
		{
			// Only list files with a type that can be found in m_ListFileTypes
			FString NameLower = Name;
			NameLower.MakeLowerCase();

			for (int i = 0; i < m_ListFileTypes.GetNum(); i++)
			{
				if (NameLower.Find(m_ListFileTypes[i]) != -1)
				{
					// Found
					m_Files.PushBack(Name);
					break;
				}
			}
		}
		else
		{
			// List every file
			m_Files.PushBack(Name);
		}
	}

	virtual void OnEnterDirectory(const FPath& ParentDirectory, const FPath& Name)
	{
		m_Subdirectories.PushBack(Name);
	}

	FPath m_Path;
	FArray<FString> m_ListFileTypes;
	FArray<FString> m_Files;
	FArray<FString> m_Subdirectories;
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

	virtual bool OnMouseDblClick(const FInputState& InputState, int Button) override
	{
		InvokeEvent("FDiskBrowser:OnDblClick", new FWidgetEvent);
		return true;
	}
};

// ----------------------------------------------------------------
// Function:	FDiskBrowser
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::FDiskBrowser()
{
	m_pThreadPool = nullptr;
	m_hListingJob = F_THREADPOOL_INVALID_JOB;
	m_bNeedRefresh = true;
}

// ----------------------------------------------------------------
// Function:	~FDiskBrowser
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::~FDiskBrowser()
{
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Construct(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	// Find widgets
	m_pPathWidget = FSafeCast<FTextBox>(FindChild("FDiskBrowser.Path"));
	m_pFileListWidget = FSafeCast<FListView>(FindChild("FDiskBrowser.FileList"));

	// Register events
	m_EventHandler.Register("FDiskBrowser:OnOK", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnOK>(this));
	m_EventHandler.Register("FDiskBrowser:OnCancel", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnCancel>(this));
	m_EventHandler.Register("FDiskBrowser:OnSelect", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnSelect>(this));
	m_EventHandler.Register("FDiskBrowser:OnDeselect", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnDeselect>(this));
	m_EventHandler.Register("FDiskBrowser:OnDblClick", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnDblClick>(this));
	m_EventHandler.Register("FDiskBrowser:OnTypePath", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnTypePath>(this));
	m_EventHandler.Register("FDiskBrowser:OnSetDrive", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnSetDrive>(this));

	// Add drives
	FSharedPtr<FComboBox> DriveWidget = FindChild("FDiskBrowser.Drive");
	if (DriveWidget)
	{
		const FArray<FString>& Drives = FFileSystem::EnumerateDrives();
		DriveWidget->SetDropDownValues(Drives);
		DriveWidget->SetSelected(0);
		//DriveWidget->SetStyle("HIDDEN");
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	OnArrange
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::OnArrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, FArrangedWidget& rArrangedWidget)
{
	m_pThreadPool = rArrangedWidget.GetUserInterface()->GetThreadPool();

	if (m_bNeedRefresh)
	{
		m_bNeedRefresh = false;
		ScheduleListingJob();
	}

	UpdateFromListingResult();

	LSuperClass::OnArrange(pStyleSheet, pTextProcessor, rArrangedWidget);
}

// ----------------------------------------------------------------
// Function:	WaitListingJob
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::WaitListingJob()
{
	F_ASSERT(m_pThreadPool != nullptr);
	m_pThreadPool->WaitJob(m_hListingJob);
}

// ----------------------------------------------------------------
// Function:	ScheduleListingJob
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::ScheduleListingJob()
{
	F_ASSERT(m_pThreadPool != nullptr);

	WaitListingJob();

	FDelegate1<FJob*> FinishedCallback = FDelegate1<FJob*>::MemberConstruct<LThisClass, &LThisClass::OnListingFinished>(this);

	FPath Path = m_RootPath + m_RelativePath;
	FFileListingJob* pJob = new FFileListingJob(Path.GetDirectories(), m_ListFileTypes);
	pJob->SetFinishedCallback(FinishedCallback);

	m_hListingJob = m_pThreadPool->ScheduleJob(pJob);
}

// ----------------------------------------------------------------
// Function:	OnListingFinished
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::OnListingFinished(FJob* pJob)
{
	F_CRITICAL_SECTION_SCOPE(m_ListingMutex);

	FFileListingJob* pListJob = (FFileListingJob*)pJob;
	m_ListingResult.m_Subdirectories = pListJob->m_Subdirectories;
	m_ListingResult.m_Files = pListJob->m_Files;
	m_ListingResult.m_bFresh = true;
}

// ----------------------------------------------------------------
// Function:	UpdateFromListingResult
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::UpdateFromListingResult()
{
	F_CRITICAL_SECTION_SCOPE(m_ListingMutex);

	if (!m_ListingResult.m_bFresh)
		return;

	m_pPathWidget->SetText(m_RelativePath);
	m_pFileListWidget->ClearList();

	// Add ".."
	if (m_RelativePath.GetNumDirectories() > 0)
	{
		FSharedPtr<FFileListWidget> Item = FClassFactory::Create<FFileListWidget>();
		Item->SetText("..");
		Item->SetIcon(DirectoryIcon);

		m_pFileListWidget->AddListItem(Item);
	}

	// Add directories
	for (int i = 0; i < m_ListingResult.m_Subdirectories.GetNum(); i++)
	{
		FSharedPtr<FFileListWidget> Item = FClassFactory::Create<FFileListWidget>();
		Item->SetText(m_ListingResult.m_Subdirectories[i]);
		Item->SetIcon(DirectoryIcon);

		m_pFileListWidget->AddListItem(Item);
	}

	// Add files
	if (!m_ParamsIn.m_bBrowseDirectories)
	{
		for (int i = 0; i < m_ListingResult.m_Files.GetNum(); i++)
		{
			FSharedPtr<FFileListWidget> Item = FClassFactory::Create<FFileListWidget>();
			Item->SetText(m_ListingResult.m_Files[i]);
			Item->SetIcon(FileIcon);

			m_pFileListWidget->AddListItem(Item);
		}
	}

	m_ListingResult.m_Subdirectories.Clear();
	m_ListingResult.m_Files.Clear();
	m_ListingResult.m_bFresh = false;
}

// ----------------------------------------------------------------
// Function:	Event_OnOK
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnOK(FUserInterface*, const FSharedPtr<FWidgetEvent>&)
{
	if (m_ParamsIn.m_bBrowseDirectories && m_RelativePath.IsFilePath())
	{
		// In directory mode we have to convert the filename, which actually is a directory name, to a directory path object
		const FString Filename = m_RelativePath.GetFilename();
		m_RelativePath.StripFilename();
		m_RelativePath += FPath::ConstructDirectory(Filename);
	}

	m_ParamsOut.m_Path = m_RootPath + m_RelativePath;
	m_ParamsOut.m_RelativePath = m_RelativePath;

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

		if (bDirectory && m_ParamsIn.m_bBrowseDirectories || !bDirectory && !m_ParamsIn.m_bBrowseDirectories)
		{
			m_RelativePath.StripFilename();
			m_RelativePath += FPath::ConstructFilename(Item->GetText());
			m_pPathWidget->SetText(m_RelativePath);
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
// Function:	Event_OnDblClick
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnDblClick(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pThreadPool->TryWaitJob(m_hListingJob))
	{
		const FSharedPtr<FFileListWidget> Item = Event->GetSource();
		const bool bDirectory = Item->GetIcon() == DirectoryIcon;

		if (bDirectory)
		{
			m_RelativePath.StripFilename();
			m_RelativePath += FPath::ConstructDirectory(Item->GetText());
			m_RelativePath.CleanUp();

			ScheduleListingJob();
		}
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

	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_RETURN)
	{
		m_RelativePath = FPath::ConstructDirectory(m_pPathWidget->GetText());
		m_RelativePath.CleanUp();

		while (!FFileSystem::DirectoryExists(m_RelativePath) && m_RelativePath.GetNumDirectories() > 0)
			m_RelativePath.PopDirectory();

		if (!FFileSystem::DirectoryExists(m_RelativePath))
			m_RelativePath = FPath::ConstructDirectory(FFileSystem::DirectoryGetCurrent());

		ScheduleListingJob();
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnSetDrive
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnSetDrive(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	//FSharedPtr<FComboBox> ComboBox = Event->GetSource();
	//const FString& Drive = ComboBox->GetSelectedValue();

	return true;
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::LReturnCode FDiskBrowser::Open(FUserInterface* pUI, const LOpenParamsIn& ParamsIn, LOpenParamsOut& rParamsOut)
{
	F_ASSERT(ParamsIn.m_Layer != nullptr);

	const auto& Layout = pUI->GetLayout("ui_diskbrowser");

	FSharedPtr<FDiskBrowser> DiskBrowser = CreateFromLayout(Layout);
	DiskBrowser->m_ParamsIn = ParamsIn;
	DiskBrowser->m_RootPath = ParamsIn.m_RootPath;
	DiskBrowser->m_RootPath.CleanUp();
	DiskBrowser->m_RelativePath = ParamsIn.m_InitialPathRelative;
	DiskBrowser->m_RelativePath.CleanUp();
	DiskBrowser->m_ListFileTypes = ParamsIn.m_ListFileTypes;
	DiskBrowser->OpenWindow(pUI, ParamsIn.m_Layer, ParamsIn.m_AlignRelative, FLayer::LAYERSIZERULE_FILL, FLayer::FLAG_ANIMATE | FLayer::FLAG_DIM_BACKGROUND, true);

	rParamsOut = DiskBrowser->m_ParamsOut;

	return DiskBrowser->GetReturnCode();
}
