// ----------------------------------------------------------------
// File: sectionwidget.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/ui/ui_commonevents.h>
#include <framework/ui/widget/ui_button.h>
#include <framework/input/inputdrv.h>
#include <framework/audio/mod/replayer/mod_sections.h>
#include "sectionwidget.h"

F_CLASS_REGISTER(ASectionWidget);

// ----------------------------------------------------------------
// Function:	Setup
// Description:	N/A
// ----------------------------------------------------------------
bool ASectionWidget::Setup(const FPropertyMapStringKey& Properties)
{
	if (!LSuperClass::Setup(Properties))
		return false;

	m_EventHandler.Register("OnClickSection", FDelegateFactory::Create<&LThisClass::Event_ClickSection>(this));

	return true;
}

// ----------------------------------------------------------------
// Function:	SetSections
// Description:	N/A
// ----------------------------------------------------------------
void ASectionWidget::SetSections(const FModuleSections& Sections)
{
	const int nSections = Sections.GetNum();

	RemoveAllChildren();
	m_iPlayingSection = -1;

	for (int i = 0; i < nSections; i++)
	{
		const int Seconds = int(Sections.GetLength(i).ToSecondsI64());

		FSharedPtr<FButton> Button = New<FButton>();
		Button->SetText(FStringFormat("%d (%.2d:%.2d)", i + 1, Seconds / 60, Seconds % 60));
		Button->SetType(FButton::LType::TAB);
		Button->SetEvent("OnClickSection");
		Button->SetStyle("MainFrame.SectionButton");
		Button->SetBrushes("SectionButton.Inactive", "SectionButton.Active", "");

		AddChild(Button);
	}

	// The buttons are the only place that shows the length, so a song with one section has one too
	SetHidden(nSections == 0);
}

// ----------------------------------------------------------------
// Function:	SetPlayingSection
// Description:	N/A
// ----------------------------------------------------------------
void ASectionWidget::SetPlayingSection(int iSection)
{
	if (iSection != m_iPlayingSection)
	{
		m_iPlayingSection = iSection;
		SetActiveSection(iSection);
	}
}

// ----------------------------------------------------------------
// Function:	SetActiveSection
// Description:	N/A
// ----------------------------------------------------------------
void ASectionWidget::SetActiveSection(int iSection)
{
	const int nChildren = GetNumChildren();

	for (int i = 0; i < nChildren; i++)
	{
		const FSharedPtr<FButton> Button = GetChild(i);
		Button->SetStatus(i == iSection ? FButton::LStatus::DOWN : FButton::LStatus::UP);
	}
}

// ----------------------------------------------------------------
// Function:	Event_ClickSection
// Description:	N/A
// ----------------------------------------------------------------
bool ASectionWidget::Event_ClickSection(FUserInterface*, const FSharedPtr<FWidgetEvent>& Event)
{
	const FSharedPtr<FWidgetEvent_Click> ClickEvent = Event;
	if (ClickEvent->GetButton() != F_INPUT_MOUSE_0)
		return true;

	const FSharedPtr<FWidget>& Source = Event->GetSource();
	const int nChildren = GetNumChildren();

	for (int iSection = 0; iSection < nChildren; iSection++)
	{
		if (GetChild(iSection) == Source)
		{
			SetActiveSection(iSection);
			InvokeEvent("SectionWidget:OnChangeSection", new FWidgetEvent_Parameter<int>(iSection));
			break;
		}
	}

	return true;
}
