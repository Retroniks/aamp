// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: gui_frame.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <framework/base/class.h>
#include <framework/graphics/raster/canvas.h>
#include "gui_button.h"
#include "gui_frame.h"

F_CLASS_REGISTER(FGUIFrame);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElementLook* FGUIFrameLook_Default::Create(const FGUISkin* pSkin)
{
	static FScopePtr<FGUIFrameLook_Default> Look;

	if (!Look)
	{
		const FPropertyTreeHashKey& Properties = pSkin->GetElementProperties("FRAME");

		ivec2 Margin;
		ivec4 FrameRect;

		Properties.GetValue("MARGIN", Margin);
		Properties.GetValue("FRAME", FrameRect);

		Look.Reset(FNew FGUIFrameLook_Default);
		Look->m_SkinPart = FGUISkinPart(FrameRect, Margin);
	}

	return Look;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrameLook_Default::OnPaint(FCanvas* pCanvas, FGUISkin* pSkin, FGUIElement* pElement, uint32 Data)
{
	pSkin->PaintTile(pCanvas, m_SkinPart, pElement->GetRect());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Create
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIElementLook* FGUIFrameLook_Fold::Create(const FGUISkin* pSkin)
{
	static FScopePtr<FGUIFrameLook_Fold> Look;

	if (!Look)
	{
		const FPropertyTreeHashKey& Properties = pSkin->GetElementProperties("EXPANDFRAME");

		ivec2 Margin;
		ivec4 FrameRect;

		Properties.GetValue("MARGIN", Margin);
		Properties.GetValue("FRAME", FrameRect);

		Look.Reset(FNew FGUIFrameLook_Fold);
		Look->m_SkinPart = FGUISkinPart(FrameRect, Margin);
	}

	return Look;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrameLook_Fold::OnPaint(FCanvas* pCanvas, FGUISkin* pSkin, FGUIElement* pElement, uint32 Data)
{
	pSkin->PaintTile(pCanvas, m_SkinPart, pElement->GetRect());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGUIFrame
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FGUIFrame::FGUIFrame()
{
	m_iActiveTab = 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnCreate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrame::OnCreate(FGUIRoot* pRoot)
{
	FGUIElement::OnCreate(pRoot);

	CreateLook();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnProperties
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrame::OnProperties(const FPropertyTreeHashKey& Properties)
{
	FGUIElement::OnProperties(Properties);

	// Parse flags
	const char* ppFlagStrings[] = { "tabalignright", "taboutside", "foldable", "unfolded", nullptr };
	Properties.ParseFlags("FLAGS", ppFlagStrings, m_Styles, STYLE_EXTENDED_BIT);

	CreateLook();

	if (HasStyle(STYLE_FOLDABLE))
	{
		FString Title;
		FSharedPtr<FGUIButton> Button(FNew FGUIButton(FGUIButton::TYPE_TOGGLE));
		FFunction1<FGUIButtonEvent_Click> *pClickFunction = FNew FMemberFunction1<FGUIFrame, FGUIButtonEvent_Click>(this, &FGUIFrame::OnClickTabButton);

		Properties.GetValue("TITLE", Title);
		Properties.GetValue("FOLDDOWNHEIGHT", m_FoldDownHeight);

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

		if (Properties.GetValue("ACTIVETABINDEX", iActiveTab))
		{
			SetActiveTab(iActiveTab);
		}
	}
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGUIFrame::AddTab(const FString& Text)
{
	F_ASSERT(!HasStyle(STYLE_FOLDABLE));

	FSharedPtr<FGUIButton> Button(FNew FGUIButton(FGUIButton::TYPE_TAB));
	FSharedPtr<FGUIElement> Frame(FNew FGUIElementContainer);
	FFunction1<FGUIButtonEvent_Click> *pClickFunction = F_NEW_MEMBER_FUNCTION_1(OnClickTabButton, FGUIButtonEvent_Click);

	if (HasStyle(STYLE_TAB_OUTSIDE))
	{
		AddChild(Frame);
		m_Parent.Lock()->AddChild(Button);

		Button->SetPositionY(GetRelativePosition().y - Button->GetLook()->GetSize().y);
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
	SetActiveTab(m_Buttons.GetLength() - 1);

	return m_TabFrames.GetLength() - 1;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddChild
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrame::AddChild(const FGUIElementSP& Element, int iTab)
{
	if (!HasStyle(STYLE_FOLDABLE) && m_TabFrames.IsValidIndex(iTab))
		m_TabFrames[iTab]->AddChild(Element);
	else
		FGUIElement::AddChild(Element);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	SetActiveTab
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrame::SetActiveTab(int iTab)
{
	F_ASSERT(!HasStyle(STYLE_FOLDABLE));

	if (!m_TabFrames.IsValidIndex(iTab))
		return;

	for (int i = 0; i < m_Buttons.GetLength(); i++)
	{
		m_TabFrames[i]->RemoveStyle(STYLE_VISIBLE);
		m_Buttons[i]->SetDown(false);
	}

	m_TabFrames[iTab]->AddStyle(STYLE_VISIBLE);
	m_Buttons[iTab]->SetDown(true);
	m_iActiveTab = iTab;

	m_Signal_OnChangeTab(FGUIFrameEvent_ChangeTab(GetThis(), m_iActiveTab));
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnClickTabButton
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrame::OnClickTabButton(FGUIButtonEvent_Click Event)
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

		FGUIElement* pEventSource = Event.GetSource();

		for (int i = 0 ; i < m_Buttons.GetLength(); i++)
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
ivec2 FGUIFrame::GetInnerSize() const
{
	if (!HasStyle(STYLE_FOLDABLE) && !HasStyle(STYLE_TAB_OUTSIDE) && m_Buttons.IsNonEmpty())
		return ivec2(m_Size.x, m_Size.y - m_Buttons[0]->GetSize().y - m_TabOffset.y);

	return FGUIElement::GetInnerSize();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CreateLook
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrame::CreateLook()
{
	if (HasStyle(STYLE_FOLDABLE))
		m_pLook = FGUIFrameLook_Fold::Create(m_pSkin);
	else
		m_pLook = FGUIFrameLook_Default::Create(m_pSkin);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnPaint
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGUIFrame::OnPaint(FCanvas* pCanvas)
{
	//FFont* pFont = m_pSkin->GetFont(F_GUI_FONT_DEFAULT);

	//if (!HasStyle(STYLE_FOLDABLE))
	//{
	//	// Update tab size
	//	for (int i = 0; i < m_Buttons.GetLength(); i++)
	//	{
	//		int SizeX = pCanvas->MeasureText(pFont, GetDefaultFontSize(), m_Buttons[i]->GetText()) + 36;
	//		m_Buttons[i]->SetSizeX(SizeX);
	//	}

	//	// Update tab position
	//	if (HasStyle(STYLE_TAB_ALIGN_RIGHT))
	//	{
	//		int PosX = m_TabOffset.x + m_Size.x - 2;

	//		for (int i = 0; i < m_Buttons.GetLength(); i++)
	//		{
	//			PosX -= m_Buttons[i]->GetSize().x;
	//			m_Buttons[i]->SetPositionX(PosX);
	//		}
	//	}
	//	else
	//	{
	//		int PosX = m_TabOffset.x + 2;

	//		for (int i = 0; i < m_Buttons.GetLength(); i++)
	//		{
	//			m_Buttons[i]->SetPositionX(PosX);
	//			PosX += m_Buttons[i]->GetSize().x;
	//		}
	//	}
	//}

	//FGUIElement::OnPaint(pCanvas);
}
