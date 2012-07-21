// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_tabpanel.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/widgets/ui_label.h>
#include <framework/ui/widgets/ui_button.h>
#include "ui_tabpanel.h"

F_CLASS_REGISTER(FTabPanel);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTabPanel
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTabPanel::FTabPanel()
{
	m_iActiveTab = 0;
	m_LongNameLabel = FClassFactory::Create<FLabel>();
	m_LongNameLabel->SetMargin(FCanvasMargin(4, 0));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTabPanel::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_EventDispatcher.Register("OnClickTab", FUIDelegate::MemberConstruct<LThisClass, &LThisClass::OnClickTab>(this));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTabPanel::OnArrange(const FUIStyle* pStyle, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	const FCanvasRect& LayoutRect = rArrangedWidget.GetLayoutRect();
	const int nTabs = m_Tabs.GetLength();

	int TabBarWidth = 0;
	int TabBarHeight = 0;

	// Arrange tab buttons
	for (int i = nTabs; i--;)
	{
		FButton* pButton = m_Tabs[i].m_Button;
		ivec2 DesiredSize = pButton->GetDesiredSize(pStyle, LayoutRect);

		FCanvasRect ButtonRect = FCanvasRect::SizeConstruct(DesiredSize);
		ButtonRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, -TabBarWidth);

		TabBarWidth += DesiredSize.x;
		TabBarHeight = FMax(TabBarHeight, DesiredSize.y);

		rArrangedWidget.ArrangeChild(pStyle, rAllocator, pButton, ButtonRect);
	}

	// Long name label
	if (m_Tabs.IsValidIndex(m_iActiveTab))
	{
		FCanvasRect LabelRect = FCanvasRect::SizeConstruct(LayoutRect.GetTopLeftPosition(), ivec2(LayoutRect.GetWidth() - TabBarWidth, TabBarHeight));

		m_LongNameLabel->SetText(m_Tabs[m_iActiveTab].m_LongName);
		LabelRect = m_LongNameLabel->Align(pStyle, LabelRect);

		rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_LongNameLabel, LabelRect);
	}

	// Arrange tab content
	if (m_Tabs.IsValidIndex(m_iActiveTab))
	{
		FCanvasRect ChildRect = LayoutRect;
		ChildRect.MoveTop(TabBarHeight);
		rArrangedWidget.ArrangeChild(pStyle, rAllocator, m_Tabs[m_iActiveTab].m_Widget, ChildRect);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTabPanel::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	FString TabName = Properties.GetValue<FString>("LAYOUTTABNAME");
	FString LongName = Properties.GetValue<FString>("LAYOUTTABNAMELONG");

	AddTab(TabName, LongName, Widget);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FTabPanel::AddTab(const FString& ShortName, const FString& LongName, const FSharedPtr<FWidget>& Widget)
{
	LTab Tab;
	Tab.m_Widget = Widget;
	Tab.m_Button = FClassFactory::Create<FButton>();
	Tab.m_Button->SetText(ShortName);
	Tab.m_Button->SetType(FButton::TYPE_TAB);
	Tab.m_Button->SetClickEvent("OnClickTab");
	Tab.m_LongName = LongName;

	m_Tabs.PushBack(Tab);

	UpdateButtonStatus();

	return m_Tabs.GetLength() - 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnClickTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTabPanel::OnClickTab(const FSharedPtr<FUIEvent>& Event)
{
	const FSharedPtr<FButton>& Source = Event->GetSource();
	const int nTabs = m_Tabs.GetLength();

	for (int iTab = 0; iTab < nTabs; iTab++)
	{
		if (m_Tabs[iTab].m_Button == Source)
		{
			m_iActiveTab = iTab;
			break;
		}
	}

	UpdateButtonStatus();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	UpdateButtonStatus
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTabPanel::UpdateButtonStatus()
{
	const int nTabs = m_Tabs.GetLength();

	for (int iTab = 0; iTab < nTabs; iTab++)
	{
		FButton::LStatus Status = m_iActiveTab == iTab ? FButton::STATUS_DOWN : FButton::STATUS_UP;
		m_Tabs[iTab].m_Button->SetStatus(Status);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetChildren
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTabPanel::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	const int nTabs = m_Tabs.GetLength();

	rArray.Clear();
	rArray.Reserve(nTabs);

	for (int iTab = 0; iTab < nTabs; iTab++)
		rArray.PushBack(m_Tabs[iTab].m_Button);
}
