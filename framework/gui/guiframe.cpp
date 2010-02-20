// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiframe.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guibutton.h"
#include "guiframe.h"

using namespace NFramework;


F_CLASS_REGISTER(CGTK_Frame);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_FrameLook_Default::Create(const CGTK_Skin *pSkin)
{
	static TScopePtr<CGTK_FrameLook_Default> Look;

	if (Look.IsNullPtr())
	{
		const CRegistry &Container = pSkin->GetElementContainer("Frame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew CGTK_FrameLook_Default);
		Look->m_SkinPart = CGTK_SkinPart(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_FrameLook_Default::Draw(CCanvas *pCanvas, CGTK_Skin *pSkin, CGTK_Element *pElement, uint32 Data)
{
	pSkin->DrawTiled(pCanvas, m_SkinPart, ivec2(0, 0), pElement->GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_FrameLook_Fold::Create(const CGTK_Skin *pSkin)
{
	static TScopePtr<CGTK_FrameLook_Fold> Look;

	if (Look.IsNullPtr())
	{
		const CRegistry &Container = pSkin->GetElementContainer("ExpandFrame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Container.GetValue("Frame", FrameRect);
		Container.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew CGTK_FrameLook_Fold);
		Look->m_SkinPart = CGTK_SkinPart(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_FrameLook_Fold::Draw(CCanvas *pCanvas, CGTK_Skin *pSkin, CGTK_Element *pElement, uint32 Data)
{
	pSkin->DrawTiled(pCanvas, m_SkinPart, ivec2(0, 0), pElement->GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CGTK_Frame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_Frame::CGTK_Frame()
{
	m_Type = TYPE_TAB;
	m_iActiveTab = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Initialize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Frame::Initialize()
{
	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Frame::SetProperties(const CRegistry &Reg)
{
	CGTK_Element::SetProperties(Reg);

	// Parse flags
	const char *ppFlagTbl[] = { "tabalignright", "taboutside", "tabinvisible", 0x0 };
	Reg.ParseFlags("Flags", m_Flags, ppFlagTbl, USERFLAGS_BIT);

	// Frame type
	{
		int Type = -1;

		if (Reg.GetValue("Type", Type))
		{
			F_ASSERT(Type >= 0 && Type < MAX_TYPES);
			m_Type = EType(Type);

			CreateLook();
		}
	}

	if (m_Type == TYPE_FOLD)
	{
		CString Title;
		TSharedPtr<CGTK_Button> Button(FNew CGTK_Button(CGTK_Button::TYPE_TOGGLE));
		TFunction1<CGTK_ButtonEvent_Click> *pClickFunction = FNew TMemberFunction1<CGTK_Frame, CGTK_ButtonEvent_Click>(this, &CGTK_Frame::OnClickTabButton);

		bool bFolded = false;

		Reg.GetValue("Title", Title);
		Reg.GetValue("bFolded", bFolded);
		Reg.GetValue("UnfoldedHeight", m_UnfoldedHeight);

		AddElement(Button);
		m_FoldedHeight = Button->GetLook()->GetSize().y;

		Button->SetText(Title);
		Button->SetSizeY(m_FoldedHeight);
		Button->SetPercentualSize(ivec2(100, -1));
		Button->Signal_OnClick.AddListener(pClickFunction);
		m_Buttons.PushBack(Button);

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

			if (Reg.GetValue(TabKey, TabName))
				AddTab(TabName);
			else
				break;
		}

		if (Reg.GetValue("ActiveTabIndex", iActiveTab))
		{
			SetActiveTab(iActiveTab);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int CGTK_Frame::AddTab(const CString &Text)
{
	F_ASSERT(m_Type == TYPE_TAB);

	TSharedPtr<CGTK_Button> Button(FNew CGTK_Button(CGTK_Button::TYPE_TAB));
	TSharedPtr<CGTK_Element> Frame(FNew CGTK_ElementContainer);
	TFunction1<CGTK_ButtonEvent_Click> *pClickFunction = F_MEMBERFUNCTOR1(OnClickTabButton, CGTK_ButtonEvent_Click);

	if (IsFlagSet(FLAG_TAB_OUTSIDE))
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
	Button->Signal_OnClick.AddListener(pClickFunction);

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
void CGTK_Frame::AddElement(const CGTK_ElementSP &Element, int iTab)
{
	if (m_Type == TYPE_TAB && m_TabFrames.IsValidIndex(iTab))
		m_TabFrames[iTab]->AddElement(Element);
	else
		CGTK_Element::AddElement(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetActiveTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Frame::SetActiveTab(int iTab)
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

	Signal_OnChangeTab(CGTK_FrameEvent_ChangeTab(m_This.Lock(), m_iActiveTab));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnClickTabButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Frame::OnClickTabButton(CGTK_ButtonEvent_Click Event)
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
		{
			SetSizeY(m_UnfoldedHeight);
			//SetFlag(FLAG_NO_DRAW_CHILDREN, false);
		}
		else
		{
			SetSizeY(m_FoldedHeight);
			//SetFlag(FLAG_NO_DRAW_CHILDREN, true);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetInnerSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 CGTK_Frame::GetInnerSize() const
{
	if (m_Type == TYPE_TAB && !IsFlagSet(FLAG_TAB_OUTSIDE) && m_Buttons.IsNotEmpty())
		return ivec2(m_Size.x, m_Size.y - m_Buttons[0]->GetSize().y - m_TabOffset.y);

	return CGTK_Element::GetInnerSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Frame::CreateLook()
{
	if (m_Type == TYPE_TAB)
		m_pLook = CGTK_FrameLook_Default::Create(m_pSkin);
	else if (m_Type == TYPE_FOLD)
		m_pLook = CGTK_FrameLook_Fold::Create(m_pSkin);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Draw
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void NFramework::CGTK_Frame::Draw()
{
	CFont *pFont = m_pSkin->GetFont(GTK_FNT_DEFAULT);

	if (m_Type == TYPE_TAB)
	{
		// Update tab size
		for (int i = 0; i < m_Buttons.GetSize(); i++)
		{
			int SizeX = m_pCanvas->MeasureText(pFont, GTK_FONTSIZE, m_Buttons[i]->GetText()) + 36;
			m_Buttons[i]->SetSizeX(SizeX);
		}

		// Update tab position
		if (IsFlagSet(FLAG_TAB_ALIGN_RIGHT))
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
	}

	CGTK_Element::Draw();
}
