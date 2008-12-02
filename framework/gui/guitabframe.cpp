// ----------------------------------------------------------------
// File: guitabframe.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/classfactory.h>
#include "guibutton.h"
#include "guitabframe.h"

using namespace NGui;

REGISTER_CLASS(CTabFrame);

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabFrame::Initialize()
{
	const CPropertyContainer &Container = m_pSkin->GetElementContainer("Frame");

	ivec4 FrameRect;
	ivec2 BorderSize;

	Container.GetValue("Frame", FrameRect);
	Container.GetValue("BorderSize", BorderSize);

	m_Image = CSkin::CImage(FrameRect, BorderSize);
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabFrame::SetProperties(const CPropertyContainer &)
{
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CTabFrame::Draw()
{
	if (m_Draw)
	{
		m_Image.DrawTiled(m_pRenderAdapter, ivec2(0, 0), m_Size);
	}
}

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

	if (m_TabLocation == TL_INSIDE)
	{
		AddElement(Button.StaticCast<CElement>());
		Button->SetPosition(ivec2(m_NextTabPosition, 0));
	}
	else
	{
		m_Parent.Lock()->AddElement(Button.StaticCast<CElement>());
		Button->SetPosition(m_Position + ivec2(m_NextTabPosition, -Button->GetSize().y));
	}

	Button->SetText(Text);
	Button->SetSizeX(m_TabSize);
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

// ----------------------------------------------------------------
// Name:		GetFrameSize
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::NGui::CTabFrame::GetFrameSize() const
{
	if (m_TabLocation == TL_INSIDE && m_TabButtons.IsNotEmpty())
		return ivec2(m_Size.x, m_Size.y - m_TabButtons[0]->GetSize().y);
	else
		return m_Size;
}

// ----------------------------------------------------------------
// Name:		GetFramePosition
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::NGui::CTabFrame::GetFrameOffset() const
{
	if (m_TabLocation == TL_INSIDE && m_TabButtons.IsNotEmpty())
		return ivec2(0, m_TabButtons[0]->GetSize().y);
	else
		return ivec2(0, 0);
}
