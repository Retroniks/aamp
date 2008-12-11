// ----------------------------------------------------------------
// File: guiframe.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/scoped_ptr.h>
#include <framework/base/classfactory.h>
#include "guibutton.h"
#include "guiframe.h"

using namespace NGui;

REGISTER_CLASS(CFrame);

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CElementLook* NFramework::NGui::CDefaultFrameLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CDefaultFrameLook> Look = 0x0;

	if (!Look)
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("Frame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CDefaultFrameLook);
		Look->m_Image = CSkin::CImage(FrameRect, BorderSize);
	}

	return Look.Get();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CDefaultFrameLook::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	m_Image.DrawTiled(pRenderAdapter, Position, Size);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Create
// Description: None
// ----------------------------------------------------------------
CElementLook* NFramework::NGui::CExpandFrameLook::Create(const CSkin *pSkin)
{
	static TScopedPtr<CExpandFrameLook> Look = 0x0;

	if (!Look)
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("ExpandFrame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CExpandFrameLook);
		Look->m_Image = CSkin::CImage(FrameRect, BorderSize);
	}

	return Look.Get();
}

// ----------------------------------------------------------------
// Name:		Draw
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CExpandFrameLook::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	m_Image.DrawTiled(pRenderAdapter, Position, Size);
}

//////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CFrame::Initialize()
{
	m_pLook = CDefaultFrameLook::Create(m_pSkin);
}

// ----------------------------------------------------------------
// Name:		SetProperties
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CFrame::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	// Look
	{
		int Look = -1;

		p.GetValue("Look", Look);

		if (Look == 0)
			m_pLook = CDefaultFrameLook::Create(m_pSkin);
		else if (Look == 1)
			m_pLook = CExpandFrameLook::Create(m_pSkin);
	}
}

// ----------------------------------------------------------------
// Name:		AddTab
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CFrame::AddTab(const CString &Text)
{
	TSharedPtr<CButton> Button(new CButton);
	TSharedPtr<CElement> Frame(new CElementContainer);
	TFunctor1<CGuiEvent&> *pClickFunctor = new TMemberFunctor1<CFrame, CGuiEvent&>(this, &CFrame::OnClickTabButton);

	Button->SetType(CButton::TYPE_TAB);

	if (m_TabLocation == TL_INSIDE)
	{
		AddElement(Frame);
		AddElement(Button.StaticCast<CElement>());

		Frame->SetPosition(ivec2(0, Button->GetLook()->GetSize().y + m_TabPosition.y));
		Button->SetPosition(m_TabPosition);
	}
	else
	{
		AddElement(Frame);
		m_Parent.Lock()->AddElement(Button.StaticCast<CElement>());

		Button->SetPosition(m_Position + ivec2(m_TabPosition.x, -Button->GetLook()->GetSize().y));
	}

	Button->SetText(Text);
	Button->SetSizeX(m_TabSize);
	Button->SetSizeY(Button->GetLook()->GetSize().y);
	Button->ClickSignal.Connect(pClickFunctor);

	m_TabFrames.PushBack(Frame);
	m_TabButtons.PushBack(Button);

	m_TabPosition.x += Button->GetSize().x;

	SetActiveTab(m_TabButtons.GetSize() - 1);
}

// ----------------------------------------------------------------
// Name:		AddElementToTab
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CFrame::AddElementToTab(int TabIndex, const CElementSPtr &Element)
{
	m_TabFrames[TabIndex]->AddElement(Element);
}

// ----------------------------------------------------------------
// Name:		SetActiveTab
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CFrame::SetActiveTab(int TabIndex)
{
	for (int i = 0; i < m_TabButtons.GetSize(); i++)
	{
		m_TabFrames[i]->ClearFlag(FLAG_VISIBLE);
		m_TabButtons[i]->SetDownFlag(false);
	}

	m_TabFrames[TabIndex]->SetFlag(FLAG_VISIBLE);
	m_TabButtons[TabIndex]->SetDownFlag(true);
}

// ----------------------------------------------------------------
// Name:		OnClickTabButton
// Description: None
// ----------------------------------------------------------------
void NFramework::NGui::CFrame::OnClickTabButton(CGuiEvent &Event)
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
// Name:		GetSize
// Description: None
// ----------------------------------------------------------------
ivec2 NFramework::NGui::CFrame::GetSize() const
{
	if (m_TabLocation == TL_INSIDE && m_TabButtons.IsNotEmpty())
		return ivec2(m_Size.x, m_Size.y - m_TabButtons[0]->GetSize().y - m_TabPosition.y);
	else
		return m_Size;
}
