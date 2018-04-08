// ----------------------------------------------------------------
// File: ui_tablayout.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_commonevents.h>
#include <framework/ui/widget/ui_label.h>
#include <framework/ui/widget/ui_button.h>
#include <framework/input/inputdrv.h>
#include "ui_tablayout.h"

F_CLASS_REGISTER(FTabLayout);

// ----------------------------------------------------------------
// Function:	FTabLayout
// Description: N/A
// ----------------------------------------------------------------
FTabLayout::FTabLayout()
{
	m_iActiveTab = -1;
}

// ----------------------------------------------------------------
// Function:	Construct
// Description: N/A
// ----------------------------------------------------------------
void FTabLayout::Construct()
{
	LSuperClass::Construct();

	m_BackgroundWidget = New<FWidget>();
	m_BackgroundWidget->SetStyle("FTABLAYOUT.TABBACKGROUND");
}

// ----------------------------------------------------------------
// Function:	Setup
// Description: N/A
// ----------------------------------------------------------------
bool FTabLayout::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_BackgroundWidget->Setup(Properties.GetMap("TABLAYOUT.BACKGROUND"));
	m_EventHandler.Register("OnClickTab", FWidgetEvent::LDelegate::MemberConstruct<LThisClass, &LThisClass::Event_ClickTab>(this));

	return true;
}

// ----------------------------------------------------------------
// Function:	Arrange
// Description: N/A
// ----------------------------------------------------------------
void FTabLayout::Arrange(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor)
{
	const FCanvasRect& LayoutRect = m_Arranged.GetLayoutRect(pStyleSheet);
	const int nTabs = m_Tabs.GetNum();

	FCanvasRect TabBounds;
	TabBounds.Invalidate();

	// Arrange tabs
	for (int i = 0; i < nTabs; i++)
	{
		FButton* pButton = m_Tabs[i].m_Button;
		const ivec2 DesiredSize = pButton->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutRect.GetDimensions());

		FCanvasRect TabRect = FCanvasRect::SizeConstruct(DesiredSize);
		TabRect.Align(LayoutRect, F_RECT_HALIGN_LEFT, F_RECT_VALIGN_TOP, TabBounds.GetWidth());

		TabBounds.Union(TabRect);
		m_Tabs[i].m_Rect = TabRect;
	}

	TabBounds.SetLeft(LayoutRect.GetLeft());
	TabBounds.SetRight(LayoutRect.GetRight());

	m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_BackgroundWidget, TabBounds);

	for (int i = 0; i < nTabs; i++)
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Tabs[i].m_Button, m_Tabs[i].m_Rect);

	// Arrange tab content
	if (m_Tabs.IsValidIndex(m_iActiveTab))
	{
		FCanvasRect ChildRect = LayoutRect;
		ChildRect.TranslateTop(TabBounds.GetHeight());
		m_Arranged.ArrangeChild(pStyleSheet, pTextProcessor, m_Tabs[m_iActiveTab].m_Widget, ChildRect);
	}
}

// ----------------------------------------------------------------
// Function:	AddChildFromProperties
// Description: N/A
// ----------------------------------------------------------------
void FTabLayout::AddChildFromProperties(const FSharedPtr<FWidget>& Widget, const FPropertyMapStringKey& Properties)
{
	const FString TabName = Properties.ReturnPropertyValue<FString>("LAYOUTTABNAME");
	AddTab(TabName, Widget, false);
}

// ----------------------------------------------------------------
// Function:	AddTab
// Description: N/A
// ----------------------------------------------------------------
int FTabLayout::AddTab(const FString& Name, const FSharedPtr<FWidget>& Widget, bool bHintFlash)
{
	Widget->SetParent(this);

	LTab Tab;
	Tab.m_Widget = Widget;
	Tab.m_Button = New<FButton>();
	Tab.m_Button->SetText(Name);
	Tab.m_Button->SetType(FButton::TYPE_TAB);
	Tab.m_Button->SetEvent("OnClickTab");
	Tab.m_Button->SetStyle("FTABLAYOUT.TAB");

	if (bHintFlash)
		Tab.m_Button->BeginHintFlash();

	m_Tabs.PushBack(Tab);

	if (m_iActiveTab == -1)
		SetActiveTab(0);

	Rearrange();

	return m_Tabs.GetNum() - 1;
}

// ----------------------------------------------------------------
// Function:	RemoveTab
// Description: N/A
// ----------------------------------------------------------------
bool FTabLayout::RemoveTab(int iTab)
{
	if (m_Tabs.IsValidIndex(iTab))
	{
		m_Tabs.RemoveAt(iTab);

		if (m_iActiveTab >= iTab)
			SetActiveTab(m_iActiveTab - 1);
		else
			Rearrange();

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetActiveTab
// Description: N/A
// ----------------------------------------------------------------
bool FTabLayout::SetActiveTab(int iTab)
{
	if (m_Tabs.IsValidIndex(iTab))
	{
		m_iActiveTab = iTab;
		UpdateButtonStatus();
		Rearrange();

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Event_ClickTab
// Description: N/A
// ----------------------------------------------------------------
bool FTabLayout::Event_ClickTab(FUserInterface* pUI, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FWidgetEvent_Click> ClickEvent = Event;
	const FSharedPtr<FButton>& Source = Event->GetSource();
	const int nTabs = m_Tabs.GetNum();
	const int Button = ClickEvent->GetButton();

	int iClickedTab = -1;

	for (int iTab = 0; iTab < nTabs; iTab++)
	{
		if (m_Tabs[iTab].m_Button == Source)
		{
			iClickedTab = iTab;
			break;
		}
	}

	if (Button == F_INPUT_MOUSE_0)
	{
		SetActiveTab(iClickedTab);
		InvokeEvent("TabLayout:OnChangeTab", new FWidgetEvent_Parameters2<int, FSharedPtr<FButton>>(iClickedTab, Source));
	}
	else if (Button == F_INPUT_MOUSE_2)
	{
		InvokeEvent("TabLayout:OnCloseTab", new FWidgetEvent_Parameters2<int, FSharedPtr<FButton>>(iClickedTab, Source));
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	UpdateButtonStatus
// Description: N/A
// ----------------------------------------------------------------
void FTabLayout::UpdateButtonStatus()
{
	const int nTabs = m_Tabs.GetNum();

	for (int iTab = 0; iTab < nTabs; iTab++)
	{
		const FButton::LStatus Status = m_iActiveTab == iTab ? FButton::STATUS_DOWN : FButton::STATUS_UP;
		m_Tabs[iTab].m_Button->SetStatus(Status);
	}
}

// ----------------------------------------------------------------
// Function:	GetChildren
// Description: N/A
// ----------------------------------------------------------------
void FTabLayout::GetChildren(FArray< FSharedPtr<FWidget> >& rArray) const
{
	const int nTabs = m_Tabs.GetNum();

	rArray.Clear();
	rArray.Reserve(nTabs);

	for (int iTab = 0; iTab < nTabs; iTab++)
	{
		rArray.PushBack(m_Tabs[iTab].m_Button);
		rArray.PushBack(m_Tabs[iTab].m_Widget);
	}
}

// ----------------------------------------------------------------
// Function:	CalculateDesiredSize
// Description: N/A
// ----------------------------------------------------------------
ivec2 FTabLayout::CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const
{
	if (m_Tabs.IsValidIndex(m_iActiveTab))
	{
		ivec2 DesiredSize = m_Tabs[m_iActiveTab].m_Widget->GetDesiredSize(pStyleSheet, pTextProcessor, LayoutSize);

		int TabsWidth = 0;
		int TabsHeight = 0;

		for (int i = 0; i < m_Tabs.GetNum(); i++)
		{
			TabsWidth += m_Tabs[i].m_Rect.GetWidth();
			TabsHeight = FMax(TabsHeight, m_Tabs[i].m_Rect.GetHeight());
		}

		DesiredSize.x = FMax(TabsWidth, DesiredSize.x);
		DesiredSize.y += TabsHeight;

		return DesiredSize;
	}

	return LayoutSize;
}
