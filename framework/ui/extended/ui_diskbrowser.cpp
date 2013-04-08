// ----------------------------------------------------------------
// File: ui_diskbrowser.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/io/filesystem.h>
#include <framework/base/sys/threadpool.h>
#include <framework/base/adt/propertyutil.h>
#include <framework/input/inputdrv.h>
#include <framework/ui/widgets/ui_button.h>
#include <framework/ui/widgets/ui_textbox.h>
#include <framework/ui/widgets/ui_listview.h>
#include <framework/ui/widgets/ui_listwidgets.h>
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
class FFileListingJob : public FThreadPoolJob, public FTraverseCallback
{
public:
	FFileListingJob(const FPath& Path) : m_Path(Path)
	{
	}

	virtual void operator() ()
	{
		FFileSystem::Traverse(m_Path, false, this);
	}

	virtual void OnTraverseFile(const FPath& ParentDirectory, const char* pName)
	{
		m_Files.PushBack(pName);
	}

	virtual void OnTraverseDirectory(const FPath& ParentDirectory, const char* pName)
	{
		m_Subdirectories.PushBack(pName);
	}

	FPath m_Path;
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
	virtual bool OnMouseRelease(const FArrangedWidget& ArrangedWidget, const FInputState&, int Button)
	{
		ArrangedWidget.InvokeEvent("FDiskBrowser:OnSelect", FNew FWidgetEvent_Select(GetThis()));
		return true;
	}

	virtual bool OnMouseMove(const FArrangedWidget& ArrangedWidget, const FInputState& InputState)
	{
		if (InputState.IsDown(F_INPUT_MOUSE_0))
		{
			Select(ArrangedWidget);
			return true;
		}
		return false;
	}

	virtual bool OnMouseDblClick(const FArrangedWidget& ArrangedWidget, const FInputState& InputState, int Button)
	{
		ArrangedWidget.InvokeEvent("FDiskBrowser:OnOK", nullptr);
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

	GetFlagsRef().Add(FWidget::FLAG_UPDATE);

	// Create widgets
	FFileReader Reader("d:/code/jmbtech2/source/code/framework/ui/extended/ui_diskbrowser.ui");
	FPropertyTreeHashKey ChildProperties;
	F_VERIFY( FPropertyUtil::LoadText(Reader, ChildProperties, nullptr) );

	SetChild( CreateFromPropertyTree(ChildProperties) );

	// Find widgets
	m_pPathWidget = FindChild("FDiskBrowser.Path")->SafeCast<FTextBox>();
	m_pFileListWidget = FindChild("FDiskBrowser.FileList")->SafeCast<FListView>();

	// Register events
	m_EventHandler.Register("FDiskBrowser:OnOK", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnOK>(this));
	m_EventHandler.Register("FDiskBrowser:OnCancel", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnCancel>(this));
	m_EventHandler.Register("FDiskBrowser:OnSelect", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnSelect>(this));
	m_EventHandler.Register("FDiskBrowser:OnTypePath", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_OnTypePath>(this));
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
// Function:	OnFocusLost
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::OnFocusLost()
{
	m_ParamsOut.m_Result = RESULT_CANCEL;
	m_CloseEvent.Signal();
}

// ----------------------------------------------------------------
// Function:	OnChildFocusLost
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::OnChildFocusLost()
{
	OnFocusLost();
}

// ----------------------------------------------------------------
// Function:	OnRemoved
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::OnRemoved(FUserInterface*)
{
	m_ParamsOut.m_Result = RESULT_REMOVED;
	m_CloseEvent.Signal();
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

	FDelegate1<FThreadPoolJob*> FinishedCallback = FDelegate1<FThreadPoolJob*>::MemberConstruct<LThisClass, &LThisClass::OnListingFinished>(this);

	FPath Path = m_RootPath + m_RelativePath;
	FFileListingJob* pJob = FNew FFileListingJob(Path.GetDirectories());
	pJob->SetFinishedCallback(FinishedCallback);

	m_hListingJob = m_pThreadPool->ScheduleJob(pJob);
}

// ----------------------------------------------------------------
// Function:	OnListingFinished
// Description: N/A
// ----------------------------------------------------------------
void FDiskBrowser::OnListingFinished(FThreadPoolJob* pJob)
{
	F_SCOPE_LOCK_MUTEX(m_ListingMutex);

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
	F_SCOPE_LOCK_MUTEX(m_ListingMutex);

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
	for (int i = 0; i < m_ListingResult.m_Subdirectories.GetLength(); i++)
	{
		FSharedPtr<FFileListWidget> Item = FClassFactory::Create<FFileListWidget>();
		Item->SetText(m_ListingResult.m_Subdirectories[i]);
		Item->SetIcon(DirectoryIcon);

		m_pFileListWidget->AddListItem(Item);
	}

	// Add files
	for (int i = 0; i < m_ListingResult.m_Files.GetLength(); i++)
	{
		FSharedPtr<FFileListWidget> Item = FClassFactory::Create<FFileListWidget>();
		Item->SetText(m_ListingResult.m_Files[i]);
		Item->SetIcon(FileIcon);

		m_pFileListWidget->AddListItem(Item);
	}

	m_ListingResult.m_Subdirectories.Clear();
	m_ListingResult.m_Files.Clear();
	m_ListingResult.m_bFresh = false;
}

// ----------------------------------------------------------------
// Function:	Event_OnOK
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnOK(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&)
{
	m_ParamsOut.m_Path = m_RootPath + m_RelativePath;
	m_ParamsOut.m_Result = RESULT_OK;
	m_CloseEvent.Signal();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnCancel
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnCancel(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>&)
{
	m_ParamsOut.m_Result = RESULT_CANCEL;
	m_CloseEvent.Signal();
	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnSelect
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnSelect(const FArrangedWidget& ArrangedWidget, const FSharedPtr<FWidgetEvent>& Event)
{
	if (m_pThreadPool->TryWaitJob(m_hListingJob))
	{
		FSharedPtr<FFileListWidget> Item = Event->GetSource().GetWidget();
		bool bDirectory = Item->GetIcon() == DirectoryIcon;

		if (bDirectory)
		{
			m_RelativePath.StripFilename();
			m_RelativePath += FPath::DirectoryConstruct(Item->GetText());
			m_RelativePath.CleanUp();

			ScheduleListingJob();
		}
		else
		{
			m_RelativePath.StripFilename();
			m_RelativePath += FPath::FilenameConstruct(Item->GetText());
			m_pPathWidget->SetText(m_RelativePath);
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Event_OnTypePath
// Description: N/A
// ----------------------------------------------------------------
bool FDiskBrowser::Event_OnTypePath(const FArrangedWidget&, const FSharedPtr<FWidgetEvent>& Event)
{
	const FInputEvent& InputEvent = Event.DynamicCast<FWidgetEvent_Input>()->GetInputEvent();

	if (InputEvent.IsScanCodeEvent() && InputEvent.GetScanCodeEvent().GetScanCode() == F_INPUT_KEY_ENTER)
	{
		m_RelativePath = FPath::DirectoryConstruct(m_pPathWidget->GetText());
		m_RelativePath.CleanUp();

		while (!FFileSystem::DirectoryExists(m_RelativePath) && m_RelativePath.GetNumDirectories() > 0)
			m_RelativePath.PopDirectory();

		if (!FFileSystem::DirectoryExists(m_RelativePath))
			m_RelativePath = FPath::DirectoryConstruct(FFileSystem::GetCurrentDirectory());

		ScheduleListingJob();
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
FDiskBrowser::LResult FDiskBrowser::Open(FUserInterface* pUI, const LOpenParamsIn& ParamsIn, LOpenParamsOut& rParamsOut)
{
	F_ASSERT(ParamsIn.m_Layer != nullptr);

	// Create file browser object
	FSharedPtr<FDiskBrowser> FileBrowser = FClassFactory::Create<FDiskBrowser>();
	FileBrowser->m_RootPath = ParamsIn.m_RootPath;
	FileBrowser->m_RootPath.CleanUp();
	FileBrowser->m_RelativePath = ParamsIn.m_InitialPathRelative;
	FileBrowser->m_RelativePath.CleanUp();

	// Acquire user-interface lock and add file browser
	FileBrowser->Show(ParamsIn.m_Layer, ParamsIn.m_AlignRelative);

	// Wait until closed
	FileBrowser->m_CloseEvent.Wait();
	rParamsOut = FileBrowser->m_ParamsOut;

//	if (rParamsOut.m_Result != RESULT_REMOVED)
		FileBrowser->Hide();

	return rParamsOut.m_Result;
}
