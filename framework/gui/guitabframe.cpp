// ----------------------------------------------------------------
// File: guitabframe.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "guibutton.h"
#include "guitabframe.h"

// ----------------------------------------------------------------
// Name:		AddTab
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabFrame::AddTab(const CString &Text)
{
	TSharedPtr<CTabButton> Button(new CTabButton);
	TSharedPtr<CElement> Frame(new CElementContainer);
	TFunctor1<CGuiEvent&> *pClickFunctor = new TMemberFunctor1<CTabFrame, CGuiEvent&>(this, &CTabFrame::OnClickTabButton);

	AddElement(Frame);
	m_Parent.Lock()->AddElement(Button.StaticCast<CElement>());

	Button->SetText(Text);
	Button->SetSizeX(150);
	Button->SetPosition(m_Position + ivec2(m_NextTabPosition, -Button->GetSize().y));
	Button->ClickSignal.Connect(pClickFunctor);

	m_TabFrames.PushBack(Frame);
	m_TabButtons.PushBack(Button);

	m_NextTabPosition += Button->GetSize().x;

	SetActiveTab(m_TabButtons.GetSize() - 1);
}

// ----------------------------------------------------------------
// Name:		AddElementToTab
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabFrame::AddElementToTab(int TabIndex, const CElementSPtr &Element)
{
	m_TabFrames[TabIndex]->AddElement(Element);
}

// ----------------------------------------------------------------
// Name:		SetActiveTab
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabFrame::SetActiveTab(int TabIndex)
{
	for (int i = 0; i < m_TabButtons.GetSize(); i++)
	{
		m_TabFrames[i]->SetVisible(false);
		m_TabButtons[i]->SetButtonState(0);
	}

	m_TabFrames[TabIndex]->SetVisible(true);
	m_TabButtons[TabIndex]->SetButtonState(1);
}

// ----------------------------------------------------------------
// Name:		OnClickTabButton
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabFrame::OnClickTabButton(CGuiEvent &Event)
{
	int Index = -1;
	for (int i = 0 ; i < m_TabButtons.GetSize(); i++)
	{
		if (m_TabButtons[i].Get() == Event.GetSource().Get())
		{
			Index = i;
			break;
		}
	}

	if (Index != -1)
		SetActiveTab(Index);
}
