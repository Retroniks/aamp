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
CElementLook* CFrameLook_Default::Create(const CSkin *pSkin)
{
	static TScopedPtr<CFrameLook_Default> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("Frame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CFrameLook_Default);
		Look->m_Image = CSkin::CImage(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrameLook_Default::Draw(CRenderAdapter *pRenderAdapter, CSkin *, CElement *pElement, uint32 Data)
{
	m_Image.DrawTiled(pRenderAdapter, ivec2(0, 0), pElement->GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CElementLook* CFrameLook_Fold::Create(const CSkin *pSkin)
{
	static TScopedPtr<CFrameLook_Fold> Look;

	if (Look.IsNullPtr())
	{
		const CPropertyContainer &Container = pSkin->GetElementContainer("ExpandFrame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(new CFrameLook_Fold);
		Look->m_Image = CSkin::CImage(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrameLook_Fold::Draw(CRenderAdapter *pRenderAdapter, CSkin *, CElement *pElement, uint32 Data)
{
	m_Image.DrawTiled(pRenderAdapter, ivec2(0, 0), pElement->GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		CFrame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CFrame::CFrame()
{
	m_Type = TYPE_TAB;
	m_iActiveTab = 0;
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

	// Parse flags
	const char *ppFlagTbl[] = { "TabAlignRight", "TabOutside", "TabInvisible", 0x0 };
	p.ParseFlags("Flags", m_Flags, ppFlagTbl, USERFLAGS_BIT);

	// Frame type
	{
		int Type = -1;

		if (p.GetValue("Type", Type))
		{
			F_ASSERT(Type >= 0 && Type < MAX_TYPES);
			m_Type = EType(Type);

			CreateLook();
		}
	}

	if (m_Type == TYPE_FOLD)
	{
		CString Title;
		TSharedPtr<CButton> Button(new CButton);
		TFunctor1<CButtonEvent_Click> *pClickFunctor = new TMemberFunctor1<CFrame, CButtonEvent_Click>(this, &CFrame::OnClickTabButton);

		bool bFolded = false;

		p.GetValue("Title", Title);
		p.GetValue("bFolded", bFolded);
		p.GetValue("FoldedHeight", m_FoldedHeight);
		p.GetValue("UnfoldedHeight", m_UnfoldedHeight);

		Button->SetType(CButton::TYPE_TOGGLE);
		Button->SetText(Title);
		Button->SetSize(ivec2(0, m_FoldedHeight));
		Button->SetPercentualSize(ivec2(100, -1));
		Button->Signal_OnClick.Connect(pClickFunctor);

		m_Buttons.PushBack(Button);

		AddElement(Button);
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
int CFrame::AddTab(const CString &Text)
{
	F_ASSERT(m_Type == TYPE_TAB);

	TSharedPtr<CButton> Button(new CButton);
	TSharedPtr<CElement> Frame(new CElementContainer);
	TFunctor1<CButtonEvent_Click> *pClickFunctor = F_MEMBERFUNCTOR1(OnClickTabButton, CButtonEvent_Click);

	Button->SetType(CButton::TYPE_TAB);

	if (CheckFlag(FLAG_TAB_OUTSIDE))
	{
		AddElement(Frame);
		m_Parent.Lock()->AddElement(Button);

		Button->SetPositionY(m_Position.y - Button->GetLook()->GetSize().y);
	}
	else
	{
		AddElement(Frame);
		AddElement(Button);

		Frame->SetPositionY(Button->GetLook()->GetSize().y + m_TabOffset.y);
		Button->SetPositionY(m_TabOffset.y);
	}

	Button->SetText(Text);
	Button->SetSizeY(Button->GetLook()->GetSize().y);
	Button->Signal_OnClick.Connect(pClickFunctor);

	m_TabFrames.PushBack(Frame);
	m_Buttons.PushBack(Button);

	Frame->SetFlag(FLAG_VISIBLE, false);
	SetActiveTab(m_Buttons.GetSize() - 1);

	return m_TabFrames.GetSize() - 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddElement
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::AddElement(const CElementSP &Element, int iTab)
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
void CFrame::SetActiveTab(int iTab)
{
	F_ASSERT(m_Type == TYPE_TAB);

	if (!m_TabFrames.IsValidIndex(iTab))
		return;

	for (int i = 0; i < m_Buttons.GetSize(); i++)
	{
		m_TabFrames[i]->SetFlag(FLAG_VISIBLE, false);
		m_Buttons[i]->SetDown(false);
	}

	m_TabFrames[iTab]->SetFlag(FLAG_VISIBLE, true);
	m_Buttons[iTab]->SetDown(true);
	m_iActiveTab = iTab;

	Signal_OnChangeTab(CFrameEvent_ChangeTab(m_This.Lock(), m_iActiveTab));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnClickTabButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::OnClickTabButton(CButtonEvent_Click Event)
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
	if (m_Type == TYPE_TAB && !CheckFlag(FLAG_TAB_OUTSIDE) && m_Buttons.IsNotEmpty())
		return ivec2(m_Size.x, m_Size.y - m_Buttons[0]->GetSize().y - m_TabOffset.y);

	return CElement::GetInnerSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CFrame::CreateLook()
{
	if (m_Type == TYPE_TAB)
		m_pLook = CFrameLook_Default::Create(m_pSkin);
	else if (m_Type == TYPE_FOLD)
		m_pLook = CFrameLook_Fold::Create(m_pSkin);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Name:		Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::NGui::CFrame::Draw()
{
	const CBitmapFont &Font = m_pSkin->GetFont(FNT_DEFAULT);

	// Update tab size
	for (int i = 0; i < m_Buttons.GetSize(); i++)
	{
		int SizeX = Font.GetTextWidth(m_Buttons[i]->GetText()) + 36;
		m_Buttons[i]->SetSizeX(SizeX);
	}

	// Update tab position
	if (CheckFlag(FLAG_TAB_ALIGN_RIGHT))
	{
		int PosX = m_TabOffset.x + m_Size.x - 2;

		for (int i = 0; i < m_Buttons.GetSize(); i++)
		{
			PosX -= m_Buttons[i]->GetSize().x;
			m_Buttons[i]->SetPositionX(PosX);
		}
	}
	else
	{
		int PosX = m_TabOffset.x + 2;

		for (int i = 0; i < m_Buttons.GetSize(); i++)
		{
			m_Buttons[i]->SetPositionX(PosX);
			PosX += m_Buttons[i]->GetSize().x;
		}
	}

	CElement::Draw();
}
