// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: ui_tablayout.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/ui/widgets/ui_label.h>
#include <framework/ui/widgets/ui_button.h>
#include "ui_tablayout.h"

F_CLASS_REGISTER(FTabLayout);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FTabLayout
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FTabLayout::FTabLayout()
{
	m_iActiveTab = 0;
	m_LongNameLabel = FClassFactory::Create<FLabel>();
	m_LongNameLabel->SetStyle("FTABLAYOUT.LONGNAME");
	m_BackgroundWidget = FClassFactory::Create<FWidget>();
	m_BackgroundWidget ->SetStyle("FTABLAYOUT.TABBACKGROUND");
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Construct
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FTabLayout::Construct(const FPropertyTreeHashKey& Properties)
{
	if (!LSuperClass::Construct(Properties))
		return false;

	m_LongNameLabel->Construct(Properties.GetContainer("TABLAYOUT.LONGNAME"));
	m_BackgroundWidget->Construct(Properties.GetContainer("TABLAYOUT.BACKGROUND"));

	m_EventHandler.Register("OnClickTab", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::OnClickTab>(this));

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnArrange
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTabLayout::OnArrange(const FStyleSheet* pStyleSheet, FArrangedWidget& rArrangedWidget, FMemoryAllocatorLinear& rAllocator)
{
	const FCanvasRect& LayoutRect = rArrangedWidget.GetLayoutRect(pStyleSheet);
	const int nTabs = m_Tabs.GetLength();

	FCanvasRect TabBounds(F_INT16_MAX, F_INT16_MAX, F_INT16_MIN, F_INT16_MIN);

	// Arrange tabs
	for (int i = nTabs; i--;)
	{
		FButton* pButton = m_Tabs[i].m_Button;
		ivec2 DesiredSize = pButton->GetDesiredSize(pStyleSheet, LayoutRect);

		FCanvasRect TabRect = FCanvasRect::SizeConstruct(DesiredSize);
		TabRect.Align(LayoutRect, F_RECT_HALIGN_RIGHT, F_RECT_VALIGN_TOP, -TabBounds.GetWidth());

		TabBounds.Union(TabRect);
		m_Tabs[i].m_Rect = TabRect;
	}

	TabBounds.SetLeft(LayoutRect.GetLeft());
	TabBounds.SetRight(LayoutRect.GetRight());

	rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_BackgroundWidget, TabBounds);

	for (int i = 0; i < nTabs; i++)
		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_Tabs[i].m_Button, m_Tabs[i].m_Rect);

	// Long name label
	if (m_Tabs.IsValidIndex(m_iActiveTab))
	{
		FCanvasRect LabelRect = FCanvasRect::SizeConstruct(LayoutRect.GetTopLeftPosition(), ivec2(LayoutRect.GetWidth() - TabBounds.GetWidth(), TabBounds.GetHeight()));

		m_LongNameLabel->SetText(m_Tabs[m_iActiveTab].m_LongName);
		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_LongNameLabel, LabelRect);
	}

	// Arrange tab content
	if (m_Tabs.IsValidIndex(m_iActiveTab))
	{
		FCanvasRect ChildRect = LayoutRect;
		ChildRect.MoveTop(TabBounds.GetHeight());
		rArrangedWidget.ArrangeChild(pStyleSheet, rAllocator, m_Tabs[m_iActiveTab].m_Widget, ChildRect);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChildFromProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FTabLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyTreeHashKey& Properties)
{
	FString TabName = Properties.GetValue<FString>("LAYOUTTABNAME");
	FString LongName = Properties.GetValue<FString>("LAYOUTTABNAMELONG");

	AddTab(TabName, LongName, Widget);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FTabLayout::AddTab(const FString& ShortName, const FString& LongName, const FSharedPtr<FWidget>& Widget)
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
void FTabLayout::OnClickTab(const FSharedPtr<FWidgetEvent>& Event)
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
void FTabLayout::UpdateButtonStatus()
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
void FTabLayout::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	const int nTabs = m_Tabs.GetLength();

	rArray.Clear();
	rArray.Reserve(nTabs);

	for (int iTab = 0; iTab < nTabs; iTab++)
		rArray.PushBack(m_Tabs[iTab].m_Button);
}
