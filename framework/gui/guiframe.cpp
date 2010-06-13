// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiframe.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guibutton.h"
#include "guiframe.h"

F_CLASS_REGISTER(CGTK_Frame);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_FrameLook_Default::Create(const CGTK_Skin *pSkin)
{
	static FScopePtr<CGTK_FrameLook_Default> Look;

	if (Look.IsNullPtr())
	{
		const FRegistry<> &Container = pSkin->GetElementContainer("Frame");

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
void CGTK_FrameLook_Default::Draw(FCanvas *pCanvas, CGTK_Skin *pSkin, CGTK_Element *pElement, uint32 Data)
{
	pSkin->PaintTile(pCanvas, m_SkinPart, ivec2(0, 0), pElement->GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CGTK_ElementLook* CGTK_FrameLook_Fold::Create(const CGTK_Skin *pSkin)
{
	static FScopePtr<CGTK_FrameLook_Fold> Look;

	if (Look.IsNullPtr())
	{
		const FRegistry<> &Container = pSkin->GetElementContainer("ExpandFrame");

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
void CGTK_FrameLook_Fold::Draw(FCanvas *pCanvas, CGTK_Skin *pSkin, CGTK_Element *pElement, uint32 Data)
{
	pSkin->PaintTile(pCanvas, m_SkinPart, ivec2(0, 0), pElement->GetSize());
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
void CGTK_Frame::SetProperties(const FRegistry<> &Reg)
{
	CGTK_Element::SetProperties(Reg);

	// Parse flags
	const char *ppFlagTbl[] = { "tabalignright", "taboutside", "tabinvisible", 0x0 };
	Reg.ParseFlags("Flags", m_Styles, ppFlagTbl, STYLE_EXTENDED_BIT);

	// Frame type
	{
		int Type = -1;

		if (Reg.GetValue("Type", Type))
		{
			F_ASSERT(Type >= 0 && Type < MAX_TYPES);
			m_Type = LType(Type);

			CreateLook();
		}
	}

	if (m_Type == TYPE_FOLD)
	{
		FString Title;
		FSharedPtr<CGTK_Button> Button(FNew CGTK_Button(CGTK_Button::TYPE_TOGGLE));
		FFunction1<CGTK_ButtonEvent_Click> *pClickFunction = FNew FMemberFunction1<CGTK_Frame, CGTK_ButtonEvent_Click>(this, &CGTK_Frame::OnClickTabButton);

		bool bFolded = false;

		Reg.GetValue("Title", Title);
		Reg.GetValue("bFolded", bFolded);
		Reg.GetValue("UnfoldedHeight", m_UnfoldedHeight);

		AddElement(Button);
		m_FoldedHeight = Button->GetLook()->GetSize().y;

		Button->SetText(Title);
		Button->SetSizeY(m_FoldedHeight);
		Button->SetPercentualSize(ivec2(100, -1));
		Button->AddStyle(CGTK_Element::STYLE_TEXT_BOLD);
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
		FString TabKey;
		FString TabName;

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
int CGTK_Frame::AddTab(const FString &Text)
{
	F_ASSERT(m_Type == TYPE_TAB);

	FSharedPtr<CGTK_Button> Button(FNew CGTK_Button(CGTK_Button::TYPE_TAB));
	FSharedPtr<CGTK_Element> Frame(FNew CGTK_ElementContainer);
	FFunction1<CGTK_ButtonEvent_Click> *pClickFunction = F_MEMBERFUNCTOR1(OnClickTabButton, CGTK_ButtonEvent_Click);

	if (HasStyle(STYLE_TAB_OUTSIDE))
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

	Frame->RemoveStyle(STYLE_VISIBLE);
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
		m_TabFrames[i]->RemoveStyle(STYLE_VISIBLE);
		m_Buttons[i]->SetDown(false);
	}

	m_TabFrames[iTab]->AddStyle(STYLE_VISIBLE);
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
	if (m_Type == TYPE_TAB && !HasStyle(STYLE_TAB_OUTSIDE) && m_Buttons.IsNotEmpty())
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
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void CGTK_Frame::OnPaint(FCanvas* pCanvas)
{
	FFont *pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);

	if (m_Type == TYPE_TAB)
	{
		// Update tab size
		for (int i = 0; i < m_Buttons.GetSize(); i++)
		{
			int SizeX = pCanvas->MeasureText(pFont, GetDefaultFontSize(), m_Buttons[i]->GetText()) + 36;
			m_Buttons[i]->SetSizeX(SizeX);
		}

		// Update tab position
		if (HasStyle(STYLE_TAB_ALIGN_RIGHT))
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

	CGTK_Element::OnPaint(pCanvas);
}
