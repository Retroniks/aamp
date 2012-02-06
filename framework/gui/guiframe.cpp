// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: guiframe.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/render/canvas.h>
#include "guibutton.h"
#include "guiframe.h"

F_CLASS_REGISTER(FGTKFrame);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKElementLook* FGTKFrameLook_Default::Create(const FGTKSkin* pSkin)
{
	static FScopePtr<FGTKFrameLook_Default> Look;

	if (Look.IsNullPtr())
	{
		const FPropertyTree<>& Properties = pSkin->GetElementProperties("Frame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Properties.GetValue("Frame", FrameRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGTKFrameLook_Default);
		Look->m_SkinPart = FGTKSkinPart(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrameLook_Default::OnPaint(FCanvas* pCanvas, FGTKSkin* pSkin, FGTKElement* pElement, uint32 Data)
{
	pSkin->PaintTile(pCanvas, m_SkinPart, ivec2(0, 0), pElement->GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKElementLook* FGTKFrameLook_Fold::Create(const FGTKSkin* pSkin)
{
	static FScopePtr<FGTKFrameLook_Fold> Look;

	if (Look.IsNullPtr())
	{
		const FPropertyTree<>& Properties = pSkin->GetElementProperties("ExpandFrame");

		ivec4 FrameRect;
		ivec2 BorderSize;

		Properties.GetValue("Frame", FrameRect);
		Properties.GetValue("BorderSize", BorderSize);

		Look.Reset(FNew FGTKFrameLook_Fold);
		Look->m_SkinPart = FGTKSkinPart(FrameRect, BorderSize);
	}

	return Look.GetPtr();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrameLook_Fold::OnPaint(FCanvas* pCanvas, FGTKSkin* pSkin, FGTKElement* pElement, uint32 Data)
{
	pSkin->PaintTile(pCanvas, m_SkinPart, ivec2(0, 0), pElement->GetSize());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGTKFrame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGTKFrame::FGTKFrame()
{
	m_iActiveTab = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrame::OnCreate(FGTKRoot* pRoot)
{
	FGTKElement::OnCreate(pRoot);

	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrame::OnProperties(const FPropertyTree<>& Properties)
{
	FGTKElement::OnProperties(Properties);

	// Parse flags
	const char* ppFlagTbl[] = { "tabalignright", "taboutside", "foldable", "unfolded", 0x0 };
	Properties.ParseFlags("Flags", m_Styles, ppFlagTbl, STYLE_EXTENDED_BIT);

	CreateLook();

	if (HasStyle(STYLE_FOLDABLE))
	{
		FString Title;
		FSharedPtr<FGTKButton> Button(FNew FGTKButton(FGTKButton::TYPE_TOGGLE));
		FFunction1<FGTKButtonEvent_Click> *pClickFunction = FNew FMemberFunction1<FGTKFrame, FGTKButtonEvent_Click>(this, &FGTKFrame::OnClickTabButton);

		Properties.GetValue("Title", Title);
		Properties.GetValue("FoldDownHeight", m_FoldDownHeight);

		AddChild(Button);
		m_FoldUpHeight = Button->GetLook()->GetSize().y;

		Button->SetText(Title);
		Button->SetSizeY(m_FoldUpHeight);
		Button->SetPercentualSize(ivec2(100, -1));
		Button->m_Signal_OnClick.AddListener(pClickFunction);
		m_Buttons.PushBack(Button);

		SetSizeY(m_FoldUpHeight);

		if (HasStyle(STYLE_UNFOLDED))
		{
			SetSizeY(m_FoldDownHeight);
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

			if (Properties.GetValue(TabKey, TabName))
				AddTab(TabName);
			else
				break;
		}

		if (Properties.GetValue("ActiveTabIndex", iActiveTab))
		{
			SetActiveTab(iActiveTab);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGTKFrame::AddTab(const FString& Text)
{
	F_ASSERT(!HasStyle(STYLE_FOLDABLE));

	FSharedPtr<FGTKButton> Button(FNew FGTKButton(FGTKButton::TYPE_TAB));
	FSharedPtr<FGTKElement> Frame(FNew FGTKElementContainer);
	FFunction1<FGTKButtonEvent_Click> *pClickFunction = F_MEMBERFUNCTOR1(OnClickTabButton, FGTKButtonEvent_Click);

	if (HasStyle(STYLE_TAB_OUTSIDE))
	{
		AddChild(Frame);
		m_Parent.Lock()->AddChild(Button);

		Button->SetPositionY(m_Position.y - Button->GetLook()->GetSize().y);
	}
	else
	{
		AddChild(Frame);
		AddChild(Button);

		Frame->SetPositionY(Button->GetLook()->GetSize().y + m_TabOffset.y);
		Button->SetPositionY(m_TabOffset.y);
	}

	Button->SetText(Text);
	Button->SetSizeY(Button->GetLook()->GetSize().y);
	Button->m_Signal_OnClick.AddListener(pClickFunction);

	m_TabFrames.PushBack(Frame);
	m_Buttons.PushBack(Button);

	Frame->RemoveStyle(STYLE_VISIBLE);
	SetActiveTab(m_Buttons.GetSize() - 1);

	return m_TabFrames.GetSize() - 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrame::AddChild(const FGTKElementSP& Element, int iTab)
{
	if (!HasStyle(STYLE_FOLDABLE) && m_TabFrames.IsValidIndex(iTab))
		m_TabFrames[iTab]->AddChild(Element);
	else
		FGTKElement::AddChild(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetActiveTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrame::SetActiveTab(int iTab)
{
	F_ASSERT(!HasStyle(STYLE_FOLDABLE));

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

	m_Signal_OnChangeTab(FGTKFrameEvent_ChangeTab(m_This.Lock(), m_iActiveTab));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnClickTabButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrame::OnClickTabButton(FGTKButtonEvent_Click Event)
{
	if (HasStyle(STYLE_FOLDABLE))
	{
		if (Event.IsDown())
		{
			AddStyle(STYLE_UNFOLDED);
			SetSizeY(m_FoldDownHeight);
			//RemoveStyle(STYLE_NO_DRAW_CHILDREN);
		}
		else
		{
			RemoveStyle(STYLE_UNFOLDED);
			SetSizeY(m_FoldUpHeight);
			//AddStyle(STYLE_NO_DRAW_CHILDREN);
		}
	}
	else
	{
		int Index = -1;

		FGTKElement* pEventSource = Event.GetSource();

		for (int i = 0 ; i < m_Buttons.GetSize(); i++)
		{
			if (m_Buttons[i] == pEventSource)
			{
				Index = i;
				break;
			}
		}

		if (Index != -1)
			SetActiveTab(Index);
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetInnerSize
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ivec2 FGTKFrame::GetInnerSize() const
{
	if (!HasStyle(STYLE_FOLDABLE) && !HasStyle(STYLE_TAB_OUTSIDE) && m_Buttons.IsNotEmpty())
		return ivec2(m_Size.x, m_Size.y - m_Buttons[0]->GetSize().y - m_TabOffset.y);

	return FGTKElement::GetInnerSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrame::CreateLook()
{
	if (HasStyle(STYLE_FOLDABLE))
		m_pLook = FGTKFrameLook_Fold::Create(m_pSkin);
	else
		m_pLook = FGTKFrameLook_Default::Create(m_pSkin);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGTKFrame::OnPaint(FCanvas* pCanvas)
{
	FFont* pFont = m_pSkin->GetFont(GTK_FONT_DEFAULT);

	if (!HasStyle(STYLE_FOLDABLE))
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

	FGTKElement::OnPaint(pCanvas);
}
