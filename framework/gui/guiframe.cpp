// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiframe.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/rtc.h>
#include <framework/base/scoped_ptr.h>
#include "guielementcontainer.h"
#include "guibutton.h"
#include "guiframe.h"

using namespace NFramework;
using namespace NGui;

F_RTC_REGISTER(CFrame);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CFrameLookDefault::Create(const CSkin *pSkin)
{
	static TScopedPtr<CFrameLookDefault> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("Frame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CFrameLookDefault);
		Look->m_Image = CSkin::CImage(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrameLookDefault::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	m_Image.DrawTiled(pRenderAdapter, Position, Size);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CFrameLookFold::Create(const CSkin *pSkin)
{
	static TScopedPtr<CFrameLookFold> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("ExpandFrame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CFrameLookFold);
		Look->m_Image = CSkin::CImage(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrameLookFold::Draw(CRenderAdapter *pRenderAdapter, const ivec2 &Position, const ivec2 &Size, uint32 Data)
{
	m_Image.DrawTiled(pRenderAdapter, Position, Size);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CFrame
// Description: None
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CFrame::CFrame()
{
	m_Type = TYPE_TAB;
	m_TabLocation = TL_INSIDE;
	m_TabSize = 100;
	m_ActiveTab = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::Initialize()
{
	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::SetProperties(const CPropertyContainer &p)
{
	CElement::SetProperties(p);

	int Type = -1;
	bool bTabsOutside = false;

	// Read properties
	p.GetValue("Type", Type);
	p.GetValue("TabPosition", m_TabPosition);
	p.GetValue("bTabsOutside", bTabsOutside);

	if (Type >= 0 && Type < MAX_TYPES)
	{
		m_Type = EType(Type);
		CreateLook();
	}

	m_TabLocation = bTabsOutside ? TL_OUTSIDE : TL_INSIDE;

	if (m_Type == TYPE_FOLD)
	{
		CString Title;
		TSharedPtr<CButton> Button(new CButton);
		TFunctor1<CButtonEvent> *pClickFunctor = new TMemberFunctor1<CFrame, CButtonEvent>(this, &CFrame::OnClickTabButton);

		bool bFolded = false;

		p.GetValue("Title", Title);
		p.GetValue("bFolded", bFolded);
		p.GetValue("FoldedHeight", m_FoldedHeight);
		p.GetValue("UnfoldedHeight", m_UnfoldedHeight);

		Button->SetType(CButton::TYPE_TOGGLE);
		Button->SetText(Title);
		Button->SetSize(ivec2(0, m_FoldedHeight));
		Button->SetPercentualSize(ivec2(100, -1));
		Button->OnClickSignal.Connect(pClickFunctor);

		m_Buttons.PushBack(Button);

		AddElement(Button.StaticCast<CElement>());
		SetSizeY(m_FoldedHeight);

		if (!bFolded)
		{
			SetSizeY(m_UnfoldedHeight);
			Button->SetDown(true);
		}
	}

	// Read tabs
	{
		int iActiveTab;
		CString TabKey;
		CString TabName;

		for (int iTab = 0; ; iTab++)
		{
			TabKey.Format("Tab%i", iTab);

			if (p.GetValue(TabKey, TabName))
				AddTab(TabName);
			else
				break;
		}

		if (p.GetValue("ActiveTabIndex", iActiveTab))
		{
			SetActiveTab(iActiveTab);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::AddTab(const CString &Text)
{
	F_ASSERT(m_Type == TYPE_TAB);

	TSharedPtr<CButton> Button(new CButton);
	TSharedPtr<CElement> Frame(new CElementContainer);
	TFunctor1<CButtonEvent> *pClickFunctor = new TMemberFunctor1<CFrame, CButtonEvent>(this, &CFrame::OnClickTabButton);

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
	Button->OnClickSignal.Connect(pClickFunctor);

	m_TabFrames.PushBack(Frame);
	m_Buttons.PushBack(Button);

	m_TabPosition.x += Button->GetSize().x;

	Frame->SetFlag(FLAG_VISIBLE, false);
	SetActiveTab(m_Buttons.GetSize() - 1);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::AddElement(const CElementSPtr &Element, int iTab)
{
	if (m_Type == TYPE_TAB && m_TabFrames.IsValidIndex(iTab))
		m_TabFrames[iTab]->AddElement(Element);
	else
		CElement::AddElement(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetActiveTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::SetActiveTab(int TabIndex)
{
	F_ASSERT(m_Type == TYPE_TAB);

	if (!m_TabFrames.IsValidIndex(TabIndex))
		return;

	for (int i = 0; i < m_Buttons.GetSize(); i++)
	{
		m_TabFrames[i]->SetFlag(FLAG_VISIBLE, false);
		m_Buttons[i]->SetDown(false);
	}

	m_TabFrames[TabIndex]->SetFlag(FLAG_VISIBLE, true);
	m_Buttons[TabIndex]->SetDown(true);
	m_ActiveTab = TabIndex;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnClickTabButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::OnClickTabButton(CButtonEvent Event)
{
	if (m_Type == TYPE_TAB)
	{
		int Index = -1;

		for (int i = 0 ; i < m_Buttons.GetSize(); i++)
		{
			if (m_Buttons[i].GetPtr() == Event.GetSource().GetPtr())
			{
				Index = i;
				break;
			}
		}

		if (Index != -1)
			SetActiveTab(Index);
	}
	else
	{
		if (Event.IsDown())
			SetSizeY(m_UnfoldedHeight);
		else
			SetSizeY(m_FoldedHeight);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetInnerSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CFrame::GetInnerSize() const
{
	if (m_Type == TYPE_TAB && m_TabLocation == TL_INSIDE && m_Buttons.IsNotEmpty())
		return ivec2(m_Size.x, m_Size.y - m_Buttons[0]->GetSize().y - m_TabPosition.y);

	return CElement::GetInnerSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::CreateLook()
{
	if (m_Type == TYPE_TAB)
		m_pLook = CFrameLookDefault::Create(m_pSkin);
	else if (m_Type == TYPE_FOLD)
		m_pLook = CFrameLookFold::Create(m_pSkin);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::SetSize(const ivec2 &Size)
{
	CElement::SetSize(Size);

//	for (int i = m_TabFrames.GetSize(); i--;)
//		m_TabFrames[i]->SetSize(Size);
}
